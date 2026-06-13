#ifndef ALGORITHM_GRAPHICS_BASIC_RENDERER_HPP_
#define ALGORITHM_GRAPHICS_BASIC_RENDERER_HPP_

#include "graphics_renderer.hpp"

#include <cstddef>
#include <cstdint>

namespace algorithm::graphics {

struct FrameBufferConfig {
    void* buffer = nullptr;
    std::uint16_t width = 0U;
    std::uint16_t height = 0U;
    PixelFormat pixel_format = PixelFormat::rgb565;
    std::size_t stride_bytes = 0U;
};

/**
 * @brief 简单帧缓冲渲染目标。
 *
 * 适合 SPI OLED/TFT、FSMC TFT 或离屏缓冲。外部负责把缓冲区 flush 到真实屏幕。
 */
class FrameBufferTarget : public RenderTarget {
public:
    explicit FrameBufferTarget(const FrameBufferConfig& config);

    std::uint16_t width() const override;
    std::uint16_t height() const override;
    PixelFormat pixel_format() const override;
    RenderCaps caps() const override;
    TargetKind kind() const override;
    Status set_pixel(std::uint16_t x, std::uint16_t y, Color color) override;

    void* buffer() const;
    std::size_t stride_bytes() const;
    bool valid() const;

private:
    std::size_t bytes_per_pixel() const;

    FrameBufferConfig config_;
};

struct BasicRendererConfig {
    RenderCaps caps{
        .level = RenderLevel::color_basic,
        .preferred_pixel_format = PixelFormat::rgb565,
        .color = true,
        .alpha = false,
        .transform = false,
        .clip = true,
        .bitmap = true,
        .path = false,
        .gradient = false,
        .rich_text = false,
        .svg = false,
        .lottie = false,
    };
    bool use_builtin_ascii_font = true;
    std::uint8_t font_scale = 1U;
};

/**
 * @brief 低性能基础渲染器。
 *
 * 支持文字、线、矩形、圆和原始 bitmap。默认内置一个很小的 ASCII 数字/字母字体；
 * 复杂字体建议由目标屏幕或 U8g2/LVGL 后端处理。
 */
class BasicRenderer : public Renderer {
public:
    using Renderer::render;

    BasicRenderer();
    explicit BasicRenderer(const BasicRendererConfig& config);

    RenderCaps caps() const override;
    Status render(const DrawListView& list, RenderTarget& target) override;
    Status render(const LayerStackView& stack, RenderTarget& target) override;

private:
    static constexpr std::size_t kMaxClipDepth = 8U;

    struct State {
        Rect clips[kMaxClipDepth]{};
        std::size_t clip_depth = 0U;
        float opacity = 1.0F;
    };

    Status execute(const Command& command, RenderTarget& target, State& state);
    Status put_pixel(RenderTarget& target, State& state, int x, int y, Color color) const;
    Status fill_rect(RenderTarget& target, State& state, const Rect& rect, Color color) const;
    Status stroke_rect(RenderTarget& target, State& state, const Rect& rect, Color color, float width) const;
    Status draw_line(RenderTarget& target, State& state, Point start, Point end, Color color) const;
    Status draw_polyline(RenderTarget& target, State& state, const PolylineCommand& command) const;
    Status draw_cubic_bezier(RenderTarget& target, State& state, const CubicBezierCommand& command) const;
    Status draw_circle(RenderTarget& target, State& state, Point center, float radius, Color color, bool fill) const;
    Status draw_ellipse(RenderTarget& target, State& state, const EllipseCommand& command) const;
    Status draw_arc(RenderTarget& target, State& state, const ArcCommand& command) const;
    Status draw_triangle(RenderTarget& target, State& state, const TriangleCommand& command) const;
    Status draw_polygon(RenderTarget& target, State& state, const PolygonCommand& command) const;
    Status draw_progress_bar(RenderTarget& target, State& state, const ProgressBarCommand& command) const;
    Status draw_text(RenderTarget& target, State& state, const TextCommand& command) const;
    Status draw_builtin_ascii(RenderTarget& target, State& state, const TextCommand& command) const;
    Status draw_bitmap(RenderTarget& target, State& state, const BitmapCommand& command) const;
    Color read_bitmap_pixel(const BitmapCommand& command, std::uint16_t x, std::uint16_t y) const;
    bool in_clip(const State& state, int x, int y) const;
    static Point cubic_point(const CubicBezierCommand& command, float t);

    BasicRendererConfig config_;
};

}  // namespace algorithm::graphics

#endif  // ALGORITHM_GRAPHICS_BASIC_RENDERER_HPP_
