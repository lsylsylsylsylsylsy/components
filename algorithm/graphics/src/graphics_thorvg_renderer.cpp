#include "graphics_thorvg_renderer.hpp"

#if defined(ALGORITHM_GRAPHICS_ENABLE_THORVG)

namespace algorithm::graphics {

namespace {

Status from_tvg(tvg::Result result)
{
    switch (result) {
    case tvg::Result::Success:
        return Status::ok;
    case tvg::Result::InvalidArguments:
        return Status::invalid_argument;
    case tvg::Result::NonSupport:
        return Status::not_supported;
    case tvg::Result::FailedAllocation:
    case tvg::Result::InsufficientCondition:
        return Status::not_ready;
    default:
        return Status::not_supported;
    }
}

tvg::StrokeCap to_tvg(LineCap cap)
{
    switch (cap) {
    case LineCap::round:
        return tvg::StrokeCap::Round;
    case LineCap::square:
        return tvg::StrokeCap::Square;
    default:
        return tvg::StrokeCap::Butt;
    }
}

tvg::StrokeJoin to_tvg(LineJoin join)
{
    switch (join) {
    case LineJoin::round:
        return tvg::StrokeJoin::Round;
    case LineJoin::bevel:
        return tvg::StrokeJoin::Bevel;
    default:
        return tvg::StrokeJoin::Miter;
    }
}

Status add_shape(tvg::Canvas* canvas, tvg::Shape* shape)
{
    if ((canvas == nullptr) || (shape == nullptr)) {
        return Status::invalid_argument;
    }
    const Status status = from_tvg(canvas->add(shape));
    if (status != Status::ok) {
        shape->unref();
    }
    return status;
}

Status apply_fill_and_stroke(tvg::Shape* shape, RectMode mode, const FillStyle& fill, const StrokeStyle& stroke)
{
    if ((mode == RectMode::fill) || (mode == RectMode::fill_stroke)) {
        const Status status = from_tvg(shape->fill(fill.color.r, fill.color.g, fill.color.b, fill.color.a));
        if (status != Status::ok) {
            return status;
        }
    }
    if ((mode == RectMode::stroke) || (mode == RectMode::fill_stroke)) {
        Status status = from_tvg(shape->strokeWidth(stroke.width));
        if (status != Status::ok) {
            return status;
        }
        status = from_tvg(shape->strokeFill(stroke.color.r, stroke.color.g, stroke.color.b, stroke.color.a));
        if (status != Status::ok) {
            return status;
        }
        (void)shape->strokeCap(to_tvg(stroke.cap));
        (void)shape->strokeJoin(to_tvg(stroke.join));
    }
    return Status::ok;
}

}  // namespace

ThorvgRenderTarget::ThorvgRenderTarget(const ThorvgTargetConfig& config) : config_(config) {}

std::uint16_t ThorvgRenderTarget::width() const { return config_.width; }

std::uint16_t ThorvgRenderTarget::height() const { return config_.height; }

PixelFormat ThorvgRenderTarget::pixel_format() const { return PixelFormat::argb8888; }

RenderCaps ThorvgRenderTarget::caps() const
{
    return RenderCaps{
        .level = RenderLevel::vector_full,
        .preferred_pixel_format = PixelFormat::argb8888,
        .color = true,
        .alpha = true,
        .transform = false,
        .clip = false,
        .bitmap = true,
        .path = true,
        .gradient = true,
        .rich_text = false,
        .svg = true,
        .lottie = true,
    };
}

TargetKind ThorvgRenderTarget::kind() const { return TargetKind::thorvg; }

tvg::Canvas* ThorvgRenderTarget::canvas() const { return config_.canvas; }

bool ThorvgRenderTarget::clear_before_render() const { return config_.clear_before_render; }

RenderCaps ThorvgRenderer::caps() const
{
    return RenderCaps{
        .level = RenderLevel::vector_full,
        .preferred_pixel_format = PixelFormat::argb8888,
        .color = true,
        .alpha = true,
        .transform = false,
        .clip = false,
        .bitmap = true,
        .path = true,
        .gradient = true,
        .rich_text = false,
        .svg = true,
        .lottie = true,
    };
}

Status ThorvgRenderer::render(const DrawListView& list, RenderTarget& target)
{
    if (target.kind() != TargetKind::thorvg) {
        return Status::invalid_argument;
    }
    ThorvgRenderTarget* tvg_target = static_cast<ThorvgRenderTarget*>(&target);
    if ((tvg_target == nullptr) || (tvg_target->canvas() == nullptr)) {
        return Status::invalid_argument;
    }
    if (tvg_target->clear_before_render()) {
        (void)tvg_target->canvas()->remove();
    }

    for (std::size_t i = 0U; i < list.count; ++i) {
        const Status status = execute(list.commands[i], *tvg_target);
        if (status != Status::ok) {
            return status;
        }
    }

    Status status = from_tvg(tvg_target->canvas()->update());
    if (status != Status::ok) {
        return status;
    }
    status = from_tvg(tvg_target->canvas()->draw(false));
    if (status != Status::ok) {
        return status;
    }
    return from_tvg(tvg_target->canvas()->sync());
}

Status ThorvgRenderer::execute(const Command& command, ThorvgRenderTarget& target)
{
    switch (command.type) {
    case CommandType::begin_frame:
    case CommandType::end_frame:
    case CommandType::nop:
    case CommandType::clear:
        return Status::ok;
    case CommandType::draw_line:
        return draw_line(command.payload.line, target);
    case CommandType::draw_rect:
        return draw_rect(command.payload.rect, target);
    case CommandType::draw_circle:
        return draw_circle(command.payload.circle, target);
    case CommandType::draw_bitmap:
        return draw_bitmap(command.payload.bitmap, target);
    case CommandType::draw_path:
        return draw_path(command.payload.path, target);
    case CommandType::draw_gradient:
        return draw_gradient(command.payload.gradient, target);
    case CommandType::draw_svg:
        return draw_vector_asset(command.payload.vector_asset, target, "svg");
    case CommandType::draw_lottie:
        return draw_vector_asset(command.payload.vector_asset, target, "lottie");
    default:
        return Status::not_supported;
    }
}

Status ThorvgRenderer::draw_rect(const RectCommand& command, ThorvgRenderTarget& target)
{
    tvg::Shape* shape = tvg::Shape::gen();
    if (shape == nullptr) {
        return Status::not_ready;
    }
    Status status = from_tvg(shape->appendRect(command.rect.x, command.rect.y, command.rect.w, command.rect.h, command.radius, command.radius));
    if (status != Status::ok) {
        shape->unref();
        return status;
    }
    status = apply_fill_and_stroke(shape, command.mode, command.fill, command.stroke);
    if (status != Status::ok) {
        shape->unref();
        return status;
    }
    return add_shape(target.canvas(), shape);
}

Status ThorvgRenderer::draw_circle(const CircleCommand& command, ThorvgRenderTarget& target)
{
    tvg::Shape* shape = tvg::Shape::gen();
    if (shape == nullptr) {
        return Status::not_ready;
    }
    Status status = from_tvg(shape->appendCircle(command.center.x, command.center.y, command.radius, command.radius));
    if (status != Status::ok) {
        shape->unref();
        return status;
    }
    status = apply_fill_and_stroke(shape, command.mode, command.fill, command.stroke);
    if (status != Status::ok) {
        shape->unref();
        return status;
    }
    return add_shape(target.canvas(), shape);
}

Status ThorvgRenderer::draw_line(const LineCommand& command, ThorvgRenderTarget& target)
{
    tvg::Shape* shape = tvg::Shape::gen();
    if (shape == nullptr) {
        return Status::not_ready;
    }
    Status status = from_tvg(shape->moveTo(command.start.x, command.start.y));
    if (status == Status::ok) {
        status = from_tvg(shape->lineTo(command.end.x, command.end.y));
    }
    if (status == Status::ok) {
        status = from_tvg(shape->strokeWidth(command.stroke.width));
    }
    if (status == Status::ok) {
        status = from_tvg(shape->strokeFill(command.stroke.color.r,
                                            command.stroke.color.g,
                                            command.stroke.color.b,
                                            command.stroke.color.a));
    }
    if (status != Status::ok) {
        shape->unref();
        return status;
    }
    (void)shape->strokeCap(to_tvg(command.stroke.cap));
    (void)shape->strokeJoin(to_tvg(command.stroke.join));
    return add_shape(target.canvas(), shape);
}

Status ThorvgRenderer::draw_bitmap(const BitmapCommand& command, ThorvgRenderTarget& target)
{
    if ((command.pixel_format != PixelFormat::argb8888) || (command.bitmap.data == nullptr)) {
        return Status::not_supported;
    }
    tvg::Picture* picture = tvg::Picture::gen();
    if (picture == nullptr) {
        return Status::not_ready;
    }
    Status status = from_tvg(picture->load(static_cast<const std::uint32_t*>(command.bitmap.data),
                                           command.source_width,
                                           command.source_height,
                                           tvg::ColorSpace::ARGB8888S,
                                           false));
    if (status == Status::ok) {
        status = from_tvg(picture->translate(command.area.x, command.area.y));
    }
    if (status == Status::ok) {
        status = from_tvg(picture->scale(command.area.w / static_cast<float>(command.source_width)));
    }
    if (status != Status::ok) {
        picture->unref();
        return status;
    }
    const Status add_status = from_tvg(target.canvas()->add(picture));
    if (add_status != Status::ok) {
        picture->unref();
    }
    return add_status;
}

Status ThorvgRenderer::draw_path(const PathCommand& command, ThorvgRenderTarget& target)
{
    tvg::Shape* shape = tvg::Shape::gen();
    if (shape == nullptr) {
        return Status::not_ready;
    }
    for (std::size_t i = 0U; i < command.path.count; ++i) {
        const PathElement& element = command.path.commands[i];
        Status status = Status::ok;
        switch (element.verb) {
        case PathVerb::move_to:
            status = from_tvg(shape->moveTo(element.p0.x, element.p0.y));
            break;
        case PathVerb::line_to:
            status = from_tvg(shape->lineTo(element.p0.x, element.p0.y));
            break;
        case PathVerb::cubic_to:
            status = from_tvg(shape->cubicTo(element.p0.x, element.p0.y, element.p1.x, element.p1.y, element.p2.x, element.p2.y));
            break;
        case PathVerb::close:
            status = from_tvg(shape->close());
            break;
        default:
            status = Status::invalid_argument;
            break;
        }
        if (status != Status::ok) {
            shape->unref();
            return status;
        }
    }

    const Status style_status = apply_fill_and_stroke(shape, command.mode, command.fill, command.stroke);
    if (style_status != Status::ok) {
        shape->unref();
        return style_status;
    }
    return add_shape(target.canvas(), shape);
}

Status ThorvgRenderer::draw_gradient(const GradientCommand& command, ThorvgRenderTarget& target)
{
    if (command.stop_count > 8U) {
        return Status::overflow;
    }
    tvg::LinearGradient* gradient = tvg::LinearGradient::gen();
    tvg::Shape* shape = tvg::Shape::gen();
    if ((gradient == nullptr) || (shape == nullptr)) {
        delete gradient;
        shape->unref();
        return Status::not_ready;
    }

    tvg::Fill::ColorStop stops[8]{};
    for (std::size_t i = 0U; i < command.stop_count; ++i) {
        stops[i] = tvg::Fill::ColorStop{
            command.stops[i].offset,
            command.stops[i].color.r,
            command.stops[i].color.g,
            command.stops[i].color.b,
            command.stops[i].color.a,
        };
    }

    Status status = from_tvg(gradient->linear(command.start.x, command.start.y, command.end.x, command.end.y));
    if (status == Status::ok) {
        status = from_tvg(gradient->colorStops(stops, static_cast<std::uint32_t>(command.stop_count)));
    }
    if (status == Status::ok) {
        status = from_tvg(shape->appendRect(command.area.x, command.area.y, command.area.w, command.area.h));
    }
    if (status == Status::ok) {
        status = from_tvg(shape->fill(gradient));
    }
    if (status != Status::ok) {
        delete gradient;
        shape->unref();
        return status;
    }
    return add_shape(target.canvas(), shape);
}

Status ThorvgRenderer::draw_vector_asset(const VectorAssetCommand& command, ThorvgRenderTarget& target, const char* mime_type)
{
    if ((command.asset.data == nullptr) || (command.asset.size == 0U)) {
        return Status::invalid_argument;
    }
    tvg::Picture* picture = tvg::Picture::gen();
    if (picture == nullptr) {
        return Status::not_ready;
    }
    Status status = from_tvg(picture->load(static_cast<const char*>(command.asset.data),
                                           static_cast<std::uint32_t>(command.asset.size),
                                           mime_type,
                                           nullptr,
                                           false));
    if (status == Status::ok) {
        status = from_tvg(picture->translate(command.area.x, command.area.y));
    }
    if (status != Status::ok) {
        picture->unref();
        return status;
    }
    const Status add_status = from_tvg(target.canvas()->add(picture));
    if (add_status != Status::ok) {
        picture->unref();
    }
    return add_status;
}

}  // namespace algorithm::graphics

#endif  // ALGORITHM_GRAPHICS_ENABLE_THORVG
