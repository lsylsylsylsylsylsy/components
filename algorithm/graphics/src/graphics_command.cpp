#include "graphics_command.hpp"

namespace algorithm::graphics {

Command Command::begin_frame(std::uint16_t width, std::uint16_t height, Color background)
{
    Command command{};
    command.type = CommandType::begin_frame;
    command.payload.begin_frame = BeginFrameCommand{.width = width, .height = height, .background = background};
    return command;
}

Command Command::end_frame()
{
    Command command{};
    command.type = CommandType::end_frame;
    return command;
}

Command Command::push_clip(const Rect& rect)
{
    Command command{};
    command.type = CommandType::push_clip;
    command.payload.clip = ClipCommand{.rect = rect};
    return command;
}

Command Command::pop_clip()
{
    Command command{};
    command.type = CommandType::pop_clip;
    return command;
}

Command Command::set_transform(const Transform& transform)
{
    Command command{};
    command.type = CommandType::set_transform;
    command.payload.transform = TransformCommand{.transform = transform};
    return command;
}

Command Command::set_opacity(float opacity)
{
    Command command{};
    command.type = CommandType::set_opacity;
    command.payload.opacity = OpacityCommand{.opacity = opacity};
    return command;
}

Command Command::clear(Color color)
{
    Command command{};
    command.type = CommandType::clear;
    command.payload.clear = ClearCommand{.color = color};
    return command;
}

Command Command::point(Point point, Color color)
{
    Command command{};
    command.type = CommandType::draw_point;
    command.payload.point = PointCommand{.point = point, .color = color};
    return command;
}

Command Command::line(Point start, Point end, const StrokeStyle& stroke)
{
    Command command{};
    command.type = CommandType::draw_line;
    command.payload.line = LineCommand{.start = start, .end = end, .stroke = stroke};
    return command;
}

Command Command::polyline(const Point* points, std::size_t count, const StrokeStyle& stroke, bool closed)
{
    Command command{};
    command.type = CommandType::draw_polyline;
    command.payload.polyline = PolylineCommand{.points = points, .count = count, .stroke = stroke, .closed = closed};
    return command;
}

Command Command::cubic_bezier(Point p0, Point p1, Point p2, Point p3, const StrokeStyle& stroke, std::uint8_t segments)
{
    Command command{};
    command.type = CommandType::draw_cubic_bezier;
    command.payload.cubic_bezier = CubicBezierCommand{.p0 = p0, .p1 = p1, .p2 = p2, .p3 = p3, .stroke = stroke, .segments = segments};
    return command;
}

Command Command::rect(const Rect& area, RectMode mode, const FillStyle& fill, const StrokeStyle& stroke, float radius)
{
    Command command{};
    command.type = CommandType::draw_rect;
    command.payload.rect = RectCommand{.rect = area, .mode = mode, .fill = fill, .stroke = stroke, .radius = radius};
    return command;
}

Command Command::circle(Point center, float radius, RectMode mode, const FillStyle& fill, const StrokeStyle& stroke)
{
    Command command{};
    command.type = CommandType::draw_circle;
    command.payload.circle = CircleCommand{.center = center, .radius = radius, .mode = mode, .fill = fill, .stroke = stroke};
    return command;
}

Command Command::ellipse(const Rect& bounds, RectMode mode, const FillStyle& fill, const StrokeStyle& stroke)
{
    Command command{};
    command.type = CommandType::draw_ellipse;
    command.payload.ellipse = EllipseCommand{.bounds = bounds, .mode = mode, .fill = fill, .stroke = stroke};
    return command;
}

Command Command::arc(Point center, float radius, float start_deg, float sweep_deg, const StrokeStyle& stroke)
{
    Command command{};
    command.type = CommandType::draw_arc;
    command.payload.arc = ArcCommand{.center = center, .radius = radius, .start_deg = start_deg, .sweep_deg = sweep_deg, .stroke = stroke};
    return command;
}

Command Command::triangle(Point p0, Point p1, Point p2, RectMode mode, const FillStyle& fill, const StrokeStyle& stroke)
{
    Command command{};
    command.type = CommandType::draw_triangle;
    command.payload.triangle = TriangleCommand{.p0 = p0, .p1 = p1, .p2 = p2, .mode = mode, .fill = fill, .stroke = stroke};
    return command;
}

Command Command::polygon(const Point* points, std::size_t count, RectMode mode, const FillStyle& fill, const StrokeStyle& stroke)
{
    Command command{};
    command.type = CommandType::draw_polygon;
    command.payload.polygon = PolygonCommand{.points = points, .count = count, .mode = mode, .fill = fill, .stroke = stroke};
    return command;
}

Command Command::progress_bar(const ProgressBarCommand& progress_bar)
{
    Command command{};
    command.type = CommandType::draw_progress_bar;
    command.payload.progress_bar = progress_bar;
    return command;
}

Command Command::text(const Rect& area, const char* text, std::size_t length, const TextStyle& style)
{
    Command command{};
    command.type = CommandType::draw_text;
    command.payload.text = TextCommand{.area = area, .text = text, .length = length, .style = style};
    return command;
}

Command Command::bitmap(const Rect& area,
                        const AssetRef& bitmap,
                        PixelFormat pixel_format,
                        std::uint16_t width,
                        std::uint16_t height)
{
    Command command{};
    command.type = CommandType::draw_bitmap;
    command.payload.bitmap = BitmapCommand{
        .area = area,
        .bitmap = bitmap,
        .pixel_format = pixel_format,
        .source_width = width,
        .source_height = height,
    };
    return command;
}

Command Command::path(const PathRef& path, const Rect& bounds, RectMode mode, const FillStyle& fill, const StrokeStyle& stroke)
{
    Command command{};
    command.type = CommandType::draw_path;
    command.payload.path = PathCommand{.path = path, .bounds = bounds, .mode = mode, .fill = fill, .stroke = stroke};
    return command;
}

Command Command::gradient(const Rect& area, Point start, Point end, const GradientStop* stops, std::size_t stop_count)
{
    Command command{};
    command.type = CommandType::draw_gradient;
    command.payload.gradient = GradientCommand{.area = area, .start = start, .end = end, .stops = stops, .stop_count = stop_count};
    return command;
}

Command Command::svg(const Rect& area, const AssetRef& asset)
{
    Command command{};
    command.type = CommandType::draw_svg;
    command.payload.vector_asset = VectorAssetCommand{.area = area, .asset = asset};
    return command;
}

Command Command::lottie(const Rect& area, const AssetRef& asset)
{
    Command command{};
    command.type = CommandType::draw_lottie;
    command.payload.vector_asset = VectorAssetCommand{.area = area, .asset = asset};
    return command;
}

CommandCaps required_caps(const Command& command)
{
    CommandCaps caps{};
    switch (command.type) {
    case CommandType::push_clip:
    case CommandType::pop_clip:
        caps.clip = true;
        break;
    case CommandType::set_transform:
        caps.transform = true;
        break;
    case CommandType::set_opacity:
        caps.alpha = true;
        break;
    case CommandType::clear:
    case CommandType::draw_point:
    case CommandType::draw_line:
    case CommandType::draw_polyline:
    case CommandType::draw_cubic_bezier:
    case CommandType::draw_rect:
    case CommandType::draw_circle:
    case CommandType::draw_ellipse:
    case CommandType::draw_arc:
    case CommandType::draw_triangle:
    case CommandType::draw_polygon:
    case CommandType::draw_progress_bar:
        caps.color = true;
        break;
    case CommandType::draw_text:
        caps.color = true;
        caps.rich_text = command.payload.text.style.rich_text;
        break;
    case CommandType::draw_bitmap:
        caps.bitmap = true;
        caps.color = command.payload.bitmap.pixel_format != PixelFormat::mono1;
        break;
    case CommandType::draw_path:
        caps.path = true;
        caps.color = true;
        break;
    case CommandType::draw_gradient:
        caps.gradient = true;
        caps.color = true;
        break;
    case CommandType::draw_svg:
        caps.svg = true;
        caps.color = true;
        caps.path = true;
        break;
    case CommandType::draw_lottie:
        caps.lottie = true;
        caps.color = true;
        caps.path = true;
        break;
    default:
        break;
    }
    return caps;
}

bool is_valid(const Command& command)
{
    switch (command.type) {
    case CommandType::begin_frame:
        return (command.payload.begin_frame.width > 0U) && (command.payload.begin_frame.height > 0U);
    case CommandType::push_clip:
        return !is_empty(command.payload.clip.rect);
    case CommandType::set_opacity:
        return (command.payload.opacity.opacity >= 0.0F) && (command.payload.opacity.opacity <= 1.0F);
    case CommandType::draw_rect:
        return !is_empty(command.payload.rect.rect);
    case CommandType::draw_circle:
        return command.payload.circle.radius > 0.0F;
    case CommandType::draw_polyline:
        return (command.payload.polyline.points != nullptr) && (command.payload.polyline.count >= 2U);
    case CommandType::draw_cubic_bezier:
        return command.payload.cubic_bezier.segments > 0U;
    case CommandType::draw_ellipse:
        return !is_empty(command.payload.ellipse.bounds);
    case CommandType::draw_arc:
        return (command.payload.arc.radius > 0.0F) && (command.payload.arc.sweep_deg != 0.0F);
    case CommandType::draw_triangle:
        return true;
    case CommandType::draw_polygon:
        return (command.payload.polygon.points != nullptr) && (command.payload.polygon.count >= 3U);
    case CommandType::draw_progress_bar:
        return !is_empty(command.payload.progress_bar.area) && (command.payload.progress_bar.max != command.payload.progress_bar.min);
    case CommandType::draw_text:
        return !is_empty(command.payload.text.area) &&
               (command.payload.text.text != nullptr) &&
               (command.payload.text.length > 0U);
    case CommandType::draw_bitmap:
        return !is_empty(command.payload.bitmap.area) &&
               (command.payload.bitmap.bitmap.data != nullptr) &&
               (command.payload.bitmap.bitmap.size > 0U) &&
               (command.payload.bitmap.source_width > 0U) &&
               (command.payload.bitmap.source_height > 0U);
    case CommandType::draw_path:
        return !is_empty(command.payload.path.bounds) &&
               (command.payload.path.path.commands != nullptr) &&
               (command.payload.path.path.count > 0U);
    case CommandType::draw_gradient:
        return !is_empty(command.payload.gradient.area) &&
               (command.payload.gradient.stops != nullptr) &&
               (command.payload.gradient.stop_count >= 2U);
    case CommandType::draw_svg:
    case CommandType::draw_lottie:
        return !is_empty(command.payload.vector_asset.area) &&
               (command.payload.vector_asset.asset.data != nullptr) &&
               (command.payload.vector_asset.asset.size > 0U);
    case CommandType::nop:
    case CommandType::end_frame:
    case CommandType::pop_clip:
    case CommandType::set_transform:
    case CommandType::clear:
    case CommandType::draw_point:
    case CommandType::draw_line:
        return true;
    default:
        return false;
    }
}

}  // namespace algorithm::graphics
