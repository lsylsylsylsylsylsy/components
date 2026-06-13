#ifndef ALGORITHM_GRAPHICS_CANVAS_HPP_
#define ALGORITHM_GRAPHICS_CANVAS_HPP_

#include "graphics_draw_list.hpp"

#include <cstddef>

namespace algorithm::graphics {

/**
 * @brief 面向业务层的命令生成器。
 *
 * Canvas 只记录绘制意图，不直接绘制像素；后续由 Renderer 解释命令。
 */
template <std::size_t MaxCommands>
class Canvas {
public:
    explicit Canvas(FixedDrawList<MaxCommands>& list) : list_(&list) {}

    Status begin_frame(std::uint16_t width, std::uint16_t height, Color background = Color::black())
    {
        return list_->push(Command::begin_frame(width, height, background));
    }

    Status end_frame() { return list_->push(Command::end_frame()); }
    Status clear(Color color) { return list_->push(Command::clear(color)); }
    Status push_clip(const Rect& rect) { return list_->push(Command::push_clip(rect)); }
    Status pop_clip() { return list_->push(Command::pop_clip()); }
    Status set_transform(const Transform& transform) { return list_->push(Command::set_transform(transform)); }
    Status set_opacity(float opacity) { return list_->push(Command::set_opacity(opacity)); }
    Status point(Point point, Color color) { return list_->push(Command::point(point, color)); }

    Status line(Point start, Point end, Color color, float width = 1.0F)
    {
        return list_->push(Command::line(start, end, StrokeStyle{.color = color, .width = width}));
    }

    Status polyline(const Point* points, std::size_t count, Color color, float width = 1.0F, bool closed = false)
    {
        return list_->push(Command::polyline(points, count, StrokeStyle{.color = color, .width = width}, closed));
    }

    Status cubic_bezier(Point p0, Point p1, Point p2, Point p3, Color color, float width = 1.0F, std::uint8_t segments = 24U)
    {
        return list_->push(Command::cubic_bezier(p0,
                                                 p1,
                                                 p2,
                                                 p3,
                                                 StrokeStyle{.color = color, .width = width},
                                                 segments));
    }

    Status rect(const Rect& area, Color color, float width = 1.0F, float radius = 0.0F)
    {
        return list_->push(Command::rect(area,
                                         RectMode::stroke,
                                         FillStyle{},
                                         StrokeStyle{.color = color, .width = width},
                                         radius));
    }

    Status fill_rect(const Rect& area, Color color, float radius = 0.0F)
    {
        return list_->push(Command::rect(area, RectMode::fill, FillStyle{.color = color}, StrokeStyle{}, radius));
    }

    Status circle(Point center, float radius, Color color, float width = 1.0F)
    {
        return list_->push(Command::circle(center,
                                           radius,
                                           RectMode::stroke,
                                           FillStyle{},
                                           StrokeStyle{.color = color, .width = width}));
    }

    Status fill_circle(Point center, float radius, Color color)
    {
        return list_->push(Command::circle(center, radius, RectMode::fill, FillStyle{.color = color}, StrokeStyle{}));
    }

    Status ellipse(const Rect& bounds, Color color, float width = 1.0F)
    {
        return list_->push(Command::ellipse(bounds, RectMode::stroke, FillStyle{}, StrokeStyle{.color = color, .width = width}));
    }

    Status fill_ellipse(const Rect& bounds, Color color)
    {
        return list_->push(Command::ellipse(bounds, RectMode::fill, FillStyle{.color = color}, StrokeStyle{}));
    }

    Status arc(Point center, float radius, float start_deg, float sweep_deg, Color color, float width = 1.0F)
    {
        return list_->push(Command::arc(center, radius, start_deg, sweep_deg, StrokeStyle{.color = color, .width = width}));
    }

    Status triangle(Point p0, Point p1, Point p2, Color color, float width = 1.0F)
    {
        return list_->push(Command::triangle(p0,
                                             p1,
                                             p2,
                                             RectMode::stroke,
                                             FillStyle{},
                                             StrokeStyle{.color = color, .width = width}));
    }

    Status fill_triangle(Point p0, Point p1, Point p2, Color color)
    {
        return list_->push(Command::triangle(p0, p1, p2, RectMode::fill, FillStyle{.color = color}, StrokeStyle{}));
    }

    Status polygon(const Point* points, std::size_t count, Color color, float width = 1.0F)
    {
        return list_->push(Command::polygon(points,
                                            count,
                                            RectMode::stroke,
                                            FillStyle{},
                                            StrokeStyle{.color = color, .width = width}));
    }

    Status fill_polygon(const Point* points, std::size_t count, Color color)
    {
        return list_->push(Command::polygon(points, count, RectMode::fill, FillStyle{.color = color}, StrokeStyle{}));
    }

    Status progress_bar(const Rect& area, float value, float min, float max, Color background, Color foreground, Color border)
    {
        return list_->push(Command::progress_bar(ProgressBarCommand{
            .area = area,
            .value = value,
            .min = min,
            .max = max,
            .background = background,
            .foreground = foreground,
            .border = border,
            .border_width = 1.0F,
            .radius = 0.0F,
        }));
    }

    Status text(const Rect& area, const char* text, const TextStyle& style)
    {
        return list_->push(Command::text(area, text, c_string_length(text), style));
    }

    Status text(const Rect& area, const char* text, std::size_t length, const TextStyle& style)
    {
        return list_->push(Command::text(area, text, length, style));
    }

    Status bitmap(const Rect& area, const AssetRef& bitmap, PixelFormat pixel_format, std::uint16_t width, std::uint16_t height)
    {
        return list_->push(Command::bitmap(area, bitmap, pixel_format, width, height));
    }

    Status path(const PathRef& path, const Rect& bounds, RectMode mode, const FillStyle& fill, const StrokeStyle& stroke)
    {
        return list_->push(Command::path(path, bounds, mode, fill, stroke));
    }

    Status gradient(const Rect& area, Point start, Point end, const GradientStop* stops, std::size_t stop_count)
    {
        return list_->push(Command::gradient(area, start, end, stops, stop_count));
    }

    Status svg(const Rect& area, const AssetRef& asset) { return list_->push(Command::svg(area, asset)); }
    Status lottie(const Rect& area, const AssetRef& asset) { return list_->push(Command::lottie(area, asset)); }

private:
    static std::size_t c_string_length(const char* text)
    {
        if (text == nullptr) {
            return 0U;
        }
        std::size_t length = 0U;
        while (text[length] != '\0') {
            ++length;
        }
        return length;
    }

    FixedDrawList<MaxCommands>* list_;
};

}  // namespace algorithm::graphics

#endif  // ALGORITHM_GRAPHICS_CANVAS_HPP_
