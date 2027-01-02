if(IDF_TARGET STREQUAL "esp32s31")
    # IDF 6 has no component named "esp32". The replacement is esp_hw_support.
    # gpio.h, spi_master.h and legacy i2c.h are included from public headers.
    set(services_target_priv soc esp_hw_support esp_driver_ledc esp_timer)
    set(services_target_req esp_driver_gpio esp_driver_spi driver esp_ringbuf)
    set(json espressif__cjson)
else()
    set(services_target_priv soc esp32)
    set(services_target_req "")
    set(json json)
endif()

idf_component_register(SRC_DIRS .
						INCLUDE_DIRS .
						REQUIRES ${json} tools platform_config display wifi-manager ${services_target_req}
						PRIV_REQUIRES ${services_target_priv}
)
