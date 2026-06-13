#ifndef BSP_USB_CDC_HPP_
#define BSP_USB_CDC_HPP_

#include "bsp_status.hpp"

#if __has_include("usb_device.h") && __has_include("usbd_cdc_if.h")
#define BSP_HAS_USB_CDC 1
#include "usb_device.h"
#include "usbd_cdc_if.h"

#include <cstddef>
#include <cstdint>

namespace bsp::stm32 {

/**
 * @brief CubeMX USB CDC 虚拟串口封装。
 *
 * 发送仍调用 CubeMX 生成的 `CDC_Transmit_FS`；接收需要在
 * `CDC_Receive_FS` 中手动调用 `dispatch_rx()` 将数据交给本对象。
 */
class UsbCdcPort {
public:
    /** @brief USB CDC 接收回调。 */
    using RxCallback = void (*)(UsbCdcPort& port, const std::uint8_t* data, std::size_t length, void* context);

    /** @brief USB CDC 发送完成回调。 */
    using TxCallback = void (*)(UsbCdcPort& port, void* context);

    /**
     * @brief USB CDC 初始化配置。
     */
    struct Config {
        std::uint8_t* rx_buffer = nullptr; /**< 保存最近一次 USB 接收数据的缓冲区。 */
        std::size_t rx_capacity = 0U;      /**< 接收缓冲区容量。 */
        RxCallback rx_callback = nullptr;  /**< 收到数据后的用户回调。 */
        void* rx_context = nullptr;        /**< 接收回调上下文。 */
        TxCallback tx_callback = nullptr;  /**< 发送完成回调。 */
        void* tx_context = nullptr;        /**< 发送回调上下文。 */
    };

    /** @brief 构造并注册默认 USB CDC 对象。 */
    UsbCdcPort();

    /** @brief 保存 USB CDC 配置。 */
    Status init(const Config& config);

    /** @brief 发送二进制数据。 */
    Status transmit(const std::uint8_t* data, std::size_t length);

    /** @brief 发送 C 字符串，不包含结尾 '\0'。 */
    Status transmit(const char* text);

    /** @brief 获取最近一次接收数据。 */
    const std::uint8_t* get_rx_data() const;

    /** @brief 获取最近一次接收长度。 */
    std::size_t rx_length() const;

    /** @brief 获取最近一次错误。 */
    Error last_error() const;

    /** @brief 获取默认 USB CDC 对象。 */
    static UsbCdcPort* default_port();

    /** @brief 从 CubeMX CDC 接收回调分发数据。 */
    static void dispatch_rx(std::uint8_t* data, std::uint32_t length);

    /** @brief 从 USB 发送完成钩子分发事件。 */
    static void dispatch_tx_complete();

private:
    static constexpr std::size_t kMaxInstances = 1U;

    Status register_instance();
    Status set_error(Status status, const char* message, std::uint32_t hal_error = 0U);

    Config config_;
    std::size_t rx_length_;
    Error last_error_;

    static UsbCdcPort* instances_[kMaxInstances];
};

}  // namespace bsp::stm32

namespace bsp {
using UsbCdcPort = stm32::UsbCdcPort;
}

#else
#define BSP_HAS_USB_CDC 0
#endif

#endif  // BSP_USB_CDC_HPP_
