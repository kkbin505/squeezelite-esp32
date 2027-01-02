if(IDF_TARGET STREQUAL "esp32s31")
    # The prebuilt .a files are for Xtensa. Build what AirPlay (ALAC) and Spotify (Vorbis) need from the
    # sources that come with cspot. LMS only plays PCM.
    set(ext ${CMAKE_CURRENT_SOURCE_DIR}/../spotify/cspot/bell/external)
    set(alac_srcs ALACBitUtilities.c ALACDecoder.cpp EndianPortable.c ag_dec.c dp_dec.c matrix_dec.c)
    list(TRANSFORM alac_srcs PREPEND ${ext}/alac/codec/)
    set(tremor_srcs bitwise.c codebook.c dsp.c floor0.c floor1.c floor_lookup.c framing.c info.c 
                    mapping0.c mdct.c misc.c res012.c vorbisfile.c)
    list(TRANSFORM tremor_srcs PREPEND ${ext}/tremor/)

    idf_component_register(
            SRCS alac_s31.cpp ${alac_srcs} ${tremor_srcs}
            INCLUDE_DIRS inc/alac ${ext}/tremor
            PRIV_INCLUDE_DIRS ${ext}/alac/codec
    )
    # EndianPortable.c does not know RISC-V
    target_compile_definitions(${COMPONENT_LIB} PRIVATE TARGET_RT_LITTLE_ENDIAN=1)
    target_compile_options(${COMPONENT_LIB} PRIVATE -O2 -w)
else()
idf_component_register(
	   INCLUDE_DIRS . ./inc inc/alac inc/helix-aac inc/mad inc/resample16 inc/soxr inc/vorbis inc/opus
)

if (DEFINED AAC_DISABLE_SBR)
add_prebuilt_library(libhelix-aac 	lib/libhelix-aac.a ) 
else ()
add_prebuilt_library(libhelix-aac 	lib/libhelix-aac-sbr.a ) 
endif()

add_prebuilt_library(libmad 		lib/libmad.a)
add_prebuilt_library(libFLAC 		lib/libFLAC.a ) 
add_prebuilt_library(libvorbisidec 	lib/libvorbisidec.a ) 
add_prebuilt_library(libogg 		lib/libogg.a )
add_prebuilt_library(libalac 		lib/libalac.a ) 
add_prebuilt_library(libresample16 	lib/libresample16.a ) 
add_prebuilt_library(libopus 		lib/libopus.a ) 

target_link_libraries(${COMPONENT_LIB} INTERFACE libmad)
target_link_libraries(${COMPONENT_LIB} INTERFACE libFLAC)
target_link_libraries(${COMPONENT_LIB} INTERFACE libhelix-aac)
target_link_libraries(${COMPONENT_LIB} INTERFACE libvorbisidec)
target_link_libraries(${COMPONENT_LIB} INTERFACE libogg)
target_link_libraries(${COMPONENT_LIB} INTERFACE libalac)
target_link_libraries(${COMPONENT_LIB} INTERFACE libresample16)
target_link_libraries(${COMPONENT_LIB} INTERFACE libopus)
endif()
