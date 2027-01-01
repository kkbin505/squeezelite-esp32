if(IDF_TARGET STREQUAL "esp32")
    idf_component_register(	SRC_DIRS .
                            INCLUDE_DIRS .
                            PRIV_REQUIRES services bt display console tools platform_config

)
else()
    # Classic A2DP is ESP32-only until the S31 sink port. Still register so CMake is satisfied.
    idf_component_register()
endif()

