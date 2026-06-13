#ifndef BSP_SAI_HPP_
#define BSP_SAI_HPP_

#include "bsp_status.hpp"

#if __has_include("sai.h")
#define BSP_HAS_SAI 1
#include "sai.h"

#include <cstddef>
#include <cstdint>

namespace bsp::stm32 {

/**
 * @brief STM32 SAI 音频总线封装。
 *
 * SAI 可用于音频 codec、数字麦克风、TDM、多声道音频等场景。缓冲区单位按 HAL
 * `uint8_t*` 接口传入，实际采样位宽和声道解释由 CubeMX SAI 配置决定。
 */
class SaiBus {
public:
    using TransferCallback = void (*)(SaiBus& bus, void* context);
    using ErrorCallback = void (*)(SaiBus& bus, const Error& error, void* context);

    struct Config {
        std::uint8_t* tx_buffer = nullptr;      /**< 发送缓冲区。 */
        std::size_t tx_length = 0U;             /**< 发送数据长度。 */
        std::uint8_t* rx_buffer = nullptr;      /**< 接收缓冲区。 */
        std::size_t rx_length = 0U;             /**< 接收数据长度。 */
        TransferMode tx_mode = TransferMode::blocking; /**< 发送模式。 */
        TransferMode rx_mode = TransferMode::blocking; /**< 接收模式。 */
        std::uint32_t timeout_ms = kDefaultTimeoutMs;  /**< 阻塞操作超时。 */
        TransferCallback tx_callback = nullptr; /**< 发送完成回调。 */
        void* tx_context = nullptr;             /**< 发送回调上下文。 */
        TransferCallback rx_callback = nullptr; /**< 接收完成回调。 */
        void* rx_context = nullptr;             /**< 接收回调上下文。 */
        ErrorCallback error_callback = nullptr; /**< 错误回调。 */
        void* error_context = nullptr;          /**< 错误回调上下文。 */
    };

    explicit SaiBus(SAI_HandleTypeDef& handle);

    Status init(const Config& config);
    Status transmit();
    Status receive();
    Status transmit(std::uint8_t* data, std::size_t length, std::uint32_t timeout_ms = kDefaultTimeoutMs);
    Status receive(std::uint8_t* data, std::size_t length, std::uint32_t timeout_ms = kDefaultTimeoutMs);
    Status stop_dma();
    std::uint8_t* get_rx_data();
    const std::uint8_t* get_rx_data() const;
    std::uint8_t* get_tx_data();
    const std::uint8_t* get_tx_data() const;
    Error last_error() const;
    SAI_HandleTypeDef* native_handle() const;

    static SaiBus* from_handle(SAI_HandleTypeDef* handle);
    void handle_tx_complete();
    void handle_rx_complete();
    void handle_error();

private:
    static constexpr std::size_t kMaxInstances = 4U;

    Status register_instance();
    Status validate_buffer(const void* buffer, std::size_t length);
    bool length_fits_hal(std::size_t length) const;
    Status set_error(Status status, const char* message, std::uint32_t hal_error = 0U);
    Status map_hal_status(HAL_StatusTypeDef status, const char* message);

    SAI_HandleTypeDef* handle_;
    Config config_;
    Error last_error_;

    static SaiBus* instances_[kMaxInstances];
};

}  // namespace bsp::stm32

namespace bsp {
using SaiBus = stm32::SaiBus;
}

#else
#define BSP_HAS_SAI 0
#endif

#endif  // BSP_SAI_HPP_
