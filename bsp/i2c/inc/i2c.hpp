#ifndef BSP_I2C_HPP_
#define BSP_I2C_HPP_

#include "bsp_status.hpp"

#if __has_include("i2c.h")
#define BSP_HAS_I2C 1
#include "i2c.h"

#include <cstddef>
#include <cstdint>

namespace bsp::stm32 {

/**
 * @brief STM32 HAL I2C 主机通信封装。
 *
 * 对一个 `I2C_HandleTypeDef` 进行对象化管理，支持普通主机收发和寄存器
 * 读写。异步传输完成后由 HAL 回调通过静态注册表分发到对应对象。
 */
class I2cBus {
public:
    /** @brief I2C 传输完成回调。 */
    using TransferCallback = void (*)(I2cBus& bus, void* context);

    /** @brief I2C 错误回调。 */
    using ErrorCallback = void (*)(I2cBus& bus, const Error& error, void* context);

    /**
     * @brief I2C 初始化配置。
     */
    struct Config {
        std::uint16_t device_address = 0U;    /**< HAL 使用的 8 位设备地址。 */
        std::uint8_t* tx_buffer = nullptr;    /**< 默认发送缓冲区。 */
        std::size_t tx_length = 0U;           /**< 默认发送长度。 */
        std::uint8_t* rx_buffer = nullptr;    /**< 默认接收缓冲区。 */
        std::size_t rx_length = 0U;           /**< 默认接收长度。 */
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

    /** @brief 绑定 CubeMX 生成的 I2C 句柄。 */
    explicit I2cBus(I2C_HandleTypeDef& handle);

    /** @brief 保存 I2C 配置。 */
    Status init(const Config& config);

    /** @brief 按配置执行主机发送。 */
    Status transmit();

    /** @brief 按配置执行主机接收。 */
    Status receive();

    /** @brief 使用指定地址和缓冲区执行一次阻塞主机发送。*/
    Status master_transmit(std::uint16_t device_address,
                           const std::uint8_t* data,
                           std::size_t length,
                           std::uint32_t timeout_ms = kDefaultTimeoutMs);

    /** @brief 使用指定地址和缓冲区执行一次阻塞主机接收。*/
    Status master_receive(std::uint16_t device_address,
                          std::uint8_t* data,
                          std::size_t length,
                          std::uint32_t timeout_ms = kDefaultTimeoutMs);

    /** @brief 向从设备寄存器写入数据。 */
    Status mem_write(std::uint16_t memory_address,
                     std::uint16_t memory_address_size,
                     const std::uint8_t* data,
                     std::size_t length);

    /** @brief 从从设备寄存器读取数据。 */
    Status mem_read(std::uint16_t memory_address,
                    std::uint16_t memory_address_size,
                    std::uint8_t* data,
                    std::size_t length);

    /** @brief 检查从设备是否应答。 */
    Status is_device_ready(std::uint32_t trials = 2U);

    /** @brief 获取内部接收缓冲区。 */
    std::uint8_t* get_rx_data();
    const std::uint8_t* get_rx_data() const;
    std::uint8_t* getrxdata();
    const std::uint8_t* getrxdata() const;

    /** @brief 获取内部发送缓冲区。 */
    std::uint8_t* get_tx_data();
    const std::uint8_t* get_tx_data() const;
    std::uint8_t* gettxdata();
    const std::uint8_t* gettxdata() const;

    /** @brief 获取最近一次错误。 */
    Error last_error() const;

    /** @brief 获取底层 HAL I2C 句柄。 */
    I2C_HandleTypeDef* native_handle() const;

    /** @brief 根据 HAL I2C 句柄查找对象。 */
    static I2cBus* from_handle(I2C_HandleTypeDef* handle);

    /** @brief HAL 发送完成事件入口。 */
    void handle_tx_complete();

    /** @brief HAL 接收完成事件入口。 */
    void handle_rx_complete();

    /** @brief HAL 错误事件入口。 */
    void handle_error();

private:
    static constexpr std::size_t kMaxInstances = 4U;

    Status register_instance();
    Status validate_buffer(const void* buffer, std::size_t length);
    bool length_fits_hal(std::size_t length) const;
    Status set_error(Status status, const char* message, std::uint32_t hal_error = 0U);
    Status map_hal_status(HAL_StatusTypeDef status, const char* message);

    I2C_HandleTypeDef* handle_;
    Config config_;
    Error last_error_;

    static I2cBus* instances_[kMaxInstances];
};

}  // namespace bsp::stm32

namespace bsp {
using I2cBus = stm32::I2cBus;
}

#else
#define BSP_HAS_I2C 0
#endif

#endif  // BSP_I2C_HPP_
