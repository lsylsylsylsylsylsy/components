#ifndef ALGORITHM_GRAPHICS_THORVG_RENDERER_HPP_
#define ALGORITHM_GRAPHICS_THORVG_RENDERER_HPP_

#include "graphics_renderer.hpp"

#if defined(ALGORITHM_GRAPHICS_ENABLE_THORVG)
#include "thorvg.h"

namespace algorithm::graphics {

struct ThorvgTargetConfig {
    tvg::Canvas* canvas = nullptr;
    std::uint16_t width = 0U;
    std::uint16_t height = 0U;
    bool clear_before_render = true;
};

class ThorvgRenderTarget : public RenderTarget {
public:
    explicit ThorvgRenderTarget(const ThorvgTargetConfig& config);

    std::uint16_t width() const override;
    std::uint16_t height() const override;
    PixelFormat pixel_format() const override;
    RenderCaps caps() const override;
    TargetKind kind() const override;

    tvg::Canvas* canvas() const;
    bool clear_before_render() const;

private:
    ThorvgTargetConfig config_;
};

class ThorvgRenderer : public Renderer {
public:
    using Renderer::render;

    RenderCaps caps() const override;
    Status render(const DrawListView& list, RenderTarget& target) override;

private:
    Status execute(const Command& command, ThorvgRenderTarget& target);
    Status draw_rect(const RectCommand& command, ThorvgRenderTarget& target);
    Status draw_circle(const CircleCommand& command, ThorvgRenderTarget& target);
    Status draw_line(const LineCommand& command, ThorvgRenderTarget& target);
    Status draw_bitmap(const BitmapCommand& command, ThorvgRenderTarget& target);
    Status draw_path(const PathCommand& command, ThorvgRenderTarget& target);
    Status draw_gradient(const GradientCommand& command, ThorvgRenderTarget& target);
    Status draw_vector_asset(const VectorAssetCommand& command, ThorvgRenderTarget& target, const char* mime_type);
};

}  // namespace algorithm::graphics
#endif  // ALGORITHM_GRAPHICS_ENABLE_THORVG

#endif  // ALGORITHM_GRAPHICS_THORVG_RENDERER_HPP_
