idf_component_register(
    SRCS "audio_io.c" "ima_adpcm.c"
    INCLUDE_DIRS "include"
    PRIV_REQUIRES board_api board heap)
