cmake_minimum_required(VERSION 3.22)

project(stm32_components LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(COMPONENTS_PLATFORM "stm32" CACHE STRING "Target platform for components: stm32, esp, ros")
set_property(CACHE COMPONENTS_PLATFORM PROPERTY STRINGS stm32 esp ros)

if(NOT COMPONENTS_PLATFORM STREQUAL "stm32")
    message(FATAL_ERROR "Only COMPONENTS_PLATFORM=stm32 is implemented now. Add a BSP namespace folder for ${COMPONENTS_PLATFORM} before enabling it.")
endif()

add_subdirectory(algorithm)
add_subdirectory(bsp)
add_subdirectory(device)

add_library(stm32_components INTERFACE)

target_link_libraries(stm32_components INTERFACE
    device
)

add_library(components ALIAS stm32_components)
