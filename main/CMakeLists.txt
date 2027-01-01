if(IDF_TARGET STREQUAL "esp32s31")
    set(s31_drivers esp_driver_gpio esp_driver_spi spi_flash app_update esp_app_format nvs_flash)
else()
    set(s31_drivers "")
endif()

idf_component_register(SRC_DIRS . 
					PRIV_REQUIRES _override esp_common wifi-manager pthread squeezelite-ota platform_console telnet display targets led_strip ${s31_drivers}
					LDFRAGMENTS "linker.lf"                                            
                    	)
