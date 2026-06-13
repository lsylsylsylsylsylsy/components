cmake_minimum_required(VERSION 3.22)

add_library(device STATIC)

target_sources(device PRIVATE
    common/src/device_dummy.cpp
)

target_include_directories(device PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/common/inc
    ${CMAKE_CURRENT_SOURCE_DIR}/motor/inc
    ${CMAKE_CURRENT_SOURCE_DIR}/imu/inc
    ${CMAKE_CURRENT_SOURCE_DIR}/screen/inc
    ${CMAKE_CURRENT_SOURCE_DIR}/sensor/inc
    ${CMAKE_CURRENT_SOURCE_DIR}/remote/inc
    ${CMAKE_CURRENT_SOURCE_DIR}/servo/inc
)

target_link_libraries(device PUBLIC
    bsp
    algorithm
)

function(device_find_header result_var header_name)
    set(search_dirs
        ${CMAKE_SOURCE_DIR}
        ${CMAKE_SOURCE_DIR}/Core/Inc
        ${CMAKE_SOURCE_DIR}/Inc
        ${CMAKE_SOURCE_DIR}/USB_DEVICE/App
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

    string(MAKE_C_IDENTIFIER "${header_name}" header_id)
    find_file(DEVICE_HEADER_${header_id}
        NAMES ${header_name}
        PATHS ${search_dirs}
        NO_DEFAULT_PATH
    )

    if(DEVICE_HEADER_${header_id})
        set(${result_var} TRUE PARENT_SCOPE)
    else()
        set(${result_var} FALSE PARENT_SCOPE)
    endif()
endfunction()

device_find_header(HAS_CAN_H can.h)
device_find_header(HAS_FDCAN_H fdcan.h)
device_find_header(HAS_SPI_H spi.h)
device_find_header(HAS_TIM_H tim.h)
device_find_header(HAS_ADC_H adc.h)
device_find_header(HAS_I2C_H i2c.h)
device_find_header(HAS_GPIO_H gpio.h)
device_find_header(HAS_MAIN_H main.h)
device_find_header(HAS_FSMC_H fsmc.h)
device_find_header(HAS_FMC_H fmc.h)

if(HAS_CAN_H OR HAS_FDCAN_H)
    target_sources(device PRIVATE
        motor/src/motor.cpp
        motor/src/DJI.cpp
        motor/src/M2006.cpp
        motor/src/M3508.cpp
        motor/src/GM6020.cpp
        motor/src/Damiao.cpp
        motor/src/DamiaoJ3507.cpp
        motor/src/DamiaoJ4310.cpp
        motor/src/DamiaoJ4340.cpp
        motor/src/DamiaoJ6006.cpp
        motor/src/DamiaoJ6248P.cpp
        motor/src/DamiaoJ8006.cpp
        motor/src/DamiaoJ8009.cpp
        motor/src/DamiaoJ8520P.cpp
        motor/src/DamiaoJ10010.cpp
        motor/src/DamiaoJ10422P.cpp
        motor/src/DamiaoS2325.cpp
        motor/src/DamiaoS3519.cpp
        motor/src/DamiaoH3510.cpp
        motor/src/DamiaoH55.cpp
        motor/src/DamiaoH6215.cpp
        motor/src/DamiaoH65.cpp
        motor/src/DamiaoG6220.cpp
        motor/src/DamiaoD5730.cpp
        motor/src/DamiaoJH11_51.cpp
        motor/src/DamiaoJH11_101.cpp
        motor/src/DamiaoJH14_51.cpp
        motor/src/DamiaoJH14_101.cpp
        motor/src/DamiaoJH17_51.cpp
        motor/src/DamiaoJH17_101.cpp
    )
else()
    message(STATUS "Skip motor devices: neither can.h nor fdcan.h was found")
endif()

if(HAS_SPI_H)
    target_sources(device PRIVATE
        imu/src/BMI.cpp
    )
else()
    message(STATUS "Skip BMI088: spi.h was not found")
endif()

if(HAS_I2C_H)
    target_sources(device PRIVATE
        imu/src/MPU6050.cpp
    )
else()
    message(STATUS "Skip MPU6050: i2c.h was not found")
endif()

if(HAS_MAIN_H AND (HAS_GPIO_H OR HAS_I2C_H))
    target_sources(device PRIVATE
        screen/src/lcd1602.cpp
    )
else()
    message(STATUS "Skip LCD1602: BSP Clock/GPIO headers were not found")
endif()

if(HAS_MAIN_H AND (HAS_I2C_H OR (HAS_SPI_H AND (HAS_GPIO_H OR HAS_MAIN_H))))
    target_sources(device PRIVATE
        screen/src/mono_screen.cpp
        screen/src/SSD1306.cpp
        screen/src/SH1106.cpp
    )
else()
    message(STATUS "Skip IIC/SPI mono screens: main.h and i2c.h/spi.h were not found")
endif()

if(HAS_MAIN_H AND HAS_SPI_H AND (HAS_GPIO_H OR HAS_MAIN_H))
    target_sources(device PRIVATE
        screen/src/tft_rgb565_screen.cpp
        screen/src/PCD8544.cpp
        screen/src/ST7920.cpp
        screen/src/ST7789.cpp
        screen/src/ILI9341.cpp
        screen/src/ST7735.cpp
        screen/src/GC9A01.cpp
        screen/src/ILI9486.cpp
        screen/src/ILI9488.cpp
        screen/src/ST7796.cpp
        screen/src/ST7565.cpp
        screen/src/UC1701.cpp
        screen/src/UC1609C.cpp
        screen/src/epaper_bw_screen.cpp
        screen/src/SSD1680.cpp
        screen/src/SSD1681.cpp
        screen/src/UC8176.cpp
        screen/src/IL0373.cpp
    )
else()
    message(STATUS "Skip SPI graphic screens: main.h, spi.h, or GPIO headers were not found")
endif()

if(HAS_MAIN_H AND (HAS_FSMC_H OR HAS_FMC_H))
    target_sources(device PRIVATE
        screen/src/parallel_rgb565_screen.cpp
        screen/src/SSD1963.cpp
        screen/src/NT35510.cpp
        screen/src/RM68140.cpp
        screen/src/HX8357.cpp
    )
else()
    message(STATUS "Skip FSMC/FMC parallel screens: main.h and fsmc.h/fmc.h were not found")
endif()

if(HAS_ADC_H AND HAS_TIM_H AND (HAS_GPIO_H OR HAS_MAIN_H))
    target_sources(device PRIVATE
        sensor/src/TSL1401.cpp
    )
else()
    message(STATUS "Skip TSL1401: adc.h, tim.h, or GPIO headers were not found")
endif()

if(HAS_TIM_H)
    target_sources(device PRIVATE
        remote/src/HT6A.cpp
        servo/src/Servo.cpp
    )
else()
    message(STATUS "Skip HT6A/Servo: tim.h was not found")
endif()
