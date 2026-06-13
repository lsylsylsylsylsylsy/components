#include "dcmi.hpp"

#if BSP_HAS_DCMI

#include <limits>

namespace bsp::stm32 {

DcmiCamera* DcmiCamera::instances_[DcmiCamera::kMaxInstances] = {nullptr};

DcmiCamera::DcmiCamera(DCMI_HandleTypeDef& handle)
    : handle_(&handle),
      config_{},
      last_error_{Status::not_ready, 0U, "DCMI camera is not initialized"},
      initialized_(false)
{
    (void)register_instance();
}

Status DcmiCamera::init(const Config& config)
{
    if (handle_ == nullptr) {
        initialized_ = false;
        return set_error(Status::invalid_argument, "DCMI handle is null");
    }
    config_ = config;
    initialized_ = true;
    return set_error(Status::ok, "ok");
}

Status DcmiCamera::start_dma(std::uint32_t* buffer, std::size_t word_length, bool continuous)
{
    if (!initialized_) {
        return set_error(Status::not_ready, "DCMI camera is not initialized");
    }
    if ((buffer == nullptr) || (word_length == 0U) ||
        (word_length > static_cast<std::size_t>(std::numeric_limits<std::uint32_t>::max()))) {
        return set_error(Status::invalid_argument, "DCMI DMA buffer is invalid");
    }
    const std::uint32_t mode = continuous ? DCMI_MODE_CONTINUOUS : DCMI_MODE_SNAPSHOT;
    return map_hal_status(HAL_DCMI_Start_DMA(handle_,
                                             mode,
                                             reinterpret_cast<std::uint32_t>(buffer),
                                             static_cast<std::uint32_t>(word_length)),
                          "HAL_DCMI_Start_DMA failed");
}

Status DcmiCamera::stop()
{
    if (!initialized_) {
        return set_error(Status::not_ready, "DCMI camera is not initialized");
    }
    return map_hal_status(HAL_DCMI_Stop(handle_), "HAL_DCMI_Stop failed");
}

Status DcmiCamera::suspend()
{
    if (!initialized_) {
        return set_error(Status::not_ready, "DCMI camera is not initialized");
    }
    return map_hal_status(HAL_DCMI_Suspend(handle_), "HAL_DCMI_Suspend failed");
}

Status DcmiCamera::resume()
{
    if (!initialized_) {
        return set_error(Status::not_ready, "DCMI camera is not initialized");
    }
    return map_hal_status(HAL_DCMI_Resume(handle_), "HAL_DCMI_Resume failed");
}

Error DcmiCamera::last_error() const
{
    return last_error_;
}

DCMI_HandleTypeDef* DcmiCamera::native_handle() const
{
    return handle_;
}

DcmiCamera* DcmiCamera::from_handle(DCMI_HandleTypeDef* handle)
{
    if (handle == nullptr) {
        return nullptr;
    }
    for (DcmiCamera* instance : instances_) {
        if ((instance != nullptr) && (instance->handle_ == handle)) {
            return instance;
        }
    }
    return nullptr;
}

void DcmiCamera::handle_frame()
{
    set_error(Status::ok, "ok");
    if (config_.frame_callback != nullptr) {
        config_.frame_callback(*this, config_.frame_context);
    }
}

void DcmiCamera::handle_line()
{
    if (config_.line_callback != nullptr) {
        config_.line_callback(*this, config_.line_context);
    }
}

void DcmiCamera::handle_vsync()
{
    if (config_.vsync_callback != nullptr) {
        config_.vsync_callback(*this, config_.vsync_context);
    }
}

void DcmiCamera::handle_error()
{
    set_error(Status::hal_error, "DCMI HAL error", handle_ == nullptr ? 0U : HAL_DCMI_GetError(handle_));
    if (config_.error_callback != nullptr) {
        config_.error_callback(*this, last_error_, config_.error_context);
    }
}

Status DcmiCamera::register_instance()
{
    if (handle_ == nullptr) {
        return set_error(Status::invalid_argument, "DCMI handle is null");
    }
    for (DcmiCamera*& instance : instances_) {
        if ((instance != nullptr) && ((instance == this) || (instance->handle_ == handle_))) {
            instance = this;
            return set_error(Status::ok, "ok");
        }
    }
    for (DcmiCamera*& instance : instances_) {
        if (instance == nullptr) {
            instance = this;
            return set_error(Status::ok, "ok");
        }
    }
    return set_error(Status::overflow, "DCMI instance registry is full");
}

Status DcmiCamera::set_error(Status status, const char* message, std::uint32_t hal_error)
{
    last_error_ = Error{status, hal_error, message};
    return status;
}

Status DcmiCamera::map_hal_status(HAL_StatusTypeDef status, const char* message)
{
    const std::uint32_t hal_error = (handle_ == nullptr) ? 0U : HAL_DCMI_GetError(handle_);
    switch (status) {
    case HAL_OK: return set_error(Status::ok, "ok");
    case HAL_BUSY: return set_error(Status::busy, message, hal_error);
    case HAL_TIMEOUT: return set_error(Status::timeout, message, hal_error);
    case HAL_ERROR:
    default: return set_error(Status::hal_error, message, hal_error);
    }
}

}  // namespace bsp::stm32

extern "C" void HAL_DCMI_FrameEventCallback(DCMI_HandleTypeDef* hdcmi)
{
    if (bsp::DcmiCamera* camera = bsp::DcmiCamera::from_handle(hdcmi)) {
        camera->handle_frame();
    }
}

extern "C" void HAL_DCMI_LineEventCallback(DCMI_HandleTypeDef* hdcmi)
{
    if (bsp::DcmiCamera* camera = bsp::DcmiCamera::from_handle(hdcmi)) {
        camera->handle_line();
    }
}

extern "C" void HAL_DCMI_VsyncEventCallback(DCMI_HandleTypeDef* hdcmi)
{
    if (bsp::DcmiCamera* camera = bsp::DcmiCamera::from_handle(hdcmi)) {
        camera->handle_vsync();
    }
}

extern "C" void HAL_DCMI_ErrorCallback(DCMI_HandleTypeDef* hdcmi)
{
    if (bsp::DcmiCamera* camera = bsp::DcmiCamera::from_handle(hdcmi)) {
        camera->handle_error();
    }
}

#endif  // BSP_HAS_DCMI
