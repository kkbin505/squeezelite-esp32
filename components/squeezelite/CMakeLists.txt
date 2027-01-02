# for the forgetful, REQUIRES cannot use CONFIG_XXX due to parsing order
if(IDF_TARGET STREQUAL "esp32" OR IDF_TARGET STREQUAL "esp32s31")
    set(target_requires "driver_bt")
endif()

if(IDF_TARGET STREQUAL "esp32s3")
    list(APPEND target_requires usb_stream)
endif()

if(IDF_TARGET STREQUAL "esp32s31")
    # Explicit list so SRC_DIRS does not pick up codec sources or output_usb_uac.
    # i2s_legacy_s31.c lives in s31/ so the ESP32/S3 SRC_DIRS build does not compile it.
    idf_component_register( SRCS
                                    adac_core.c
                                    buffer.c
                                    controls.c
                                    decode.c
                                    decode_external.c
                                    displayer.c
                                    embedded.c
                                    equalizer.c
                                    main.c
                                    mpg.c
                                    output.c
                                    output_bt.c
                                    output_embedded.c
                                    output_i2s.c
                                    output_pack.c
                                    output_visu.c
                                    pcm.c
                                    process.c
                                    resample.c
                                    slimproto.c
                                    stream.c
                                    tone.c
                                    utils.c
                                    s31/i2s_legacy_s31.c
                                    external/dac_external.c
                                    ac101/ac101.c
                                    tas57xx/dac_5713.c
                                    tas57xx/dac_57xx.c
                                    wm8978/wm8978.c
                            INCLUDE_DIRS .  ac101
                            PRIV_REQUIRES
                                    esp_libc
                                    esp_wifi
                                    esp_common
                                    platform_config
                                    services
                                    raop
                                    spotify
                                    display
                                    tools
                                    led_strip
                                    _override
                                    driver
                                    esp_driver_gpio
                                    esp_driver_i2s
                                    ${target_requires}
                            EMBED_FILES vu_s.data arrow.data
    )
else()
idf_component_register( SRC_DIRS . external ac101 tas57xx wm8978
						INCLUDE_DIRS .  ac101 
						PRIV_REQUIRES 	
									codecs
									newlib 
									esp_common 
									esp-dsp
						  			platform_config 
						 			services 
									spotify
						 			raop   
						 			display
						 			tools
						 			audio
									led_strip
									_override
						 			${target_requires}                                    
						EMBED_FILES vu_s.data arrow.data
)
endif()

set_source_files_properties(mad.c pcm.c flac.c alac.c helix-aac.c vorbis.c opus.c
    PROPERTIES COMPILE_FLAGS
    -Wno-maybe-uninitialized 
)

set_source_files_properties(wm8978/wm8978.c
    PROPERTIES COMPILE_FLAGS
    -Wno-unused-function
)	

add_definitions(-DLINKALL -DLOOPBACK -DNO_FAAD -DEMBEDDED -DTREMOR_ONLY -DCUSTOM_VERSION=${BUILD_NUMBER})

if(IDF_TARGET STREQUAL "esp32s31")
    # resample16.c includes the Xtensa codec header. PCM does not need it.
    add_definitions(-DBYTES_PER_FRAME=4)
elseif (${DEPTH} EQUAL "32")
	add_definitions(-DBYTES_PER_FRAME=8)
else()	
	add_definitions(-DRESAMPLE16 -DBYTES_PER_FRAME=4)
endif()	

if (NOT DEFINED AAC_DISABLED_SBR)
	add_definitions(-DAAC_ENABLE_SBR)
endif()	

add_compile_options (-O3 ) 
