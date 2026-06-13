#ifndef ALGORITHM_GRAPHICS_COMMAND_HPP_
#define ALGORITHM_GRAPHICS_COMMAND_HPP_

#include "graphics_types.hpp"

#include <cstddef>
#include <cstdint>

namespace algorithm::graphics {

enum class CommandType : std::uint8_t {
    nop = 0,
    begin_frame,
    end_frame,
    push_clip,
    pop_clip,
    set_transform,
    set_opacity,
    clear,
    draw_point,
    draw_line,
    draw_polyline,
    draw_cubic_bezier,
    draw_rect,
    draw_circle,
    draw_ellipse,
    draw_arc,
    draw_triangle,
    draw_polygon,
    draw_progress_bar,
    draw_text,
    draw_bitmap,
    draw_path,
    draw_gradient,
    draw_svg,
    draw_lottie,
};

enum class RectMode : std::uint8_t {
    stroke = 0,
    fill,
    fill_stroke,
};

enum class PathVerb : std::uint8_t {
    move_to = 0,
    line_to,
    cubic_to,
    close,
};

struct StrokeStyle {
    Color color = Color::white();
    float width = 1.0F;
    LineCap cap = LineCap::butt;
    LineJoin join = LineJoin::miter;
};

struct FillStyle {
    Color color = Color::white();
};

struct TextStyle {
    std::uint16_t font_id = 0U;
    std::uint16_t size_px = 16U;
    Color color = Color::white();
    Align horizontal_align = Align::start;
    Align vertical_align = Align::start;
    bool wrap = false;
    bool rich_text = false;
};

struct AssetRef {
    const void* data = nullptr;
    std::size_t size = 0U;
    AssetFormat format = AssetFormat::raw;
    std::uint32_t id = 0U;
};

struct PathElement {
    PathVerb verb = PathVerb::move_to;
    Point p0{};
    Point p1{};
    Point p2{};
};

struct PathRef {
    const PathElement* commands = nullptr;
    std::size_t count = 0U;
    std::uint32_t id = 0U;
};

struct BeginFrameCommand {
    std::uint16_t width = 0U;
    std::uint16_t height = 0U;
    Color background = Color::black();
};

struct ClipCommand {
    Rect rect{};
};

struct TransformCommand {
    Transform transform{};
};

struct OpacityCommand {
    float opacity = 1.0F;
};

struct ClearCommand {
    Color color = Color::black();
};

struct LineCommand {
    Point start{};
    Point end{};
    StrokeStyle stroke{};
};

struct PointCommand {
    Point point{};
    Color color = Color::white();
};

struct PolylineCommand {
    const Point* points = nullptr;
    std::size_t count = 0U;
    StrokeStyle stroke{};
    bool closed = false;
};

struct CubicBezierCommand {
    Point p0{};
    Point p1{};
    Point p2{};
    Point p3{};
    StrokeStyle stroke{};
    std::uint8_t segments = 24U;
};

struct PolygonCommand {
    const Point* points = nullptr;
    std::size_t count = 0U;
    RectMode mode = RectMode::stroke;
    FillStyle fill{};
    StrokeStyle stroke{};
};

struct RectCommand {
    Rect rect{};
    RectMode mode = RectMode::stroke;
    FillStyle fill{};
    StrokeStyle stroke{};
    float radius = 0.0F;
};

struct CircleCommand {
    Point center{};
    float radius = 0.0F;
    RectMode mode = RectMode::stroke;
    FillStyle fill{};
    StrokeStyle stroke{};
};

struct EllipseCommand {
    Rect bounds{};
    RectMode mode = RectMode::stroke;
    FillStyle fill{};
    StrokeStyle stroke{};
};

struct ArcCommand {
    Point center{};
    float radius = 0.0F;
    float start_deg = 0.0F;
    float sweep_deg = 0.0F;
    StrokeStyle stroke{};
};

struct TriangleCommand {
    Point p0{};
    Point p1{};
    Point p2{};
    RectMode mode = RectMode::stroke;
    FillStyle fill{};
    StrokeStyle stroke{};
};

struct ProgressBarCommand {
    Rect area{};
    float value = 0.0F;
    float min = 0.0F;
    float max = 1.0F;
    Color background = Color::black();
    Color foreground = Color::white();
    Color border = Color::white();
    float border_width = 1.0F;
    float radius = 0.0F;
};

struct TextCommand {
    Rect area{};
    const char* text = nullptr;
    std::size_t length = 0U;
    TextStyle style{};
};

struct BitmapCommand {
    Rect area{};
    AssetRef bitmap{};
    PixelFormat pixel_format = PixelFormat::unknown;
    std::uint16_t source_width = 0U;
    std::uint16_t source_height = 0U;
};

struct PathCommand {
    PathRef path{};
    Rect bounds{};
    RectMode mode = RectMode::stroke;
    FillStyle fill{};
    StrokeStyle stroke{};
};

struct GradientCommand {
    Rect area{};
    Point start{};
    Point end{};
    const GradientStop* stops = nullptr;
    std::size_t stop_count = 0U;
};

struct VectorAssetCommand {
    Rect area{};
    AssetRef asset{};
};

struct Command {
    CommandType type = CommandType::nop;
    BlendMode blend = BlendMode::src_over;

    union Payload {
        BeginFrameCommand begin_frame;
        ClipCommand clip;
        TransformCommand transform;
        OpacityCommand opacity;
        ClearCommand clear;
        PointCommand point;
        LineCommand line;
        PolylineCommand polyline;
        CubicBezierCommand cubic_bezier;
        PolygonCommand polygon;
        RectCommand rect;
        CircleCommand circle;
        EllipseCommand ellipse;
        ArcCommand arc;
        TriangleCommand triangle;
        ProgressBarCommand progress_bar;
        TextCommand text;
        BitmapCommand bitmap;
        PathCommand path;
        GradientCommand gradient;
        VectorAssetCommand vector_asset;

        constexpr Payload() : clear{} {}
    } payload{};

    static Command begin_frame(std::uint16_t width, std::uint16_t height, Color background = Color::black());
    static Command end_frame();
    static Command push_clip(const Rect& rect);
    static Command pop_clip();
    static Command set_transform(const Transform& transform);
    static Command set_opacity(float opacity);
    static Command clear(Color color);
    static Command point(Point point, Color color);
    static Command line(Point start, Point end, const StrokeStyle& stroke);
    static Command polyline(const Point* points, std::size_t count, const StrokeStyle& stroke, bool closed = false);
    static Command cubic_bezier(Point p0, Point p1, Point p2, Point p3, const StrokeStyle& stroke, std::uint8_t segments = 24U);
    static Command rect(const Rect& area, RectMode mode, const FillStyle& fill, const StrokeStyle& stroke, float radius = 0.0F);
    static Command circle(Point center, float radius, RectMode mode, const FillStyle& fill, const StrokeStyle& stroke);
    static Command ellipse(const Rect& bounds, RectMode mode, const FillStyle& fill, const StrokeStyle& stroke);
    static Command arc(Point center, float radius, float start_deg, float sweep_deg, const StrokeStyle& stroke);
    static Command triangle(Point p0, Point p1, Point p2, RectMode mode, const FillStyle& fill, const StrokeStyle& stroke);
    static Command polygon(const Point* points, std::size_t count, RectMode mode, const FillStyle& fill, const StrokeStyle& stroke);
    static Command progress_bar(const ProgressBarCommand& progress_bar);
    static Command text(const Rect& area, const char* text, std::size_t length, const TextStyle& style);
    static Command bitmap(const Rect& area, const AssetRef& bitmap, PixelFormat pixel_format, std::uint16_t width, std::uint16_t height);
    static Command path(const PathRef& path, const Rect& bounds, RectMode mode, const FillStyle& fill, const StrokeStyle& stroke);
    static Command gradient(const Rect& area, Point start, Point end, const GradientStop* stops, std::size_t stop_count);
    static Command svg(const Rect& area, const AssetRef& asset);
    static Command lottie(const Rect& area, const AssetRef& asset);
};

CommandCaps required_caps(const Command& command);
bool is_valid(const Command& command);

}  // namespace algorithm::graphics

#endif  // ALGORITHM_GRAPHICS_COMMAND_HPP_
