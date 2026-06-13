#include "usb_cdc.hpp"

#if BSP_HAS_USB_CDC

#include <cstring>

namespace bsp::stm32 {

UsbCdcPort* UsbCdcPort::instances_[UsbCdcPort::kMaxInstances] = {nullptr};

/**
 * @brief 构造 USB CDC 对象并注册为默认端口。
 */
UsbCdcPort::UsbCdcPort()
    : config_{},
      rx_length_(0U),
      last_error_{Status::not_ready, 0U, "USB CDC is not initialized"}
{
    (void)register_instance();
}

/**
 * @brief 保存 USB CDC 接收缓冲区和回调配置。
 */
Status UsbCdcPort::init(const Config& config)
{
    if ((config.rx_buffer == nullptr) || (config.rx_capacity == 0U)) {
        return set_error(Status::invalid_argument, "USB CDC RX buffer is invalid");
    }
    config_ = config;
    rx_length_ = 0U;
    return set_error(Status::ok, "ok");
}

/**
 * @brief 调用 CubeMX 生成的 CDC_Transmit_FS 发送数据。
 */
Status UsbCdcPort::transmit(const std::uint8_t* data, std::size_t length)
{
    if ((data == nullptr) || (length == 0U) || (length > 0xFFFFU)) {
        return set_error(Status::invalid_argument, "USB CDC TX buffer is invalid");
    }

    const std::uint8_t status = CDC_Transmit_FS(const_cast<std::uint8_t*>(data),
                                                static_cast<std::uint16_t>(length));
    if (status == USBD_OK) {
        return set_error(Status::ok, "ok");
    }
    if (status == USBD_BUSY) {
        return set_error(Status::busy, "CDC_Transmit_FS is busy", status);
    }
    return set_error(Status::hal_error, "CDC_Transmit_FS failed", status);
}

/**
 * @brief 发送以 '\0' 结尾的字符串。
 */
Status UsbCdcPort::transmit(const char* text)
{
    if (text == nullptr) {
        return set_error(Status::invalid_argument, "USB CDC TX text is null");
    }
    return transmit(reinterpret_cast<const std::uint8_t*>(text), std::strlen(text));
}

const std::uint8_t* UsbCdcPort::get_rx_data() const { return config_.rx_buffer; }
std::size_t UsbCdcPort::rx_length() const { return rx_length_; }
Error UsbCdcPort::last_error() const { return last_error_; }

UsbCdcPort* UsbCdcPort::default_port()
{
    return instances_[0];
}

/**
 * @brief 从 CDC_Receive_FS 入口复制数据并分发给用户回调。
 */
void UsbCdcPort::dispatch_rx(std::uint8_t* data, std::uint32_t length)
{
    UsbCdcPort* port = default_port();
    if ((port == nullptr) || (data == nullptr) || (length == 0U)) {
        return;
    }

    std::size_t copy_length = static_cast<std::size_t>(length);
    if (copy_length > port->config_.rx_capacity) {
        copy_length = port->config_.rx_capacity;
        port->set_error(Status::overflow, "USB CDC RX buffer overflow");
    } else {
        port->set_error(Status::ok, "ok");
    }

    std::memcpy(port->config_.rx_buffer, data, copy_length);
    port->rx_length_ = copy_length;
    if (port->config_.rx_callback != nullptr) {
        port->config_.rx_callback(*port, port->config_.rx_buffer, port->rx_length_, port->config_.rx_context);
    }
}

/**
 * @brief USB 发送完成事件分发。
 */
void UsbCdcPort::dispatch_tx_complete()
{
    UsbCdcPort* port = default_port();
    if (port == nullptr) {
        return;
    }
    port->set_error(Status::ok, "ok");
    if (port->config_.tx_callback != nullptr) {
        port->config_.tx_callback(*port, port->config_.tx_context);
    }
}

/**
 * @brief USB CDC 当前只维护一个默认端口。
 */
Status UsbCdcPort::register_instance()
{
    if (instances_[0] == nullptr || instances_[0] == this) {
        instances_[0] = this;
        return set_error(Status::ok, "ok");
    }
    return set_error(Status::overflow, "USB CDC supports one default port");
}

Status UsbCdcPort::set_error(Status status, const char* message, std::uint32_t hal_error)
{
    last_error_ = Error{status, hal_error, message};
    return status;
}

}  // namespace bsp::stm32

#endif  // BSP_HAS_USB_CDC
