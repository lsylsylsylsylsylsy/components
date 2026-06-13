#include "can.hpp"

#if BSP_HAS_CAN

namespace bsp::stm32 {

CanBus* CanBus::instances_[CanBus::kMaxInstances] = {nullptr};

#if defined(BSP_STM32_USE_FDCAN)
namespace {

std::uint32_t dlc_to_fdcan(std::uint8_t dlc)
{
    switch (dlc) {
    case 0U: return FDCAN_DLC_BYTES_0;
    case 1U: return FDCAN_DLC_BYTES_1;
    case 2U: return FDCAN_DLC_BYTES_2;
    case 3U: return FDCAN_DLC_BYTES_3;
    case 4U: return FDCAN_DLC_BYTES_4;
    case 5U: return FDCAN_DLC_BYTES_5;
    case 6U: return FDCAN_DLC_BYTES_6;
    case 7U: return FDCAN_DLC_BYTES_7;
    case 8U:
    default: return FDCAN_DLC_BYTES_8;
    }
}

std::uint8_t fdcan_to_dlc(std::uint32_t data_length)
{
    switch (data_length) {
    case FDCAN_DLC_BYTES_0: return 0U;
    case FDCAN_DLC_BYTES_1: return 1U;
    case FDCAN_DLC_BYTES_2: return 2U;
    case FDCAN_DLC_BYTES_3: return 3U;
    case FDCAN_DLC_BYTES_4: return 4U;
    case FDCAN_DLC_BYTES_5: return 5U;
    case FDCAN_DLC_BYTES_6: return 6U;
    case FDCAN_DLC_BYTES_7: return 7U;
    case FDCAN_DLC_BYTES_8:
    default: return 8U;
    }
}

}  // namespace
#endif

/**
 * @brief 构造 CAN 封装对象，并注册到 HAL 回调分发表。
 */
CanBus::CanBus(NativeHandle& handle)
    : handle_(&handle),
      config_{},
      last_mailbox_(0U),
      last_error_{Status::ok, 0U, "ok"},
      debug_{}
{
    register_instance();
}

/**
 * @brief 初始化 CAN 对象内部保存的默认帧、过滤器、收发方式和回调。
 */
Status CanBus::init(const Config& config)
{
    config_ = config;
    debug_ = DebugData{};

    if (config_.tx_mode == TransferMode::dma || config_.rx_mode == TransferMode::dma) {
        return set_error(Status::unsupported, "CAN DMA mode is not supported");
    }
    if (!is_valid_frame(config_.tx_frame)) {
        return last_error_.status;
    }

    Status status = Status::ok;
#if defined(BSP_STM32_USE_CLASSIC_CAN)
    if (config_.custom_filter != nullptr) {
        status = configure_filter(*config_.custom_filter);
    } else if (config_.configure_accept_all_filter) {
        status = configure_accept_all();
    }
#else
    (void)config_.configure_accept_all_filter;
#endif
    if (status != Status::ok) {
        return status;
    }

    if (config_.auto_start) {
        status = start();
        if (status != Status::ok) {
            return status;
        }
    }

    return enable_notifications();
}

/**
 * @brief 使用对象内部保存的发送帧进行 CAN 发送。
 */
Status CanBus::transmit()
{
    if (handle_ == nullptr) {
        return set_error(Status::invalid_argument, "CAN handle is null");
    }
    if (!is_valid_frame(config_.tx_frame)) {
        return last_error_.status;
    }
    if (config_.tx_mode == TransferMode::dma) {
        return set_error(Status::unsupported, "CAN DMA mode is not supported");
    }
    debug_.tx_request_count = debug_.tx_request_count + 1U;
    debug_.last_tx_id = config_.tx_frame.id;
#if defined(BSP_STM32_USE_FDCAN)
    FDCAN_TxHeaderTypeDef header = {};
    header.Identifier = config_.tx_frame.id;
    header.IdType = config_.tx_frame.extended ? FDCAN_EXTENDED_ID : FDCAN_STANDARD_ID;
    header.TxFrameType = config_.tx_frame.remote ? FDCAN_REMOTE_FRAME : FDCAN_DATA_FRAME;
    header.DataLength = dlc_to_fdcan(config_.tx_frame.dlc);
    header.ErrorStateIndicator = FDCAN_ESI_ACTIVE;
    header.BitRateSwitch = FDCAN_BRS_OFF;
    header.FDFormat = FDCAN_CLASSIC_CAN;
    header.TxEventFifoControl = FDCAN_NO_TX_EVENTS;
    header.MessageMarker = 0U;

    const HAL_StatusTypeDef status = HAL_FDCAN_AddMessageToTxFifoQ(
        handle_,
        &header,
        config_.tx_frame.data);
    if (status != HAL_OK) {
        debug_.tx_error_count = debug_.tx_error_count + 1U;
        return map_hal_status(status, "HAL_FDCAN_AddMessageToTxFifoQ failed");
    }
    debug_.tx_success_count = debug_.tx_success_count + 1U;
    return set_error(Status::ok, "ok");
#else
    if (HAL_CAN_GetTxMailboxesFreeLevel(handle_) == 0U) {
        debug_.tx_error_count = debug_.tx_error_count + 1U;
        return set_error(Status::busy, "CAN TX mailboxes are full", HAL_CAN_GetError(handle_));
    }

    CAN_TxHeaderTypeDef header = {};
    header.StdId = config_.tx_frame.extended ? 0U : config_.tx_frame.id;
    header.ExtId = config_.tx_frame.extended ? config_.tx_frame.id : 0U;
    header.IDE = config_.tx_frame.extended ? CAN_ID_EXT : CAN_ID_STD;
    header.RTR = config_.tx_frame.remote ? CAN_RTR_REMOTE : CAN_RTR_DATA;
    header.DLC = config_.tx_frame.dlc;
    header.TransmitGlobalTime = DISABLE;

    const HAL_StatusTypeDef status = HAL_CAN_AddTxMessage(
        handle_,
        &header,
        config_.tx_frame.data,
        &last_mailbox_);
    if (status != HAL_OK) {
        debug_.tx_error_count = debug_.tx_error_count + 1U;
        return map_hal_status(status, "HAL_CAN_AddTxMessage failed");
    }
    debug_.tx_success_count = debug_.tx_success_count + 1U;

    if (config_.tx_mode == TransferMode::interrupt) {
        return set_error(Status::ok, "ok");
    }

    const std::uint32_t started_at = HAL_GetTick();
    while (HAL_CAN_IsTxMessagePending(handle_, last_mailbox_) != 0U) {
        if ((HAL_GetTick() - started_at) >= config_.tx_timeout_ms) {
            return set_error(Status::timeout, "CAN transmit timed out", HAL_CAN_GetError(handle_));
        }
    }

    return set_error(Status::ok, "ok");
#endif
}

/**
 * @brief 从配置的 CAN FIFO 中读取一帧到对象内部接收帧。
 */
Status CanBus::receive()
{
    if (handle_ == nullptr) {
        return set_error(Status::invalid_argument, "CAN handle is null");
    }

    const std::uint32_t native_fifo = static_cast<std::uint32_t>(config_.rx_fifo);
#if defined(BSP_STM32_USE_FDCAN)
    if (HAL_FDCAN_GetRxFifoFillLevel(handle_, native_fifo) == 0U) {
        return set_error(Status::no_message, "FDCAN RX FIFO is empty", HAL_FDCAN_GetError(handle_));
    }

    FDCAN_RxHeaderTypeDef header = {};
    const HAL_StatusTypeDef status = HAL_FDCAN_GetRxMessage(
        handle_,
        native_fifo,
        &header,
        config_.rx_frame.data);
    if (status != HAL_OK) {
        return map_hal_status(status, "HAL_FDCAN_GetRxMessage failed");
    }

    config_.rx_frame.extended = (header.IdType == FDCAN_EXTENDED_ID);
    config_.rx_frame.remote = (header.RxFrameType == FDCAN_REMOTE_FRAME);
    config_.rx_frame.id = header.Identifier;
    config_.rx_frame.dlc = fdcan_to_dlc(header.DataLength);
#else
    if (HAL_CAN_GetRxFifoFillLevel(handle_, native_fifo) == 0U) {
        return set_error(Status::no_message, "CAN RX FIFO is empty", HAL_CAN_GetError(handle_));
    }

    CAN_RxHeaderTypeDef header = {};
    const HAL_StatusTypeDef status = HAL_CAN_GetRxMessage(
        handle_,
        native_fifo,
        &header,
        config_.rx_frame.data);
    if (status != HAL_OK) {
        return map_hal_status(status, "HAL_CAN_GetRxMessage failed");
    }

    config_.rx_frame.extended = (header.IDE == CAN_ID_EXT);
    config_.rx_frame.remote = (header.RTR == CAN_RTR_REMOTE);
    config_.rx_frame.id = config_.rx_frame.extended ? header.ExtId : header.StdId;
    config_.rx_frame.dlc = static_cast<std::uint8_t>(header.DLC);
#endif
    debug_.last_rx_id = config_.rx_frame.id;
    debug_.last_rx_dlc = config_.rx_frame.dlc;
    return set_error(Status::ok, "ok");
}

/**
 * @brief 通过 STM32 HAL 启动当前 CAN 外设。
 */
Status CanBus::start()
{
    if (handle_ == nullptr) {
        return set_error(Status::invalid_argument, "CAN handle is null");
    }
#if defined(BSP_STM32_USE_FDCAN)
    return map_hal_status(HAL_FDCAN_Start(handle_), "HAL_FDCAN_Start failed");
#else
    return map_hal_status(HAL_CAN_Start(handle_), "HAL_CAN_Start failed");
#endif
}

/**
 * @brief 通过 STM32 HAL 停止当前 CAN 外设。
 */
Status CanBus::stop()
{
    if (handle_ == nullptr) {
        return set_error(Status::invalid_argument, "CAN handle is null");
    }
#if defined(BSP_STM32_USE_FDCAN)
    return map_hal_status(HAL_FDCAN_Stop(handle_), "HAL_FDCAN_Stop failed");
#else
    return map_hal_status(HAL_CAN_Stop(handle_), "HAL_CAN_Stop failed");
#endif
}

/**
 * @brief 获取内部接收帧。
 */
CanFrame& CanBus::get_rx_data()
{
    return config_.rx_frame;
}

/**
 * @brief 获取内部接收帧只读引用。
 */
const CanFrame& CanBus::get_rx_data() const
{
    return config_.rx_frame;
}

/**
 * @brief 获取内部接收帧，兼容 getrxdata 命名。
 */
CanFrame& CanBus::getrxdata()
{
    return get_rx_data();
}

/**
 * @brief 获取内部接收帧只读引用，兼容 getrxdata 命名。
 */
const CanFrame& CanBus::getrxdata() const
{
    return get_rx_data();
}

/**
 * @brief 获取内部发送帧。
 */
CanFrame& CanBus::get_tx_data()
{
    return config_.tx_frame;
}

/**
 * @brief 获取内部发送帧只读引用。
 */
const CanFrame& CanBus::get_tx_data() const
{
    return config_.tx_frame;
}

/**
 * @brief 获取内部发送帧，兼容 gettxdata 命名。
 */
CanFrame& CanBus::gettxdata()
{
    return get_tx_data();
}

/**
 * @brief 获取内部发送帧只读引用，兼容 gettxdata 命名。
 */
const CanFrame& CanBus::gettxdata() const
{
    return get_tx_data();
}

/**
 * @brief 返回最近一次发送时 HAL 分配的邮箱标志。
 */
std::uint32_t CanBus::last_mailbox() const
{
    return last_mailbox_;
}

/**
 * @brief 返回当前 CAN 对象最近一次错误快照。
 */
Error CanBus::last_error() const
{
    return last_error_;
}

/**
 * @brief 返回 CAN 调试快照。
 */
const CanBus::DebugData& CanBus::debug_data() const
{
    return debug_;
}

/**
 * @brief 返回底层 HAL CAN 句柄。
 */
CanBus::NativeHandle* CanBus::native_handle() const
{
    return handle_;
}

/**
 * @brief 查找拥有指定 HAL CAN 句柄的 BSP CAN 对象。
 */
CanBus* CanBus::from_handle(NativeHandle* handle)
{
    if (handle == nullptr) {
        return nullptr;
    }
    for (CanBus* instance : instances_) {
        if ((instance != nullptr) && (instance->handle_ == handle)) {
            return instance;
        }
    }
    return nullptr;
}

/**
 * @brief 取出指定 FIFO 中的所有已接收报文，并分发给用户接收回调。
 */
void CanBus::handle_rx_pending(std::uint32_t fifo)
{
    if (config_.rx_callback == nullptr) {
        return;
    }

    debug_.rx_irq_count = debug_.rx_irq_count + 1U;
    debug_.last_rx_fifo = fifo;
    config_.rx_fifo = static_cast<Fifo>(fifo);
#if defined(BSP_STM32_USE_FDCAN)
    while (HAL_FDCAN_GetRxFifoFillLevel(handle_, fifo) > 0U) {
#else
    while (HAL_CAN_GetRxFifoFillLevel(handle_, fifo) > 0U) {
#endif
        const Status status = receive();
        if (status != Status::ok) {
            handle_error();
            return;
        }
        debug_.rx_frame_count = debug_.rx_frame_count + 1U;
        config_.rx_callback(*this, config_.rx_frame, config_.rx_context);
    }
}

/**
 * @brief 将 HAL CAN 邮箱完成事件分发给用户代码。
 */
void CanBus::handle_tx_mailbox_complete(std::uint32_t mailbox)
{
    last_mailbox_ = mailbox;
    debug_.tx_mailbox_complete_count = debug_.tx_mailbox_complete_count + 1U;
    set_error(Status::ok, "ok");
    if (config_.tx_mailbox_callback != nullptr) {
        config_.tx_mailbox_callback(*this, mailbox, config_.tx_mailbox_context);
    }
}

/**
 * @brief 捕获当前 CAN HAL 错误并通知用户代码。
 */
void CanBus::handle_error()
{
#if defined(BSP_STM32_USE_FDCAN)
    const std::uint32_t hal_error = HAL_FDCAN_GetError(handle_);
#else
    const std::uint32_t hal_error = HAL_CAN_GetError(handle_);
#endif
    debug_.error_count = debug_.error_count + 1U;
    debug_.last_hal_error = hal_error;
    set_error(Status::hal_error, "CAN HAL error", hal_error);
#if defined(BSP_STM32_USE_CLASSIC_CAN)
    if ((hal_error & HAL_CAN_ERROR_BOF) != 0U) {
        (void)recover_from_bus_off();
    }
#endif
    if (config_.error_callback != nullptr) {
        config_.error_callback(*this, last_error_, config_.error_context);
    }
}

/**
 * @brief 将当前对象注册到静态 HAL 句柄查找表。
 */
Status CanBus::register_instance()
{
    if (handle_ == nullptr) {
        return set_error(Status::invalid_argument, "CAN handle is null");
    }

    for (CanBus* instance : instances_) {
        if ((instance != nullptr) && (instance->handle_ == handle_)) {
            return set_error(Status::ok, "ok");
        }
    }

    for (CanBus*& instance : instances_) {
        if (instance == nullptr) {
            instance = this;
            return set_error(Status::ok, "ok");
        }
    }
    return set_error(Status::overflow, "CAN instance registry is full");
}

/**
 * @brief 配置接收所有报文的 CAN 过滤器。
 */
Status CanBus::configure_accept_all()
{
#if defined(BSP_STM32_USE_FDCAN)
    return set_error(Status::ok, "FDCAN filters should be configured by CubeMX or user code");
#else
    CAN_FilterTypeDef filter = {};
    filter.FilterBank = config_.filter_bank;
    filter.FilterMode = CAN_FILTERMODE_IDMASK;
    filter.FilterScale = CAN_FILTERSCALE_32BIT;
    filter.FilterIdHigh = 0U;
    filter.FilterIdLow = 0U;
    filter.FilterMaskIdHigh = 0U;
    filter.FilterMaskIdLow = 0U;
    filter.FilterFIFOAssignment = static_cast<std::uint32_t>(config_.rx_fifo);
    filter.FilterActivation = ENABLE;
    filter.SlaveStartFilterBank = config_.slave_start_filter_bank;
    return configure_filter(filter);
#endif
}

/**
 * @brief 应用调用者传入的 CAN 过滤器配置。
 */
#if defined(BSP_STM32_USE_CLASSIC_CAN)
Status CanBus::configure_filter(const CAN_FilterTypeDef& filter)
{
    if (handle_ == nullptr) {
        return set_error(Status::invalid_argument, "CAN handle is null");
    }
    return map_hal_status(HAL_CAN_ConfigFilter(handle_, const_cast<CAN_FilterTypeDef*>(&filter)),
                          "HAL_CAN_ConfigFilter failed");
}
#endif

/**
 * @brief 根据配置打开 RX 和 TX 邮箱通知。
 */
Status CanBus::enable_notifications()
{
    if (handle_ == nullptr) {
        return set_error(Status::invalid_argument, "CAN handle is null");
    }

    std::uint32_t notifications = 0U;
#if defined(BSP_STM32_USE_FDCAN)
    if (config_.rx_mode == TransferMode::interrupt) {
        notifications |= (config_.rx_fifo == Fifo::fifo0) ? FDCAN_IT_RX_FIFO0_NEW_MESSAGE
                                                          : FDCAN_IT_RX_FIFO1_NEW_MESSAGE;
    }
    if ((config_.tx_mode == TransferMode::interrupt) || (config_.tx_mailbox_callback != nullptr)) {
        notifications |= FDCAN_IT_TX_COMPLETE;
    }
    if ((config_.rx_mode == TransferMode::interrupt) ||
        (config_.tx_mode == TransferMode::interrupt) ||
        (config_.error_callback != nullptr)) {
        notifications |= FDCAN_IT_BUS_OFF | FDCAN_IT_ERROR_WARNING | FDCAN_IT_ERROR_PASSIVE;
    }

    if (notifications == 0U) {
        return set_error(Status::ok, "ok");
    }
    return map_hal_status(HAL_FDCAN_ActivateNotification(handle_, notifications, 0U),
                          "HAL_FDCAN_ActivateNotification failed");
#else
    if (config_.rx_mode == TransferMode::interrupt) {
        notifications |= (config_.rx_fifo == Fifo::fifo0) ? CAN_IT_RX_FIFO0_MSG_PENDING
                                                          : CAN_IT_RX_FIFO1_MSG_PENDING;
    }
    if ((config_.tx_mode == TransferMode::interrupt) || (config_.tx_mailbox_callback != nullptr)) {
        notifications |= CAN_IT_TX_MAILBOX_EMPTY;
    }
    if ((config_.rx_mode == TransferMode::interrupt) ||
        (config_.tx_mode == TransferMode::interrupt) ||
        (config_.error_callback != nullptr)) {
        notifications |= CAN_IT_ERROR | CAN_IT_BUSOFF;
    }

    if (notifications == 0U) {
        return set_error(Status::ok, "ok");
    }
    return map_hal_status(HAL_CAN_ActivateNotification(handle_, notifications),
                          "HAL_CAN_ActivateNotification failed");
#endif
}

/**
 * @brief 从 Bus-Off 状态恢复 CAN 外设。
 */
Status CanBus::recover_from_bus_off()
{
    if (handle_ == nullptr) {
        return set_error(Status::invalid_argument, "CAN handle is null");
    }

#if defined(BSP_STM32_USE_FDCAN)
    (void)HAL_FDCAN_Stop(handle_);
    HAL_StatusTypeDef hal_status = HAL_FDCAN_Init(handle_);
    if (hal_status != HAL_OK) {
        return map_hal_status(hal_status, "HAL_FDCAN_Init failed during bus-off recovery");
    }

    hal_status = HAL_FDCAN_Start(handle_);
    if (hal_status != HAL_OK) {
        return map_hal_status(hal_status, "HAL_FDCAN_Start failed during bus-off recovery");
    }

    const Status status = enable_notifications();
    if (status != Status::ok) {
        return status;
    }

    debug_.bus_off_recover_count = debug_.bus_off_recover_count + 1U;
    return set_error(Status::ok, "ok");
#else
    (void)HAL_CAN_AbortTxRequest(handle_, CAN_TX_MAILBOX0 | CAN_TX_MAILBOX1 | CAN_TX_MAILBOX2);
    (void)HAL_CAN_Stop(handle_);

    HAL_StatusTypeDef hal_status = HAL_CAN_Init(handle_);
    if (hal_status != HAL_OK) {
        return map_hal_status(hal_status, "HAL_CAN_Init failed during bus-off recovery");
    }

    Status status = Status::ok;
    if (config_.custom_filter != nullptr) {
        status = configure_filter(*config_.custom_filter);
    } else if (config_.configure_accept_all_filter) {
        status = configure_accept_all();
    }
    if (status != Status::ok) {
        return status;
    }

    hal_status = HAL_CAN_Start(handle_);
    if (hal_status != HAL_OK) {
        return map_hal_status(hal_status, "HAL_CAN_Start failed during bus-off recovery");
    }

    status = enable_notifications();
    if (status != Status::ok) {
        return status;
    }

    debug_.bus_off_recover_count = debug_.bus_off_recover_count + 1U;
    return set_error(Status::ok, "ok");
#endif
}

/**
 * @brief 保存对象最近一次错误信息，并返回相同状态码。
 */
Status CanBus::set_error(Status status, const char* message, std::uint32_t hal_error)
{
    last_error_ = Error{status, hal_error, message};
    return status;
}

/**
 * @brief 将 HAL 状态码转换为 BSP 状态码。
 */
Status CanBus::map_hal_status(HAL_StatusTypeDef status, const char* message)
{
#if defined(BSP_STM32_USE_FDCAN)
    const std::uint32_t hal_error = (handle_ == nullptr) ? 0U : HAL_FDCAN_GetError(handle_);
#else
    const std::uint32_t hal_error = (handle_ == nullptr) ? 0U : HAL_CAN_GetError(handle_);
#endif
    switch (status) {
    case HAL_OK:
        return set_error(Status::ok, "ok");
    case HAL_BUSY:
        return set_error(Status::busy, message, hal_error);
    case HAL_TIMEOUT:
        return set_error(Status::timeout, message, hal_error);
    case HAL_ERROR:
    default:
        return set_error(Status::hal_error, message, hal_error);
    }
}

/**
 * @brief 检查 CAN 报文 DLC 和 ID 范围是否合法。
 */
bool CanBus::is_valid_frame(const CanFrame& frame)
{
    if (frame.dlc > 8U) {
        set_error(Status::invalid_argument, "CAN DLC must be <= 8");
        return false;
    }
    if ((!frame.extended) && (frame.id > 0x7FFU)) {
        set_error(Status::invalid_argument, "standard CAN id must be <= 0x7FF");
        return false;
    }
    if (frame.extended && (frame.id > 0x1FFFFFFFU)) {
        set_error(Status::invalid_argument, "extended CAN id must be <= 0x1FFFFFFF");
        return false;
    }
    return true;
}

}  // namespace bsp::stm32

#if defined(BSP_STM32_USE_FDCAN)

extern "C" void HAL_FDCAN_RxFifo0Callback(FDCAN_HandleTypeDef* hfdcan, std::uint32_t rx_fifo0_its)
{
    if ((rx_fifo0_its & FDCAN_IT_RX_FIFO0_NEW_MESSAGE) == 0U) {
        return;
    }
    if (bsp::CanBus* bus = bsp::CanBus::from_handle(hfdcan)) {
        bus->handle_rx_pending(FDCAN_RX_FIFO0);
    }
}

extern "C" void HAL_FDCAN_RxFifo1Callback(FDCAN_HandleTypeDef* hfdcan, std::uint32_t rx_fifo1_its)
{
    if ((rx_fifo1_its & FDCAN_IT_RX_FIFO1_NEW_MESSAGE) == 0U) {
        return;
    }
    if (bsp::CanBus* bus = bsp::CanBus::from_handle(hfdcan)) {
        bus->handle_rx_pending(FDCAN_RX_FIFO1);
    }
}

extern "C" void HAL_FDCAN_TxBufferCompleteCallback(FDCAN_HandleTypeDef* hfdcan, std::uint32_t buffer_indexes)
{
    if (bsp::CanBus* bus = bsp::CanBus::from_handle(hfdcan)) {
        bus->handle_tx_mailbox_complete(buffer_indexes);
    }
}

extern "C" void HAL_FDCAN_ErrorCallback(FDCAN_HandleTypeDef* hfdcan)
{
    if (bsp::CanBus* bus = bsp::CanBus::from_handle(hfdcan)) {
        bus->handle_error();
    }
}

#else

/**
 * @brief CAN FIFO0 接收挂起事件的 HAL 回调桥接函数。
 */
extern "C" void HAL_CAN_RxFifo0MsgPendingCallback(CAN_HandleTypeDef* hcan)
{
    if (bsp::CanBus* bus = bsp::CanBus::from_handle(hcan)) {
        bus->handle_rx_pending(CAN_RX_FIFO0);
    }
}

/**
 * @brief CAN FIFO1 接收挂起事件的 HAL 回调桥接函数。
 */
extern "C" void HAL_CAN_RxFifo1MsgPendingCallback(CAN_HandleTypeDef* hcan)
{
    if (bsp::CanBus* bus = bsp::CanBus::from_handle(hcan)) {
        bus->handle_rx_pending(CAN_RX_FIFO1);
    }
}

/**
 * @brief CAN 邮箱 0 发送完成事件的 HAL 回调桥接函数。
 */
extern "C" void HAL_CAN_TxMailbox0CompleteCallback(CAN_HandleTypeDef* hcan)
{
    if (bsp::CanBus* bus = bsp::CanBus::from_handle(hcan)) {
        bus->handle_tx_mailbox_complete(CAN_TX_MAILBOX0);
    }
}

/**
 * @brief CAN 邮箱 1 发送完成事件的 HAL 回调桥接函数。
 */
extern "C" void HAL_CAN_TxMailbox1CompleteCallback(CAN_HandleTypeDef* hcan)
{
    if (bsp::CanBus* bus = bsp::CanBus::from_handle(hcan)) {
        bus->handle_tx_mailbox_complete(CAN_TX_MAILBOX1);
    }
}

/**
 * @brief CAN 邮箱 2 发送完成事件的 HAL 回调桥接函数。
 */
extern "C" void HAL_CAN_TxMailbox2CompleteCallback(CAN_HandleTypeDef* hcan)
{
    if (bsp::CanBus* bus = bsp::CanBus::from_handle(hcan)) {
        bus->handle_tx_mailbox_complete(CAN_TX_MAILBOX2);
    }
}

/**
 * @brief CAN 错误事件的 HAL 回调桥接函数。
 */
extern "C" void HAL_CAN_ErrorCallback(CAN_HandleTypeDef* hcan)
{
    if (bsp::CanBus* bus = bsp::CanBus::from_handle(hcan)) {
        bus->handle_error();
    }
}

#endif

#endif  // BSP_HAS_CAN
