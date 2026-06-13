#include "graphics_u8g2_renderer.hpp"

#if defined(ALGORITHM_GRAPHICS_ENABLE_U8G2)

namespace algorithm::graphics {

namespace {

u8g2_uint_t to_u8g2(float value)
{
    return static_cast<u8g2_uint_t>((value <= 0.0F) ? 0U : static_cast<std::uint32_t>(value + 0.5F));
}

Point cubic_point(const CubicBezierCommand& command, float t)
{
    const float u = 1.0F - t;
    const float uu = u * u;
    const float tt = t * t;
    const float uuu = uu * u;
    const float ttt = tt * t;
    return Point{
        command.p0.x * uuu + 3.0F * command.p1.x * uu * t + 3.0F * command.p2.x * u * tt + command.p3.x * ttt,
        command.p0.y * uuu + 3.0F * command.p1.y * uu * t + 3.0F * command.p2.y * u * tt + command.p3.y * ttt,
    };
}

}  // namespace

U8g2RenderTarget::U8g2RenderTarget(const U8g2TargetConfig& config) : config_(config) {}

std::uint16_t U8g2RenderTarget::width() const { return config_.width; }

std::uint16_t U8g2RenderTarget::height() const { return config_.height; }

PixelFormat U8g2RenderTarget::pixel_format() const { return PixelFormat::mono1; }

RenderCaps U8g2RenderTarget::caps() const
{
    return RenderCaps{
        .level = RenderLevel::mono_basic,
        .preferred_pixel_format = PixelFormat::mono1,
        .color = false,
        .alpha = false,
        .transform = false,
        .clip = false,
        .bitmap = true,
        .path = false,
        .gradient = false,
        .rich_text = false,
        .svg = false,
        .lottie = false,
    };
}

TargetKind U8g2RenderTarget::kind() const { return TargetKind::u8g2; }

Status U8g2RenderTarget::present()
{
    if (config_.handle == nullptr) {
        return Status::invalid_argument;
    }
    if (config_.send_buffer_after_render) {
        u8g2_SendBuffer(config_.handle);
    }
    return Status::ok;
}

u8g2_t* U8g2RenderTarget::handle() const { return config_.handle; }

const std::uint8_t* U8g2RenderTarget::font() const { return config_.font; }

RenderCaps U8g2Renderer::caps() const
{
    return RenderCaps{
        .level = RenderLevel::mono_basic,
        .preferred_pixel_format = PixelFormat::mono1,
        .color = false,
        .alpha = false,
        .transform = false,
        .clip = false,
        .bitmap = true,
        .path = false,
        .gradient = false,
        .rich_text = false,
        .svg = false,
        .lottie = false,
    };
}

Status U8g2Renderer::render(const DrawListView& list, RenderTarget& target)
{
    if (target.kind() != TargetKind::u8g2) {
        return Status::invalid_argument;
    }
    U8g2RenderTarget* u8g2_target = static_cast<U8g2RenderTarget*>(&target);
    if ((u8g2_target == nullptr) || (u8g2_target->handle() == nullptr)) {
        return Status::invalid_argument;
    }

    for (std::size_t i = 0U; i < list.count; ++i) {
        const Status status = execute(list.commands[i], *u8g2_target);
        if (status != Status::ok) {
            return status;
        }
    }
    return u8g2_target->present();
}

Status U8g2Renderer::execute(const Command& command, U8g2RenderTarget& target)
{
    u8g2_t* const handle = target.handle();
    switch (command.type) {
    case CommandType::begin_frame:
    case CommandType::clear:
        u8g2_ClearBuffer(handle);
        return Status::ok;
    case CommandType::end_frame:
    case CommandType::nop:
        return Status::ok;
    case CommandType::draw_line:
        u8g2_DrawLine(handle,
                      to_u8g2(command.payload.line.start.x),
                      to_u8g2(command.payload.line.start.y),
                      to_u8g2(command.payload.line.end.x),
                      to_u8g2(command.payload.line.end.y));
        return Status::ok;
    case CommandType::draw_point:
        u8g2_DrawPixel(handle, to_u8g2(command.payload.point.point.x), to_u8g2(command.payload.point.point.y));
        return Status::ok;
    case CommandType::draw_polyline:
        for (std::size_t i = 1U; i < command.payload.polyline.count; ++i) {
            u8g2_DrawLine(handle,
                          to_u8g2(command.payload.polyline.points[i - 1U].x),
                          to_u8g2(command.payload.polyline.points[i - 1U].y),
                          to_u8g2(command.payload.polyline.points[i].x),
                          to_u8g2(command.payload.polyline.points[i].y));
        }
        if (command.payload.polyline.closed && (command.payload.polyline.count > 2U)) {
            u8g2_DrawLine(handle,
                          to_u8g2(command.payload.polyline.points[command.payload.polyline.count - 1U].x),
                          to_u8g2(command.payload.polyline.points[command.payload.polyline.count - 1U].y),
                          to_u8g2(command.payload.polyline.points[0].x),
                          to_u8g2(command.payload.polyline.points[0].y));
        }
        return Status::ok;
    case CommandType::draw_cubic_bezier: {
        Point previous = command.payload.cubic_bezier.p0;
        const std::uint8_t segments = (command.payload.cubic_bezier.segments == 0U) ? 1U : command.payload.cubic_bezier.segments;
        for (std::uint8_t i = 1U; i <= segments; ++i) {
            const Point current = cubic_point(command.payload.cubic_bezier, static_cast<float>(i) / static_cast<float>(segments));
            u8g2_DrawLine(handle, to_u8g2(previous.x), to_u8g2(previous.y), to_u8g2(current.x), to_u8g2(current.y));
            previous = current;
        }
        return Status::ok;
    }
    case CommandType::draw_rect:
        if (command.payload.rect.mode == RectMode::fill) {
            if (command.payload.rect.radius > 0.0F) {
                u8g2_DrawRBox(handle,
                              to_u8g2(command.payload.rect.rect.x),
                              to_u8g2(command.payload.rect.rect.y),
                              to_u8g2(command.payload.rect.rect.w),
                              to_u8g2(command.payload.rect.rect.h),
                              to_u8g2(command.payload.rect.radius));
            } else {
                u8g2_DrawBox(handle,
                             to_u8g2(command.payload.rect.rect.x),
                             to_u8g2(command.payload.rect.rect.y),
                             to_u8g2(command.payload.rect.rect.w),
                             to_u8g2(command.payload.rect.rect.h));
            }
        } else {
            if (command.payload.rect.radius > 0.0F) {
                u8g2_DrawRFrame(handle,
                                to_u8g2(command.payload.rect.rect.x),
                                to_u8g2(command.payload.rect.rect.y),
                                to_u8g2(command.payload.rect.rect.w),
                                to_u8g2(command.payload.rect.rect.h),
                                to_u8g2(command.payload.rect.radius));
            } else {
                u8g2_DrawFrame(handle,
                               to_u8g2(command.payload.rect.rect.x),
                               to_u8g2(command.payload.rect.rect.y),
                               to_u8g2(command.payload.rect.rect.w),
                               to_u8g2(command.payload.rect.rect.h));
            }
        }
        return Status::ok;
    case CommandType::draw_circle:
        if (command.payload.circle.mode == RectMode::fill) {
            u8g2_DrawDisc(handle,
                          to_u8g2(command.payload.circle.center.x),
                          to_u8g2(command.payload.circle.center.y),
                          to_u8g2(command.payload.circle.radius),
                          U8G2_DRAW_ALL);
        } else {
            u8g2_DrawCircle(handle,
                            to_u8g2(command.payload.circle.center.x),
                            to_u8g2(command.payload.circle.center.y),
                            to_u8g2(command.payload.circle.radius),
                            U8G2_DRAW_ALL);
        }
        return Status::ok;
    case CommandType::draw_ellipse:
        if (command.payload.ellipse.mode == RectMode::fill) {
            u8g2_DrawFilledEllipse(handle,
                                   to_u8g2(command.payload.ellipse.bounds.x + command.payload.ellipse.bounds.w * 0.5F),
                                   to_u8g2(command.payload.ellipse.bounds.y + command.payload.ellipse.bounds.h * 0.5F),
                                   to_u8g2(command.payload.ellipse.bounds.w * 0.5F),
                                   to_u8g2(command.payload.ellipse.bounds.h * 0.5F),
                                   U8G2_DRAW_ALL);
        } else {
            u8g2_DrawEllipse(handle,
                             to_u8g2(command.payload.ellipse.bounds.x + command.payload.ellipse.bounds.w * 0.5F),
                             to_u8g2(command.payload.ellipse.bounds.y + command.payload.ellipse.bounds.h * 0.5F),
                             to_u8g2(command.payload.ellipse.bounds.w * 0.5F),
                             to_u8g2(command.payload.ellipse.bounds.h * 0.5F),
                             U8G2_DRAW_ALL);
        }
        return Status::ok;
    case CommandType::draw_arc:
        u8g2_DrawArc(handle,
                     to_u8g2(command.payload.arc.center.x),
                     to_u8g2(command.payload.arc.center.y),
                     to_u8g2(command.payload.arc.radius),
                     static_cast<std::uint8_t>(command.payload.arc.start_deg),
                     static_cast<std::uint8_t>(command.payload.arc.start_deg + command.payload.arc.sweep_deg));
        return Status::ok;
    case CommandType::draw_triangle:
        if (command.payload.triangle.mode == RectMode::fill) {
            u8g2_DrawTriangle(handle,
                              to_u8g2(command.payload.triangle.p0.x),
                              to_u8g2(command.payload.triangle.p0.y),
                              to_u8g2(command.payload.triangle.p1.x),
                              to_u8g2(command.payload.triangle.p1.y),
                              to_u8g2(command.payload.triangle.p2.x),
                              to_u8g2(command.payload.triangle.p2.y));
        } else {
            u8g2_DrawLine(handle, to_u8g2(command.payload.triangle.p0.x), to_u8g2(command.payload.triangle.p0.y), to_u8g2(command.payload.triangle.p1.x), to_u8g2(command.payload.triangle.p1.y));
            u8g2_DrawLine(handle, to_u8g2(command.payload.triangle.p1.x), to_u8g2(command.payload.triangle.p1.y), to_u8g2(command.payload.triangle.p2.x), to_u8g2(command.payload.triangle.p2.y));
            u8g2_DrawLine(handle, to_u8g2(command.payload.triangle.p2.x), to_u8g2(command.payload.triangle.p2.y), to_u8g2(command.payload.triangle.p0.x), to_u8g2(command.payload.triangle.p0.y));
        }
        return Status::ok;
    case CommandType::draw_polygon:
        for (std::size_t i = 1U; i < command.payload.polygon.count; ++i) {
            u8g2_DrawLine(handle,
                          to_u8g2(command.payload.polygon.points[i - 1U].x),
                          to_u8g2(command.payload.polygon.points[i - 1U].y),
                          to_u8g2(command.payload.polygon.points[i].x),
                          to_u8g2(command.payload.polygon.points[i].y));
        }
        u8g2_DrawLine(handle,
                      to_u8g2(command.payload.polygon.points[command.payload.polygon.count - 1U].x),
                      to_u8g2(command.payload.polygon.points[command.payload.polygon.count - 1U].y),
                      to_u8g2(command.payload.polygon.points[0].x),
                      to_u8g2(command.payload.polygon.points[0].y));
        return Status::ok;
    case CommandType::draw_progress_bar: {
        const ProgressBarCommand& bar = command.payload.progress_bar;
        const float ratio = (bar.value - bar.min) / (bar.max - bar.min);
        u8g2_DrawFrame(handle, to_u8g2(bar.area.x), to_u8g2(bar.area.y), to_u8g2(bar.area.w), to_u8g2(bar.area.h));
        u8g2_DrawBox(handle,
                     to_u8g2(bar.area.x + 1.0F),
                     to_u8g2(bar.area.y + 1.0F),
                     to_u8g2((bar.area.w - 2.0F) * ((ratio < 0.0F) ? 0.0F : ((ratio > 1.0F) ? 1.0F : ratio))),
                     to_u8g2(bar.area.h - 2.0F));
        return Status::ok;
    }
    case CommandType::draw_text:
        return draw_text(command.payload.text, target);
    case CommandType::draw_bitmap:
        if ((command.payload.bitmap.pixel_format != PixelFormat::mono1) || (command.payload.bitmap.bitmap.data == nullptr)) {
            return Status::not_supported;
        }
        u8g2_DrawXBM(handle,
                     to_u8g2(command.payload.bitmap.area.x),
                     to_u8g2(command.payload.bitmap.area.y),
                     command.payload.bitmap.source_width,
                     command.payload.bitmap.source_height,
                     static_cast<const std::uint8_t*>(command.payload.bitmap.bitmap.data));
        return Status::ok;
    default:
        return Status::not_supported;
    }
}

Status U8g2Renderer::draw_text(const TextCommand& command, U8g2RenderTarget& target)
{
    if ((command.text == nullptr) || (command.length == 0U)) {
        return Status::invalid_argument;
    }
    if (target.font() != nullptr) {
        u8g2_SetFont(target.handle(), target.font());
    }
    u8g2_SetFontPosTop(target.handle());

    char text_buffer[128]{};
    const std::size_t copy_length = (command.length < (sizeof(text_buffer) - 1U)) ? command.length : (sizeof(text_buffer) - 1U);
    for (std::size_t i = 0U; i < copy_length; ++i) {
        text_buffer[i] = command.text[i];
    }
    text_buffer[copy_length] = '\0';

    if (command.style.wrap) {
        (void)u8g2_DrawUTF8Lines(target.handle(),
                                 to_u8g2(command.area.x),
                                 to_u8g2(command.area.y),
                                 to_u8g2(command.area.w),
                                 static_cast<u8g2_uint_t>(command.style.size_px),
                                 text_buffer);
    } else {
        (void)u8g2_DrawUTF8(target.handle(), to_u8g2(command.area.x), to_u8g2(command.area.y), text_buffer);
    }
    return Status::ok;
}

}  // namespace algorithm::graphics

#endif  // ALGORITHM_GRAPHICS_ENABLE_U8G2
