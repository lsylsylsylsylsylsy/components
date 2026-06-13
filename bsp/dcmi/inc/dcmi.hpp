#ifndef BSP_DCMI_HPP_
#define BSP_DCMI_HPP_

#include "bsp_status.hpp"

#if __has_include("dcmi.h")
#define BSP_HAS_DCMI 1
#include "dcmi.h"

#include <cstddef>
#include <cstdint>

namespace bsp::stm32 {

/**
 * @brief DCMI 摄像头采集封装。
 */
class DcmiCamera {
public:
    using EventCallback = void (*)(DcmiCamera& camera, void* context);
    using ErrorCallback = void (*)(DcmiCamera& camera, const Error& error, void* context);

    struct Config {
        EventCallback frame_callback = nullptr; /**< 一帧采集完成回调。*/
        void* frame_context = nullptr;
        EventCallback line_callback = nullptr;  /**< 行事件回调。*/
        void* line_context = nullptr;
        EventCallback vsync_callback = nullptr; /**< VSync 事件回调。*/
        void* vsync_context = nullptr;
        ErrorCallback error_callback = nullptr; /**< 错误回调。*/
        void* error_context = nullptr;
    };

    explicit DcmiCamera(DCMI_HandleTypeDef& handle);

    Status init(const Config& config);
    Status start_dma(std::uint32_t* buffer, std::size_t word_length, bool continuous = false);
    Status stop();
    Status suspend();
    Status resume();
    Error last_error() const;
    DCMI_HandleTypeDef* native_handle() const;

    static DcmiCamera* from_handle(DCMI_HandleTypeDef* handle);
    void handle_frame();
    void handle_line();
    void handle_vsync();
    void handle_error();

private:
    static constexpr std::size_t kMaxInstances = 4U;

    Status register_instance();
    Status set_error(Status status, const char* message, std::uint32_t hal_error = 0U);
    Status map_hal_status(HAL_StatusTypeDef status, const char* message);

    DCMI_HandleTypeDef* handle_;
    Config config_;
    Error last_error_;
    bool initialized_;

    static DcmiCamera* instances_[kMaxInstances];
};

}  // namespace bsp::stm32

namespace bsp {
using DcmiCamera = stm32::DcmiCamera;
}

#else
#define BSP_HAS_DCMI 0
#endif

#endif  // BSP_DCMI_HPP_
