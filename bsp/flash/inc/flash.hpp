#ifndef BSP_FLASH_HPP_
#define BSP_FLASH_HPP_

#include "bsp_status.hpp"

#if __has_include("main.h")
#define BSP_HAS_FLASH 1
#include "main.h"

#include <cstddef>
#include <cstdint>

namespace bsp::stm32 {

/**
 * @brief STM32 内部 Flash 薄封装。
 *
 * 不同 STM32 系列的页/扇区擦除结构差异较大，擦除动作由用户注入回调。
 */
class FlashMemory {
public:
    using EraseCallback = Status (*)(std::uint32_t address, std::size_t length, void* context);

    struct Config {
        EraseCallback erase_callback = nullptr; /**< 用户提供的页/扇区擦除函数。*/
        void* erase_context = nullptr;          /**< 擦除函数上下文。*/
        bool auto_lock = true;                  /**< 写入/擦除后是否自动重新上锁。*/
    };

    FlashMemory();

    Status init(const Config& config);
    Status unlock();
    Status lock();
    Status erase(std::uint32_t address, std::size_t length);
    Status program_word(std::uint32_t address, std::uint32_t value);
    Status program_words(std::uint32_t address, const std::uint32_t* data, std::size_t word_count);

    std::uint32_t read_word(std::uint32_t address) const;
    Error last_error() const;

private:
    Status set_error(Status status, const char* message, std::uint32_t hal_error = 0U);
    Status map_hal_status(HAL_StatusTypeDef status, const char* message);

    Config config_;
    Error last_error_;
    bool initialized_;
};

/**
 * @brief 简单 EEPROM 仿真，用固定 Flash 区域保存参数块。
 */
class EepromEmulator {
public:
    struct Config {
        FlashMemory* flash = nullptr;       /**< FlashMemory 对象。*/
        std::uint32_t base_address = 0U;    /**< 仿真区域起始地址。*/
        std::size_t size = 0U;              /**< 仿真区域字节数。*/
        bool erase_before_write = true;     /**< 写入前是否调用擦除回调。*/
    };

    EepromEmulator();

    Status init(const Config& config);
    Status format();
    Status write_bytes(std::size_t offset, const void* data, std::size_t length);
    Status read_bytes(std::size_t offset, void* data, std::size_t length) const;
    Error last_error() const;

private:
    Status validate_range(std::size_t offset, std::size_t length) const;
    Status set_error(Status status, const char* message, std::uint32_t hal_error = 0U) const;

    Config config_;
    mutable Error last_error_;
    bool initialized_;
};

}  // namespace bsp::stm32

namespace bsp {
using FlashMemory = stm32::FlashMemory;
using EepromEmulator = stm32::EepromEmulator;
}

#else
#define BSP_HAS_FLASH 0
#endif

#endif  // BSP_FLASH_HPP_
