set(ROOT "${PROJECT_SOURCE_DIR}")
set(SDK "${ROOT}/vendor/ytmicro/sdk-1.5.0/YTM32Bx_SDK")
set(LINKER_SCRIPT "${CMAKE_CURRENT_SOURCE_DIR}/YTM32B1LE05_flash.ld")
set(OUTPUT_DIR "${CMAKE_BINARY_DIR}/output")
set(IMAGE "${OUTPUT_DIR}/BrakeSync_Base")
include(sources.cmake)
option(BRAKESYNC_PIL "Build isolated serial processor-in-loop firmware" OFF)
if(BRAKESYNC_PIL)
    list(REMOVE_ITEM FIRMWARE_SOURCES "${ROOT}/src/main.c")
    list(APPEND FIRMWARE_SOURCES
        "${ROOT}/src/validation/pil_main.c"
        "${ROOT}/src/validation/sim_link.c"
        "${ROOT}/src/asw/brake/proportional_candidate.c")
endif()
option(BRAKESYNC_LCD_HARDWARE_SPI "Use EVB LCD SPI2 on J18" ON)
if(BRAKESYNC_LCD_HARDWARE_SPI)
    list(APPEND FIRMWARE_SOURCES
        "${SDK}/platform/drivers/src/spi/spi_hw_access.c"
        "${ROOT}/src/bsw/driver/spi/spi2.c")
endif()
foreach(path IN LISTS FIRMWARE_SOURCES FIRMWARE_INCLUDES)
    if(NOT EXISTS "${path}")
        message(FATAL_ERROR "Missing firmware input: ${path}")
    endif()
endforeach()
if(BRAKESYNC_PIL)
    set(IMAGE "${OUTPUT_DIR}/BrakeSync_PIL")
    set(IMAGE_NAME BrakeSync_PIL)
else()
    set(IMAGE_NAME BrakeSync_Base)
endif()
file(MAKE_DIRECTORY "${OUTPUT_DIR}")
add_executable(BrakeSync ${FIRMWARE_SOURCES})
set_target_properties(BrakeSync PROPERTIES
    OUTPUT_NAME ${IMAGE_NAME} SUFFIX ".elf"
    RUNTIME_OUTPUT_DIRECTORY "${OUTPUT_DIR}"
    LINK_DEPENDS "${LINKER_SCRIPT}"
)
target_include_directories(BrakeSync PRIVATE ${FIRMWARE_INCLUDES})
target_compile_definitions(BrakeSync PRIVATE CPU_YTM32B1LE0 YTM32B1LE0 DISABLE_WDOG=1)
if(BRAKESYNC_LCD_HARDWARE_SPI)
    target_compile_definitions(BrakeSync PRIVATE BOARD_LCD_HARDWARE_SPI=1)
endif()
target_compile_options(BrakeSync PRIVATE
    "$<$<COMPILE_LANGUAGE:C>:-ffunction-sections;-fdata-sections;-fno-common;-fshort-enums;-ffreestanding;-fno-unwind-tables;-fno-asynchronous-unwind-tables;-finput-charset=UTF-8;-fexec-charset=UTF-8;-Wall;-Wextra>"
    "$<$<AND:$<COMPILE_LANGUAGE:C>,$<CONFIG:Debug>>:-Og;-g3>"
    "$<$<AND:$<COMPILE_LANGUAGE:C>,$<CONFIG:Release>>:-Os;-g>"
)
# Preserve explicit early startup initialization loops.
set_source_files_properties("${SDK}/platform/devices/startup.c" PROPERTIES
    COMPILE_OPTIONS "-fno-tree-loop-distribute-patterns")
target_link_options(BrakeSync PRIVATE
    -nostartfiles --specs=nano.specs --specs=nosys.specs
    "-T${LINKER_SCRIPT}"
    "-Wl,-Map,${IMAGE}.map,--cref"
    -Wl,--gc-sections,--print-memory-usage,--build-id=none
)
target_link_libraries(BrakeSync PRIVATE m)
add_custom_command(OUTPUT "${IMAGE}.hex" "${IMAGE}.bin"
    COMMAND "${CMAKE_OBJCOPY}" -O ihex "$<TARGET_FILE:BrakeSync>" "${IMAGE}.hex"
    COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/verify_image.py"
        "${IMAGE}.hex" "$<TARGET_FILE:BrakeSync>" "${CMAKE_NM}"
    COMMAND "${CMAKE_OBJCOPY}" -O binary "$<TARGET_FILE:BrakeSync>" "${IMAGE}.bin"
    COMMAND "${CMAKE_SIZE}" "$<TARGET_FILE:BrakeSync>"
    DEPENDS BrakeSync "${CMAKE_CURRENT_SOURCE_DIR}/verify_image.py"
    COMMENT "Export and validate the YTM32B1LE05 image"
    VERBATIM
)
add_custom_target(firmware ALL DEPENDS "${IMAGE}.hex" "${IMAGE}.bin")
