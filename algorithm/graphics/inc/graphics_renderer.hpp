#ifndef ALGORITHM_GRAPHICS_RENDERER_HPP_
#define ALGORITHM_GRAPHICS_RENDERER_HPP_

#include "graphics_layer.hpp"

#include <cstddef>
#include <cstdint>

namespace algorithm::graphics {

/**
 * @brief 渲染目标抽象。
 *
 * 具体屏幕、帧缓冲、LVGL 对象或 ROS 后端都可以实现该接口。
 * 基础像素钩子提供默认空实现，只有 BasicRenderer 等需要像素访问的后端才必须重写。
 */
class RenderTarget {
public:
    virtual ~RenderTarget() = default;

    virtual std::uint16_t width() const = 0;
    virtual std::uint16_t height() const = 0;
    virtual PixelFormat pixel_format() const = 0;
    virtual RenderCaps caps() const = 0;
    virtual TargetKind kind() const;

    virtual Status set_pixel(std::uint16_t x, std::uint16_t y, Color color);
    virtual Status draw_text(const TextCommand& command);
    virtual Status draw_bitmap(const BitmapCommand& command);
    virtual Status present();
};

/**
 * @brief 渲染器抽象，把统一 DrawList 或 LayerStack 翻译到某个后端。
 */
class Renderer {
public:
    virtual ~Renderer() = default;

    virtual RenderCaps caps() const = 0;
    virtual Status render(const DrawListView& list, RenderTarget& target) = 0;
    virtual Status render(const LayerStackView& stack, RenderTarget& target);

    bool can_render(const Command& command) const
    {
        return supports(caps(), required_caps(command));
    }
};

}  // namespace algorithm::graphics

#endif  // ALGORITHM_GRAPHICS_RENDERER_HPP_
