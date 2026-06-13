#ifndef BSP_HDMI_CEC_HPP_
#define BSP_HDMI_CEC_HPP_

#include "bsp_status.hpp"

#if __has_include("cec.h") || __has_include("hdmi_cec.h")
#define BSP_HAS_HDMI_CEC 1
#if __has_include("cec.h")
#include "cec.h"
#else
#include "hdmi_cec.h"
#endif

#include <cstddef>
#include <cstdint>

namespace bsp::stm32 {

/**
 * @brief STM32 HDMI-CEC 总线封装。
 *
 * CEC 用于 HDMI 设备之间的低速控制消息，例如电视遥控、设备唤醒和输入源切换。
 */
class HdmiCecBus {
public:
    using TransferCallback = void (*)(HdmiCecBus& bus, void* context);
    using ReceiveCallback = void (*)(HdmiCecBus& bus, const std::uint8_t* data, std::size_t length, void* context);
    using ErrorCallback = void (*)(HdmiCecBus& bus, const Error& error, void* context);

    struct Config {
        std::uint8_t own_address = 0U;          /**< CEC 逻辑地址，通常由应用层分配。 */
        std::uint8_t* rx_buffer = nullptr;      /**< 接收帧缓冲区。 */
        std::size_t rx_capacity = 0U;           /**< 接收帧缓冲区容量。 */
        std::uint32_t timeout_ms = kDefaultTimeoutMs; /**< 阻塞发送超时。 */
        TransferCallback tx_callback = nullptr; /**< 发送完成回调。 */
        void* tx_context = nullptr;             /**< 发送回调上下文。 */
        ReceiveCallback rx_callback = nullptr;  /**< 接收完成回调。 */
        void* rx_context = nullptr;             /**< 接收回调上下文。 */
        ErrorCallback error_callback = nullptr; /**< 错误回调。 */
        void* error_context = nullptr;          /**< 错误回调上下文。 */
    };

    explicit HdmiCecBus(CEC_HandleTypeDef& handle);

    Status init(const Config& config);
    Status set_own_address(std::uint8_t own_address);
    Status transmit(std::uint8_t initiator_address,
                    std::uint8_t destination_address,
                    const std::uint8_t* data,
                    std::size_t length,
                    bool interrupt = true);
    Status read_received_frame(std::uint8_t* data, std::size_t capacity, std::size_t& length);
    std::uint8_t* get_rx_data();
    const std::uint8_t* get_rx_data() const;
    std::size_t get_rx_length() const;
    Error last_error() const;
    CEC_HandleTypeDef* native_handle() const;

    static HdmiCecBus* from_handle(CEC_HandleTypeDef* handle);
    void handle_tx_complete();
    void handle_rx_complete(std::size_t length);
    void handle_error();

private:
    static constexpr std::size_t kMaxInstances = 2U;

    Status register_instance();
    Status validate_buffer(const void* buffer, std::size_t length);
    bool length_fits_hal(std::size_t length) const;
    Status set_error(Status status, const char* message, std::uint32_t hal_error = 0U);
    Status map_hal_status(HAL_StatusTypeDef status, const char* message);

    CEC_HandleTypeDef* handle_;
    Config config_;
    Error last_error_;
    std::size_t rx_length_;

    static HdmiCecBus* instances_[kMaxInstances];
};

}  // namespace bsp::stm32

namespace bsp {
using HdmiCecBus = stm32::HdmiCecBus;
}

#else
#define BSP_HAS_HDMI_CEC 0
#endif

#endif  // BSP_HDMI_CEC_HPP_
