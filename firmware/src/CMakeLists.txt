idf_component_register(SRCS "main.c" "node.c" "sampling.c" "sensor.c" "display.c" "wf_packet.c"
                       INCLUDE_DIRS "../include"
                       PRIV_REQUIRES esp_hw_support esp_driver_gpio esp_driver_i2c esp_timer freertos log)
