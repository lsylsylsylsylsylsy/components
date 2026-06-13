cmake_minimum_required(VERSION 3.22)

add_library(bsp STATIC)

target_sources(bsp PRIVATE
    common/src/bsp_status.cpp
)

target_include_directories(bsp PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/common/inc
    ${CMAKE_CURRENT_SOURCE_DIR}/clock/inc
    ${CMAKE_CURRENT_SOURCE_DIR}/gpio/inc
    ${CMAKE_CURRENT_SOURCE_DIR}/flash/inc
    ${CMAKE_CURRENT_SOURCE_DIR}/can/inc
    ${CMAKE_CURRENT_SOURCE_DIR}/spi/inc
    ${CMAKE_CURRENT_SOURCE_DIR}/uart/inc
    ${CMAKE_CURRENT_SOURCE_DIR}/tim/inc
    ${CMAKE_CURRENT_SOURCE_DIR}/adc/inc
    ${CMAKE_CURRENT_SOURCE_DIR}/dac/inc
    ${CMAKE_CURRENT_SOURCE_DIR}/rtc/inc
    ${CMAKE_CURRENT_SOURCE_DIR}/watchdog/inc
    ${CMAKE_CURRENT_SOURCE_DIR}/fsmc/inc
    ${CMAKE_CURRENT_SOURCE_DIR}/sdio/inc
    ${CMAKE_CURRENT_SOURCE_DIR}/dcmi/inc
    ${CMAKE_CURRENT_SOURCE_DIR}/ltdc/inc
    ${CMAKE_CURRENT_SOURCE_DIR}/hdmi_cec/inc
    ${CMAKE_CURRENT_SOURCE_DIR}/sai/inc
    ${CMAKE_CURRENT_SOURCE_DIR}/i2c/inc
    ${CMAKE_CURRENT_SOURCE_DIR}/i2s/inc
    ${CMAKE_CURRENT_SOURCE_DIR}/usb/inc
)

target_link_libraries(bsp PUBLIC
    stm32cubemx
)

target_compile_definitions(bsp PUBLIC BSP_PLATFORM_STM32=1)

function(bsp_add_optional_source_any option_name source_file)
    string(TOUPPER "${option_name}" option_upper)
    set(header_names ${ARGN})
    option(BSP_ENABLE_${option_upper} "Build BSP ${option_name} wrapper when its CubeMX header is available" ON)
    if(NOT BSP_ENABLE_${option_upper})
        return()
    endif()

    set(search_dirs
        ${CMAKE_SOURCE_DIR}
        ${CMAKE_SOURCE_DIR}/Core/Inc
        ${CMAKE_SOURCE_DIR}/Inc
        ${CMAKE_SOURCE_DIR}/USB_DEVICE/App
        ${CMAKE_SOURCE_DIR}/Middlewares/ST/STM32_USB_Device_Library/Class/CDC/Inc
    )

    if(TARGET stm32cubemx)
        get_target_property(stm32cubemx_interface_includes stm32cubemx INTERFACE_INCLUDE_DIRECTORIES)
        get_target_property(stm32cubemx_private_includes stm32cubemx INCLUDE_DIRECTORIES)
        if(stm32cubemx_interface_includes)
            list(APPEND search_dirs ${stm32cubemx_interface_includes})
        endif()
        if(stm32cubemx_private_includes)
            list(APPEND search_dirs ${stm32cubemx_private_includes})
        endif()
    endif()

    find_file(BSP_${option_upper}_HEADER
        NAMES ${header_names}
        PATHS ${search_dirs}
        NO_DEFAULT_PATH
    )

    if(BSP_${option_upper}_HEADER)
        target_sources(bsp PRIVATE ${source_file})
        target_compile_definitions(bsp PUBLIC BSP_BUILD_${option_upper}=1)
    else()
        message(STATUS "Skip BSP ${option_name}: none of ${header_names} was found")
    endif()
endfunction()

function(bsp_add_optional_source option_name header_name source_file)
    bsp_add_optional_source_any(${option_name} ${source_file} ${header_name})
endfunction()

bsp_add_optional_source_any(clock clock/src/clock.cpp main.h)
bsp_add_optional_source_any(gpio gpio/src/gpio.cpp gpio.h main.h)
bsp_add_optional_source_any(flash flash/src/flash.cpp main.h)
bsp_add_optional_source_any(can can/src/can.cpp can.h fdcan.h)
bsp_add_optional_source(spi spi.h spi/src/spi.cpp)
bsp_add_optional_source(uart usart.h uart/src/uart.cpp)
bsp_add_optional_source(tim_input tim.h tim/src/pwm_input_capture.cpp)
bsp_add_optional_source(tim_pwm tim.h tim/src/pwm_output.cpp)
bsp_add_optional_source(tim_encoder tim.h tim/src/encoder.cpp)
bsp_add_optional_source(tim_interrupt tim.h tim/src/timer_interrupt.cpp)
bsp_add_optional_source(adc adc.h adc/src/adc_dma.cpp)
bsp_add_optional_source(dac dac.h dac/src/dac.cpp)
bsp_add_optional_source(rtc rtc.h rtc/src/rtc.cpp)
bsp_add_optional_source_any(watchdog watchdog/src/watchdog.cpp iwdg.h wwdg.h)
bsp_add_optional_source_any(fsmc fsmc/src/fsmc.cpp fsmc.h fmc.h)
bsp_add_optional_source_any(sdio sdio/src/sdio.cpp sdio.h sdmmc.h)
bsp_add_optional_source(dcmi dcmi.h dcmi/src/dcmi.cpp)
bsp_add_optional_source(ltdc ltdc.h ltdc/src/ltdc.cpp)
bsp_add_optional_source_any(hdmi_cec hdmi_cec/src/hdmi_cec.cpp cec.h hdmi_cec.h)
bsp_add_optional_source(sai sai.h sai/src/sai.cpp)
bsp_add_optional_source(i2c i2c.h i2c/src/i2c.cpp)
bsp_add_optional_source(i2s i2s.h i2s/src/i2s.cpp)
bsp_add_optional_source(usb usb_device.h usb/src/usb_cdc.cpp)
