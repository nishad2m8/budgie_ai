// SPDX-License-Identifier: Apache-2.0
//
// AXP2101 PMIC, accessed directly by register (values from M5Unified and
// Espressif's m5stack_core_s3 BSP). It charges the 200 mAh battery, reports PWR
// key presses and supplies:
//   ALDO1 1.8 V amplifier (AW88298)     ALDO2 3.3 V microphone ADC (ES7210)
//   ALDO3 3.3 V camera (GC0308)         ALDO4 3.3 V microSD slot
//   BLDO1/2     camera, factory voltage DLDO1       LCD backlight
// The DCDC converters keep their factory settings.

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
#define REG_GAUGE_CTRL     0x18    /* bit3 fuel gauge enable */
#define REG_PWROFF_EN      0x22    /* bit1 long-press power-off, bit0 0 = off (1 = restart) */
#define REG_UVP_EN         0x23    /* bits 4:0 power off when a DCDC sags */
#define REG_PWRKEY_CFG     0x27    /* bits 5:4 IRQ long time, 3:2 off time, 1:0 on time */
#define REG_ADC_EN         0x30    /* bit0 VBAT */
#define REG_VBAT_H         0x34
#define REG_IRQ_EN2        0x41
#define REG_IRQ_STATUS2    0x49    /* bit3 PWR short press, bit2 long press */
#define REG_TS_CTRL        0x50    /* bit4 TS pin does not control the charger */
#define REG_CHG_PRECHG     0x61    /* 25 mA steps */
#define REG_CHG_CC         0x62    /* 25 mA steps up to 200 mA */
#define REG_CHG_TERM       0x63    /* bit4 enable, bits 3:0 25 mA steps */
#define REG_CHG_CV         0x64    /* 1 = 4.0 V, 2 = 4.1 V, 3 = 4.2 V */
#define REG_BAT_DET        0x68    /* bit0 battery detection */
#define REG_LDO_EN0        0x90    /* bit0..3 ALDO1..4, 4..5 BLDO1..2, 7 DLDO1 */
#define REG_ALDO1_VOLT     0x92    /* ALDO1..4 follow each other */
#define REG_DLDO1_VOLT     0x99
#define REG_BAT_PERCENT    0xA4

#define IRQ_PKEY_SHORT     (1u << 3)
#define IRQ_PKEY_LONG      (1u << 2)
#define IRQ_PKEY_EDGES     (0x03u)     /* bit1 falling, bit0 rising edge of PWRON */
#define IRQ_PKEY_ALL       (IRQ_PKEY_SHORT | IRQ_PKEY_LONG | IRQ_PKEY_EDGES)
#define PWRKEY_IRQ_2S5     (3u << 4)   /* long-press IRQ after 2.5 s (the longest) */
#define PWRKEY_OFF_6S      (1u << 2)   /* hardware power-off after 6 s (fallback) */
#define LDO_RAILS_ON       0x3F        /* ALDO1..4, BLDO1..2 */
#define LDO_DLDO1          (1u << 7)
#define LDO_MV(mv)         (((mv) - 500) / 100)
#define BACKLIGHT_MIN_MV   2500        /* dimmest setting that still lights the LCD */
#define BACKLIGHT_MAX_MV   3300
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
    uint8_t v = 0;
    if (reg_read(REG_UVP_EN, &v, 1) == ESP_OK) {
        reg_write(REG_UVP_EN, v & ~0x1F);             /* no power-off on short supply dips */
    }

    reg_write(REG_ALDO1_VOLT + 0, LDO_MV(1800));
    reg_write(REG_ALDO1_VOLT + 1, LDO_MV(3300));
    reg_write(REG_ALDO1_VOLT + 2, LDO_MV(3300));
    reg_write(REG_ALDO1_VOLT + 3, LDO_MV(3300));
    ESP_RETURN_ON_ERROR(reg_write(REG_LDO_EN0, LDO_RAILS_ON), TAG, "rails");   /* backlight off */

    /* 200 mAh cell: charge at 0.5 C. Set before the TS change lets the charger start. */
    reg_write(REG_CHG_PRECHG, 0x01);                  /* 25 mA precharge */
    reg_write(REG_CHG_CC, 0x04);                      /* 100 mA charge */
    reg_write(REG_CHG_TERM, 0x11);                    /* stop at 25 mA */
    reg_write(REG_CHG_CV, 0x03);                      /* 4.2 V */
    if (reg_read(REG_TS_CTRL, &v, 1) == ESP_OK) {
        reg_write(REG_TS_CTRL, v | 0x10);             /* TS senses 5 V here, not a thermistor */
    }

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

esp_err_t board_pmic_set_backlight(int percent)
{
    ESP_RETURN_ON_FALSE(s_pmu.dev != NULL, ESP_ERR_INVALID_STATE, TAG, "no pmic");
    if (percent < 0) percent = 0;
    if (percent > 100) percent = 100;
    /* The LCD is dimmed by its supply voltage, in 100 mV steps */
    const int mv = BACKLIGHT_MIN_MV + (BACKLIGHT_MAX_MV - BACKLIGHT_MIN_MV) * percent / 100;
    xSemaphoreTake(s_pmu.lock, portMAX_DELAY);
    uint8_t v = 0;
    esp_err_t err = reg_read(REG_LDO_EN0, &v, 1);
    if (err == ESP_OK && percent > 0) {
        err = reg_write(REG_DLDO1_VOLT, LDO_MV(mv));
    }
    if (err == ESP_OK) {
        err = reg_write(REG_LDO_EN0, percent > 0 ? (v | LDO_DLDO1) : (v & ~LDO_DLDO1));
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
