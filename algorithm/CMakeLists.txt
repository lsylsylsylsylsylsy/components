cmake_minimum_required(VERSION 3.22)

# Algorithm library used by device-level drivers.
add_library(algorithm STATIC)

option(COMPONENTS_GRAPHICS_ENABLE_U8G2 "Enable U8g2 graphics renderer adapter" OFF)
option(COMPONENTS_GRAPHICS_ENABLE_LVGL "Enable LVGL graphics renderer adapter" OFF)
option(COMPONENTS_GRAPHICS_ENABLE_THORVG "Enable ThorVG graphics renderer adapter" OFF)

target_sources(algorithm PRIVATE
    mahony/src/mahony.cpp
    pid/src/pid_math.cpp
    pid/src/pid_limit.cpp
    pid/src/pid_error.cpp
    pid/src/pid_setpoint_ramp.cpp
    pid/src/pid_deadband.cpp
    pid/src/pid_integral.cpp
    pid/src/pid_derivative.cpp
    pid/src/pid_feedforward.cpp
    pid/src/pid.cpp
    crc/src/crc.cpp
    graphics/src/graphics_types.cpp
    graphics/src/graphics_command.cpp
    graphics/src/graphics_layer.cpp
    graphics/src/graphics_renderer.cpp
    graphics/src/graphics_basic_renderer.cpp
    fliter/src/common/filter_math.cpp
    fliter/src/iir/iir_filter.cpp
    fliter/src/td/td_filter.cpp
    fliter/src/ramp/ramp_filter.cpp
)

target_include_directories(algorithm PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/mahony/inc
    ${CMAKE_CURRENT_SOURCE_DIR}/pid/inc
    ${CMAKE_CURRENT_SOURCE_DIR}/crc/inc
    ${CMAKE_CURRENT_SOURCE_DIR}/graphics/inc
    ${CMAKE_CURRENT_SOURCE_DIR}/fliter/inc
)

if(COMPONENTS_GRAPHICS_ENABLE_U8G2)
    set(U8G2_ROOT ${CMAKE_SOURCE_DIR}/third_party/u8g2)
    if(EXISTS ${U8G2_ROOT}/csrc/u8g2.h)
        file(GLOB U8G2_SOURCES CONFIGURE_DEPENDS ${U8G2_ROOT}/csrc/*.c)
        add_library(u8g2 STATIC ${U8G2_SOURCES})
        target_include_directories(u8g2 PUBLIC ${U8G2_ROOT}/csrc)
        target_compile_definitions(algorithm PUBLIC ALGORITHM_GRAPHICS_ENABLE_U8G2=1)
        target_sources(algorithm PRIVATE graphics/src/graphics_u8g2_renderer.cpp)
        target_include_directories(algorithm PUBLIC ${U8G2_ROOT}/csrc)
        target_link_libraries(algorithm PUBLIC u8g2)
    else()
        message(FATAL_ERROR "COMPONENTS_GRAPHICS_ENABLE_U8G2=ON but third_party/u8g2/csrc/u8g2.h was not found")
    endif()
endif()

if(COMPONENTS_GRAPHICS_ENABLE_LVGL)
    set(LVGL_ROOT ${CMAKE_SOURCE_DIR}/third_party/lvgl)
    if(EXISTS ${LVGL_ROOT}/lvgl.h)
        target_compile_definitions(algorithm PUBLIC ALGORITHM_GRAPHICS_ENABLE_LVGL=1)
        target_sources(algorithm PRIVATE graphics/src/graphics_lvgl_renderer.cpp)
        target_include_directories(algorithm PUBLIC ${LVGL_ROOT})
    else()
        message(FATAL_ERROR "COMPONENTS_GRAPHICS_ENABLE_LVGL=ON but third_party/lvgl/lvgl.h was not found")
    endif()
endif()

if(COMPONENTS_GRAPHICS_ENABLE_THORVG)
    set(THORVG_ROOT ${CMAKE_SOURCE_DIR}/third_party/thorvg)
    if(EXISTS ${THORVG_ROOT}/inc/thorvg.h)
        target_compile_definitions(algorithm PUBLIC ALGORITHM_GRAPHICS_ENABLE_THORVG=1)
        target_sources(algorithm PRIVATE graphics/src/graphics_thorvg_renderer.cpp)
        target_include_directories(algorithm PUBLIC ${THORVG_ROOT}/inc)
    else()
        message(FATAL_ERROR "COMPONENTS_GRAPHICS_ENABLE_THORVG=ON but third_party/thorvg/inc/thorvg.h was not found")
    endif()
endif()
