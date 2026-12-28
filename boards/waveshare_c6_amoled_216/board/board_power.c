// SPDX-License-Identifier: Apache-2.0
//
// AXP2101 PMIC, accessed directly by register (values from the Waveshare
// XiaoZhi board file and XPowersLib). It powers the AMOLED (ALDO3), the
// microphone (ALDO1), measures the battery and reports PWR key presses.

#include "board.h"
#include "board_internal.h"
#include "board_pins.h"

#include "esp_check.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"

static const char *TAG = "axp2101";

#define REG_STATUS1        0x00    /* bit5 VBUS good, bit3 battery present */
#define REG_STATUS2        0x01    /* bits 6:5 current direction: 1 charge, 2 discharge */
#define REG_COMMON_CFG     0x10    /* bit0 software power-off */
#define REG_VBUS_ILIM      0x16
#define REG_GAUGE_CTRL     0x18    /* bit3 fuel gauge enable */
#define REG_PWROFF_EN      0x22    /* bit1 long-press power-off, bit0 0 = off (1 = restart) */
#define REG_PWRKEY_CFG     0x27    /* bits 5:4 IRQ long time, 3:2 off time, 1:0 on time */
#define REG_ADC_EN         0x30    /* bit0 VBAT */
#define REG_VBAT_H         0x34
#define REG_IRQ_EN2        0x41
#define REG_IRQ_STATUS2    0x49    /* bit3 PWR short press, bit2 long press */
#define REG_BAT_DET        0x68    /* bit0 battery detection */
#define REG_CHG_PRECHG     0x61
#define REG_CHG_CC         0x62
#define REG_CHG_TERM       0x63
#define REG_CHG_CV         0x64
#define REG_DCDC_EN        0x80
#define REG_DC1_VOLT       0x82
#define REG_LDO_EN0        0x90    /* bit0 ALDO1 .. bit3 ALDO4 */
#define REG_LDO_EN1        0x91
#define REG_ALDO1_VOLT     0x92
#define REG_BAT_PERCENT    0xA4

#define IRQ_PKEY_SHORT     (1u << 3)
#define IRQ_PKEY_LONG      (1u << 2)
#define IRQ_PKEY_EDGES     (0x03u)     /* bit1 falling, bit0 rising edge of PWRON */
#define IRQ_PKEY_ALL       (IRQ_PKEY_SHORT | IRQ_PKEY_LONG | IRQ_PKEY_EDGES)
#define PWRKEY_IRQ_2S5     (3u << 4)   /* long-press IRQ after 2.5 s (the longest) */
#define PWRKEY_OFF_6S      (1u << 2)   /* hardware power-off after 6 s (fallback) */
#define LDO_ALDO3          (1u << 2)
#define SHUTDOWN_WAIT_MS   1500

static struct {
    i2c_master_dev_handle_t dev;
    SemaphoreHandle_t lock;
} s_pmu;

static esp_err_t reg_write(uint8_t reg, uint8_t val)
{
    const uint8_t buf[2] = { reg, val };
    return i2c_master_transmit(s_pmu.dev, buf, sizeof(buf), 100);
}

static esp_err_t reg_read(uint8_t reg, uint8_t *val, size_t len)
{
    return i2c_master_transmit_receive(s_pmu.dev, &reg, 1, val, len, 100);
}

esp_err_t board_pmic_init(void)
{
    s_pmu.lock = xSemaphoreCreateMutex();
    ESP_RETURN_ON_FALSE(s_pmu.lock != NULL, ESP_ERR_NO_MEM, TAG, "no memory");
    const i2c_device_config_t dev_cfg = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = BOARD_AXP2101_ADDR,
        .scl_speed_hz = 400000,
    };
    ESP_RETURN_ON_ERROR(i2c_master_bus_add_device(board_i2c_bus(), &dev_cfg, &s_pmu.dev), TAG, "add");

    uint8_t st = 0;
    ESP_RETURN_ON_ERROR(reg_read(REG_STATUS1, &st, 1), TAG, "not responding");

    /* PWR key: the firmware times a 4 s hold for a clean power-off (from the
     * 2.5 s long-press IRQ plus the release edge). At 6 s the PMIC cuts power
     * by itself, so the key still works if the firmware hangs. */
    ESP_RETURN_ON_ERROR(reg_write(REG_PWROFF_EN, 0x06), TAG, "pwroff src");  /* long press = off, over-temp off */
    uint8_t key = 0;
    if (reg_read(REG_PWRKEY_CFG, &key, 1) == ESP_OK) {
        reg_write(REG_PWRKEY_CFG, (key & 0x03) | PWRKEY_IRQ_2S5 | PWRKEY_OFF_6S);
    }
    reg_write(REG_VBUS_ILIM, 0x05);                   /* VBUS input limit 2 A */
    reg_write(REG_DCDC_EN, 0x01);                     /* DCDC1 only */
    reg_write(REG_DC1_VOLT, (3300 - 1500) / 100);     /* DCDC1 3.3 V */
    for (uint8_t r = REG_ALDO1_VOLT; r <= REG_ALDO1_VOLT + 3; r++) {
        reg_write(r, (3300 - 500) / 100);             /* ALDO1..4 3.3 V */
    }
    reg_write(REG_LDO_EN1, 0x00);
    reg_write(REG_LDO_EN0, 0x0F);                     /* ALDO1..4 on (mic, panel, ...) */
    reg_write(REG_CHG_PRECHG, 0x02);                  /* 50 mA precharge */
    reg_write(REG_CHG_CC, 0x0A);                      /* 400 mA charge */
    reg_write(REG_CHG_TERM, 0x01);                    /* 25 mA termination */
    reg_write(REG_CHG_CV, 0x02);                      /* 4.1 V */

    uint8_t v = 0;
    if (reg_read(REG_ADC_EN, &v, 1) == ESP_OK) {
        reg_write(REG_ADC_EN, v | 0x01);              /* VBAT ADC */
    }
    if (reg_read(REG_GAUGE_CTRL, &v, 1) == ESP_OK) {
        reg_write(REG_GAUGE_CTRL, v | 0x08);          /* fuel gauge */
    }
    if (reg_read(REG_BAT_DET, &v, 1) == ESP_OK) {
        reg_write(REG_BAT_DET, v | 0x01);             /* battery detection */
    }
    if (reg_read(REG_IRQ_EN2, &v, 1) == ESP_OK) {
        reg_write(REG_IRQ_EN2, v | IRQ_PKEY_ALL);
    }
    reg_write(REG_IRQ_STATUS2, 0xFF);                 /* clear stale key presses */
    ESP_LOGI(TAG, "ready (status 0x%02x)", st);
    return ESP_OK;
}

esp_err_t board_pmic_set_aldo3(bool on)
{
    ESP_RETURN_ON_FALSE(s_pmu.dev != NULL, ESP_ERR_INVALID_STATE, TAG, "no pmic");
    xSemaphoreTake(s_pmu.lock, portMAX_DELAY);
    uint8_t v = 0;
    esp_err_t err = reg_read(REG_LDO_EN0, &v, 1);
    if (err == ESP_OK) {
        err = reg_write(REG_LDO_EN0, on ? (v | LDO_ALDO3) : (v & ~LDO_ALDO3));
    }
    xSemaphoreGive(s_pmu.lock);
    return err;
}

uint8_t board_pmic_take_pwr_irq(void)
{
    if (s_pmu.dev == NULL) {
        return 0;
    }
    xSemaphoreTake(s_pmu.lock, portMAX_DELAY);
    uint8_t irq = 0;
    if (reg_read(REG_IRQ_STATUS2, &irq, 1) == ESP_OK) {
        irq &= IRQ_PKEY_ALL;
        if (irq != 0) {
            reg_write(REG_IRQ_STATUS2, irq);   /* write 1 to clear */
        }
    } else {
        irq = 0;
    }
    xSemaphoreGive(s_pmu.lock);
    return irq;
}

esp_err_t board_power_read_battery(board_battery_t *out)
{
    ESP_RETURN_ON_FALSE(out != NULL, ESP_ERR_INVALID_ARG, TAG, "out is null");
    ESP_RETURN_ON_FALSE(s_pmu.dev != NULL, ESP_ERR_INVALID_STATE, TAG, "no pmic");

    uint8_t st1 = 0, st2 = 0, pct = 0, vbat[2] = { 0 };
    xSemaphoreTake(s_pmu.lock, portMAX_DELAY);
    esp_err_t err = reg_read(REG_STATUS1, &st1, 1);
    if (err == ESP_OK) err = reg_read(REG_STATUS2, &st2, 1);
    if (err == ESP_OK) err = reg_read(REG_BAT_PERCENT, &pct, 1);
    if (err == ESP_OK) err = reg_read(REG_VBAT_H, vbat, 2);
    xSemaphoreGive(s_pmu.lock);
    ESP_RETURN_ON_ERROR(err, TAG, "read");

    if ((st1 & 0x08) == 0) {
        return ESP_ERR_NOT_FOUND;                     /* no battery connected */
    }
    out->percent = pct > 100 ? 100 : pct;
    out->voltage_mv = ((vbat[0] & 0x1F) << 8) | vbat[1];
    out->current_ma = 0;                              /* AXP2101 has no current ADC */
    out->charging = ((st2 >> 5) & 0x03) == 1;
    return ESP_OK;
}

esp_err_t board_power_off(void (*before_off)(void))
{
    ESP_RETURN_ON_FALSE(s_pmu.dev != NULL, ESP_ERR_INVALID_STATE, TAG, "no pmic");
    ESP_LOGW(TAG, "power-off requested");
    if (before_off != NULL) {
        before_off();
    }
    xSemaphoreTake(s_pmu.lock, portMAX_DELAY);
    uint8_t v = 0;
    esp_err_t err = reg_read(REG_COMMON_CFG, &v, 1);
    if (err == ESP_OK) {
        err = reg_write(REG_COMMON_CFG, v | 0x01);
    }
    xSemaphoreGive(s_pmu.lock);
    ESP_RETURN_ON_ERROR(err, TAG, "shutdown request");
    vTaskDelay(pdMS_TO_TICKS(SHUTDOWN_WAIT_MS));

    ESP_LOGW(TAG, "board still powered (USB?)");
    return ESP_ERR_INVALID_STATE;
}
