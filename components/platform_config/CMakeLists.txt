if(IDF_TARGET STREQUAL "esp32s31")
    set(s31_drivers esp_driver_uart)
else()
    set(s31_drivers "")
endif()

idf_component_register(	SRC_DIRS . 
						INCLUDE_DIRS . 
						PRIV_REQUIRES   tools newlib  console esp_common freertos tools ${s31_drivers}
						REQUIRES nvs_flash json
)


