if(IDF_TARGET STREQUAL "esp32s31")
    set(s31_drivers esp_driver_uart)
else()
    set(s31_drivers "")
endif()

idf_component_register(SRC_DIRS . libtelnet
						INCLUDE_DIRS .  libtelnet 
						REQUIRES platform_config services ${s31_drivers}
)
