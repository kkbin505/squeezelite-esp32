if(IDF_TARGET STREQUAL "esp32s31")
    set(s31_drivers esp_driver_uart esp_driver_gpio driver esp_driver_i2c esp_wifi esp_app_format esp_ringbuf)
    set(newlib esp_libc)
else()
    set(s31_drivers "")
    set(newlib newlib)
endif()

idf_component_register( SRCS 
							cmd_i2ctools.c
							cmd_nvs.c
							cmd_ota.c
							cmd_system.c
							cmd_wifi.c
							platform_console.c
							cmd_config.c
						INCLUDE_DIRS .   
						REQUIRES nvs_flash 
						PRIV_REQUIRES console app_update tools services spi_flash  platform_config vfs pthread wifi-manager platform_config ${newlib}  telnet display squeezelite tools ${s31_drivers})

set_source_files_properties(cmd_config.c
    PROPERTIES COMPILE_FLAGS
    -Wno-unused-function
)	

