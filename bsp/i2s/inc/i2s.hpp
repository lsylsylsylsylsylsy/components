#ifndef BSP_I2S_HPP_
#define BSP_I2S_HPP_

#include "bsp_status.hpp"

#if __has_include("i2s.h")
#define BSP_HAS_I2S 1
#include "i2s.h"

#include <cstddef>
#include <cstdint>

namespace bsp::stm32 {

/**
 * @brief STM32 HAL I2S 收发封装。
 *
 * I2S 数据宽度按 HAL 接口使用 `uint16_t` 缓冲区，具体单声道/立体声和
 * 16/24/32 位数据解释由 CubeMX 配置和外部音频设备协议决定。
 */
class I2sBus {
public:
    /** @brief I2S 传输完成回调。 */
    using TransferCallback = void (*)(I2sBus& bus, void* context);

    /** @brief I2S 错误回调。 */
    using ErrorCallback = void (*)(I2sBus& bus, const Error& error, void* context);

    /**
     * @brief I2S 初始化配置。
     */
    struct Config {
        std::uint16_t* tx_buffer = nullptr;     /**< 发送样本缓冲区。 */
        std::size_t tx_length = 0U;             /**< 发送样本数量。 */
        std::uint16_t* rx_buffer = nullptr;     /**< 接收样本缓冲区。 */
        std::size_t rx_length = 0U;             /**< 接收样本数量。 */
        TransferMode tx_mode = TransferMode::blocking; /**< 发送模式。 */
        TransferMode rx_mode = TransferMode::blocking; /**< 接收模式。 */
        std::uint32_t timeout_ms = kDefaultTimeoutMs;  /**< 阻塞操作超时。 */
        TransferCallback tx_callback = nullptr; /**< 异步发送完成回调。 */
        void* tx_context = nullptr;             /**< 发送回调上下文。 */
        TransferCallback rx_callback = nullptr; /**< 异步接收完成回调。 */
        void* rx_context = nullptr;             /**< 接收回调上下文。 */
        ErrorCallback error_callback = nullptr; /**< 错误回调。 */
        void* error_context = nullptr;          /**< 错误回调上下文。 */
    };

    /** @brief 绑定 CubeMX 生成的 I2S 句柄。 */
    explicit I2sBus(I2S_HandleTypeDef& handle);

    /** @brief 保存 I2S 配置。 */
    Status init(const Config& config);

    /** @brief 按配置发送 I2S 样本。 */
    Status transmit();

    /** @brief 按配置接收 I2S 样本。 */
    Status receive();

    /** @brief 获取接收样本缓冲区。 */
    std::uint16_t* get_rx_data();
    const std::uint16_t* get_rx_data() const;

    /** @brief 获取发送样本缓冲区。 */
    std::uint16_t* get_tx_data();
    const std::uint16_t* get_tx_data() const;

    /** @brief 获取最近一次错误。 */
    Error last_error() const;

    /** @brief 获取底层 HAL I2S 句柄。 */
    I2S_HandleTypeDef* native_handle() const;

    /** @brief 根据 HAL I2S 句柄查找对象。 */
    static I2sBus* from_handle(I2S_HandleTypeDef* handle);

    /** @brief HAL 发送完成事件入口。 */
    void handle_tx_complete();

    /** @brief HAL 接收完成事件入口。 */
    void handle_rx_complete();

    /** @brief HAL 错误事件入口。 */
    void handle_error();

private:
    static constexpr std::size_t kMaxInstances = 2U;

    Status register_instance();
    Status validate_buffer(const void* buffer, std::size_t length);
    bool length_fits_hal(std::size_t length) const;
    Status set_error(Status status, const char* message, std::uint32_t hal_error = 0U);
    Status map_hal_status(HAL_StatusTypeDef status, const char* message);

    I2S_HandleTypeDef* handle_;
    Config config_;
    Error last_error_;

    static I2sBus* instances_[kMaxInstances];
};

}  // namespace bsp::stm32

namespace bsp {
using I2sBus = stm32::I2sBus;
}

#else
#define BSP_HAS_I2S 0
#endif

#endif  // BSP_I2S_HPP_
