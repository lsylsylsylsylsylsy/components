#ifndef BSP_CAN_HPP_
#define BSP_CAN_HPP_

#include "bsp_status.hpp"

#if __has_include("can.h") || __has_include("fdcan.h")
#define BSP_HAS_CAN 1
#if __has_include("fdcan.h")
#define BSP_STM32_USE_FDCAN 1
#include "fdcan.h"
#define CAN_RX_FIFO0 FDCAN_RX_FIFO0
#define CAN_RX_FIFO1 FDCAN_RX_FIFO1
struct CAN_FilterTypeDef {};
#else
#define BSP_STM32_USE_CLASSIC_CAN 1
#include "can.h"
#endif

#include <cstddef>
#include <cstdint>

namespace bsp::stm32 {

/**
 * @brief BSP 层使用的 CAN 报文结构。
 */
struct CanFrame {
    std::uint32_t id = 0U;       /**< 11 位标准帧 ID 或 29 位扩展帧 ID。 */
    std::uint8_t dlc = 0U;       /**< 数据长度，合法范围为 0 到 8。 */
    std::uint8_t data[8] = {0U}; /**< 报文数据区，仅前 dlc 个字节有效。 */
    bool extended = false;       /**< true 表示扩展帧，false 表示标准帧。 */
    bool remote = false;         /**< true 表示远程帧，false 表示数据帧。 */
};

/**
 * @brief 对一个 STM32 HAL CAN 句柄进行面向对象封装。
 */
class CanBus {
public:
    /**
     * @brief CAN 接收 FIFO 选择。
     */
    enum class Fifo : std::uint32_t {
        fifo0 = CAN_RX_FIFO0, /**< 使用 CAN RX FIFO0。 */
        fifo1 = CAN_RX_FIFO1, /**< 使用 CAN RX FIFO1。 */
    };

    /**
     * @brief CAN 接收事件触发后调用的用户回调类型。
     *
     * @param bus 收到报文的 CAN 对象。
     * @param frame 已解析的 CAN 报文。
     * @param context 用户在配置结构中传入的上下文指针。
     */
    using RxCallback = void (*)(CanBus& bus, const CanFrame& frame, void* context);

    /**
     * @brief CAN 发送邮箱完成事件触发后调用的用户回调类型。
     *
     * @param bus 完成发送的 CAN 对象。
     * @param mailbox 完成发送的 HAL 邮箱标志。
     * @param context 用户在配置结构中传入的上下文指针。
     */
    using TxMailboxCallback = void (*)(CanBus& bus, std::uint32_t mailbox, void* context);

    /**
     * @brief CAN 错误事件触发后调用的用户回调类型。
     *
     * @param bus 发生错误的 CAN 对象。
     * @param error 对象保存的最近一次错误信息。
     * @param context 用户在配置结构中传入的上下文指针。
     */
    using ErrorCallback = void (*)(CanBus& bus, const Error& error, void* context);

    /**
     * @brief CAN 总线调试快照，用于定位收发链路是否进入 HAL 回调、是否取到 FIFO 数据。
     */
    struct DebugData {
        std::uint32_t rx_irq_count = 0U;                 /**< RX FIFO 挂起回调进入次数。 */
        std::uint32_t rx_frame_count = 0U;               /**< 成功从 FIFO 取出的报文数量。 */
        std::uint32_t tx_request_count = 0U;             /**< transmit() 请求次数。 */
        std::uint32_t tx_success_count = 0U;             /**< HAL 成功接收发送请求次数。 */
        std::uint32_t tx_error_count = 0U;               /**< HAL 发送请求失败次数。 */
        std::uint32_t tx_mailbox_complete_count = 0U;    /**< TX mailbox 完成回调次数。 */
        std::uint32_t error_count = 0U;                  /**< HAL CAN 错误回调次数。 */
        std::uint32_t bus_off_recover_count = 0U;        /**< Bus-Off 自动恢复次数。 */
        std::uint32_t last_rx_fifo = 0U;                 /**< 最近一次触发的 RX FIFO。 */
        std::uint32_t last_rx_id = 0U;                   /**< 最近一次收到的 CAN ID。 */
        std::uint8_t last_rx_dlc = 0U;                   /**< 最近一次收到的 DLC。 */
        std::uint32_t last_tx_id = 0U;                   /**< 最近一次请求发送的 CAN ID。 */
        std::uint32_t last_hal_error = 0U;               /**< 最近一次 HAL CAN 错误位。 */
    };

    /**
     * @brief CAN 对象初始化配置，通常在系统启动时设置一次即可。
     */
    struct Config {
        CanFrame tx_frame = {};                 /**< 对象内部保存的默认发送帧。 */
        CanFrame rx_frame = {};                 /**< 对象内部保存的最近接收帧初始值。 */
        TransferMode tx_mode = TransferMode::blocking; /**< 发送方式：blocking 或 interrupt。 */
        TransferMode rx_mode = TransferMode::blocking; /**< 接收方式：blocking 或 interrupt。 */
        std::uint32_t tx_timeout_ms = kDefaultTimeoutMs; /**< 阻塞发送等待邮箱完成的超时时间。 */
        Fifo rx_fifo = Fifo::fifo0;             /**< receive() 默认读取的 RX FIFO。 */
        bool configure_accept_all_filter = true;/**< true 表示初始化时配置接收所有报文的过滤器。 */
        std::uint32_t filter_bank = 0U;         /**< 接收所有报文过滤器使用的过滤器组。 */
        std::uint32_t slave_start_filter_bank = 14U; /**< CAN1/CAN2 过滤器组分界点。 */
        const CAN_FilterTypeDef* custom_filter = nullptr; /**< 可选自定义过滤器，非空时优先使用。 */
        bool auto_start = true;                 /**< true 表示 init() 内部自动启动 CAN。 */
        RxCallback rx_callback = nullptr;       /**< 中断接收回调。 */
        void* rx_context = nullptr;             /**< 接收回调上下文。 */
        TxMailboxCallback tx_mailbox_callback = nullptr; /**< 发送邮箱完成回调。 */
        void* tx_mailbox_context = nullptr;     /**< 发送邮箱回调上下文。 */
        ErrorCallback error_callback = nullptr; /**< CAN 错误回调。 */
        void* error_context = nullptr;          /**< 错误回调上下文。 */
    };

    /**
     * @brief 将 BSP CAN 对象绑定到 CubeMX 生成的 CAN 句柄。
     *
     * @param handle hcan1、hcan2 或其他已经初始化的 CAN 句柄。
     */
#if defined(BSP_STM32_USE_FDCAN)
    using NativeHandle = FDCAN_HandleTypeDef;
#else
    using NativeHandle = CAN_HandleTypeDef;
#endif

    explicit CanBus(NativeHandle& handle);

    /**
     * @brief 使用初始化配置绑定默认帧、过滤器、收发方式和回调信息。
     *
     * @param config 初始化配置，内部会保存配置内容。
     * @return 配置和 HAL 初始化成功返回 Status::ok，否则返回具体错误状态。
     */
    Status init(const Config& config);

    /**
     * @brief 使用对象内部保存的发送帧进行发送。
     *
     * @return 成功返回 Status::ok，否则返回参数、忙、超时、不支持或 HAL 错误。
     */
    Status transmit();

    /**
     * @brief 从对象配置的 RX FIFO 读取一帧到内部接收帧。
     *
     * @return 成功返回 Status::ok；FIFO 为空返回 Status::no_message；HAL 异常返回对应错误。
     */
    Status receive();

    /**
     * @brief 启动 CAN 外设。
     *
     * @return 成功返回 Status::ok，否则返回映射后的 HAL 错误状态。
     */
    Status start();

    /**
     * @brief 停止 CAN 外设。
     *
     * @return 成功返回 Status::ok，否则返回映射后的 HAL 错误状态。
     */
    Status stop();

    /**
     * @brief 获取对象内部接收帧，业务层可读取最近一次接收结果。
     *
     * @return 接收帧引用。
     */
    CanFrame& get_rx_data();

    /**
     * @brief 获取对象内部接收帧只读引用。
     *
     * @return 接收帧只读引用。
     */
    const CanFrame& get_rx_data() const;

    /**
     * @brief 兼容用户命名习惯的接收帧获取函数。
     *
     * @return 接收帧引用。
     */
    CanFrame& getrxdata();

    /**
     * @brief 兼容用户命名习惯的接收帧只读获取函数。
     *
     * @return 接收帧只读引用。
     */
    const CanFrame& getrxdata() const;

    /**
     * @brief 获取对象内部发送帧，业务层可在 transmit() 前修改。
     *
     * @return 发送帧引用。
     */
    CanFrame& get_tx_data();

    /**
     * @brief 获取对象内部发送帧只读引用。
     *
     * @return 发送帧只读引用。
     */
    const CanFrame& get_tx_data() const;

    /**
     * @brief 兼容用户命名习惯的发送帧获取函数。
     *
     * @return 发送帧引用。
     */
    CanFrame& gettxdata();

    /**
     * @brief 兼容用户命名习惯的发送帧只读获取函数。
     *
     * @return 发送帧只读引用。
     */
    const CanFrame& gettxdata() const;

    /**
     * @brief 获取最近一次 HAL 分配的 CAN 发送邮箱标志。
     *
     * @return HAL 邮箱标志。
     */
    std::uint32_t last_mailbox() const;

    /**
     * @brief 获取该对象最近一次保存的错误信息。
     *
     * @return 包含 BSP 状态、HAL 错误位和诊断文本的错误快照。
     */
    Error last_error() const;

    /**
     * @brief 获取 CAN 调试快照。
     *
     * @return 当前调试统计数据只读引用。
     */
    const DebugData& debug_data() const;

    /**
     * @brief 获取底层 HAL CAN 句柄。
     *
     * @return 当前对象封装的 HAL CAN 句柄指针。
     */
    NativeHandle* native_handle() const;

    /**
     * @brief 根据 HAL CAN 句柄查找对应的 BSP CAN 对象。
     *
     * @param handle HAL 回调传入的 CAN 句柄。
     * @return 找到则返回匹配的 CanBus 对象，否则返回 nullptr。
     */
    static CanBus* from_handle(NativeHandle* handle);

    /**
     * @brief 清空指定 CAN FIFO 中已到达的报文，并逐帧分发给接收回调。
     *
     * @param fifo HAL 原生 FIFO 常量，取 CAN_RX_FIFO0 或 CAN_RX_FIFO1。
     */
    void handle_rx_pending(std::uint32_t fifo);

    /**
     * @brief 将 HAL CAN 邮箱发送完成事件分发给用户回调。
     *
     * @param mailbox 完成发送的 HAL 邮箱标志。
     */
    void handle_tx_mailbox_complete(std::uint32_t mailbox);

    /**
     * @brief 捕获当前 HAL CAN 错误并通知用户错误回调。
     */
    void handle_error();

private:
    static constexpr std::size_t kMaxInstances = 4U;

    /**
     * @brief 将当前对象加入静态句柄到对象的注册表。
     *
     * @return 注册成功或已存在返回 Status::ok；注册表满返回 Status::overflow。
     */
    Status register_instance();

    /**
     * @brief 配置一个接收所有报文的 CAN 过滤器。
     *
     * @return 成功返回 Status::ok，否则返回映射后的 HAL 错误状态。
     */
    Status configure_accept_all();

    /**
     * @brief 应用 HAL CAN 过滤器配置。
     *
     * @param filter 已完整填充的 CAN_FilterTypeDef。
     * @return 成功返回 Status::ok，否则返回映射后的 HAL 错误状态。
     */
#if defined(BSP_STM32_USE_CLASSIC_CAN)
    Status configure_filter(const CAN_FilterTypeDef& filter);
#endif

    /**
     * @brief 打开配置中需要的 CAN 通知。
     *
     * @return 成功返回 Status::ok，否则返回映射后的 HAL 错误状态。
     */
    Status enable_notifications();

    /**
     * @brief 尝试从 Bus-Off 状态恢复 CAN 外设。
     *
     * @return 恢复成功返回 Status::ok，否则返回 HAL 错误映射状态。
     */
    Status recover_from_bus_off();

    /**
     * @brief 保存最近一次错误信息，并返回同一个状态码。
     *
     * @param status 要保存的 BSP 状态。
     * @param message 静态诊断文本。
     * @param hal_error 可选 HAL 错误位。
     * @return 输入的 status。
     */
    Status set_error(Status status, const char* message, std::uint32_t hal_error = 0U);

    /**
     * @brief 将 HAL_StatusTypeDef 转换为 BSP 状态，并保存 HAL 错误位。
     *
     * @param status HAL_CAN_* 函数返回的状态。
     * @param message 非成功状态使用的诊断文本。
     * @return 映射后的 BSP 状态。
     */
    Status map_hal_status(HAL_StatusTypeDef status, const char* message);

    /**
     * @brief 发送前校验 CAN ID 类型、ID 范围和 DLC。
     *
     * @param frame 调用者传入的 CAN 报文。
     * @return 报文可转换为 HAL 发送头则返回 true。
     */
    bool is_valid_frame(const CanFrame& frame);

    NativeHandle* handle_;
    Config config_;
    std::uint32_t last_mailbox_;
    Error last_error_;
    DebugData debug_;

    static CanBus* instances_[kMaxInstances];
};

}  // namespace bsp::stm32

namespace bsp {
using CanBus = stm32::CanBus;
}

#else
#define BSP_HAS_CAN 0
#endif

#endif  // BSP_CAN_HPP_
