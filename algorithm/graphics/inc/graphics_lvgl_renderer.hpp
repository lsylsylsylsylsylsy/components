#ifndef ALGORITHM_GRAPHICS_LVGL_RENDERER_HPP_
#define ALGORITHM_GRAPHICS_LVGL_RENDERER_HPP_

#include "graphics_renderer.hpp"

#if defined(ALGORITHM_GRAPHICS_ENABLE_LVGL)
#include "lvgl.h"

namespace algorithm::graphics {

struct LvglTargetConfig {
    lv_obj_t* parent = nullptr;
    std::uint16_t width = 0U;
    std::uint16_t height = 0U;
    bool clean_before_render = true;
};

class LvglRenderTarget : public RenderTarget {
public:
    static constexpr std::size_t kMaxLineObjects = 16U;

    explicit LvglRenderTarget(const LvglTargetConfig& config);

    std::uint16_t width() const override;
    std::uint16_t height() const override;
    PixelFormat pixel_format() const override;
    RenderCaps caps() const override;
    TargetKind kind() const override;

    lv_obj_t* parent() const;
    lv_point_precise_t* allocate_line_points();
    void reset_line_pool();
    bool clean_before_render() const;

private:
    LvglTargetConfig config_;
    lv_point_precise_t line_points_[kMaxLineObjects][2]{};
    std::size_t line_point_count_ = 0U;
};

class LvglRenderer : public Renderer {
public:
    using Renderer::render;

    RenderCaps caps() const override;
    Status render(const DrawListView& list, RenderTarget& target) override;

private:
    Status execute(const Command& command, LvglRenderTarget& target);
    Status draw_text(const TextCommand& command, LvglRenderTarget& target);
    Status draw_line(const LineCommand& command, LvglRenderTarget& target);
    Status draw_rect(const RectCommand& command, LvglRenderTarget& target);
    Status draw_circle(const CircleCommand& command, LvglRenderTarget& target);
    Status draw_bitmap(const BitmapCommand& command, LvglRenderTarget& target);
};

}  // namespace algorithm::graphics
#endif  // ALGORITHM_GRAPHICS_ENABLE_LVGL

#endif  // ALGORITHM_GRAPHICS_LVGL_RENDERER_HPP_
