#include "graphics_lvgl_renderer.hpp"

#if defined(ALGORITHM_GRAPHICS_ENABLE_LVGL)

namespace algorithm::graphics {

namespace {

lv_coord_t to_lv_coord(float value)
{
    return static_cast<lv_coord_t>((value >= 0.0F) ? (value + 0.5F) : (value - 0.5F));
}

lv_color_t to_lv_color(Color color)
{
    return lv_color_make(color.r, color.g, color.b);
}

lv_opa_t to_lv_opa(std::uint8_t alpha)
{
    return static_cast<lv_opa_t>(alpha);
}

}  // namespace

LvglRenderTarget::LvglRenderTarget(const LvglTargetConfig& config) : config_(config) {}

std::uint16_t LvglRenderTarget::width() const { return config_.width; }

std::uint16_t LvglRenderTarget::height() const { return config_.height; }

PixelFormat LvglRenderTarget::pixel_format() const { return PixelFormat::argb8888; }

RenderCaps LvglRenderTarget::caps() const
{
    return RenderCaps{
        .level = RenderLevel::gui_widget,
        .preferred_pixel_format = PixelFormat::argb8888,
        .color = true,
        .alpha = true,
        .transform = false,
        .clip = false,
        .bitmap = true,
        .path = false,
        .gradient = false,
        .rich_text = true,
        .svg = false,
        .lottie = false,
    };
}

TargetKind LvglRenderTarget::kind() const { return TargetKind::lvgl; }

lv_obj_t* LvglRenderTarget::parent() const { return config_.parent; }

lv_point_precise_t* LvglRenderTarget::allocate_line_points()
{
    if (line_point_count_ >= kMaxLineObjects) {
        return nullptr;
    }
    lv_point_precise_t* points = line_points_[line_point_count_];
    ++line_point_count_;
    return points;
}

void LvglRenderTarget::reset_line_pool()
{
    line_point_count_ = 0U;
}

bool LvglRenderTarget::clean_before_render() const { return config_.clean_before_render; }

RenderCaps LvglRenderer::caps() const
{
    return RenderCaps{
        .level = RenderLevel::gui_widget,
        .preferred_pixel_format = PixelFormat::argb8888,
        .color = true,
        .alpha = true,
        .transform = false,
        .clip = false,
        .bitmap = true,
        .path = false,
        .gradient = false,
        .rich_text = true,
        .svg = false,
        .lottie = false,
    };
}

Status LvglRenderer::render(const DrawListView& list, RenderTarget& target)
{
    if (target.kind() != TargetKind::lvgl) {
        return Status::invalid_argument;
    }
    LvglRenderTarget* lvgl_target = static_cast<LvglRenderTarget*>(&target);
    if ((lvgl_target == nullptr) || (lvgl_target->parent() == nullptr)) {
        return Status::invalid_argument;
    }
    if (lvgl_target->clean_before_render()) {
        lv_obj_clean(lvgl_target->parent());
    }
    lvgl_target->reset_line_pool();

    for (std::size_t i = 0U; i < list.count; ++i) {
        const Status status = execute(list.commands[i], *lvgl_target);
        if (status != Status::ok) {
            return status;
        }
    }
    return Status::ok;
}

Status LvglRenderer::execute(const Command& command, LvglRenderTarget& target)
{
    switch (command.type) {
    case CommandType::begin_frame:
    case CommandType::clear:
        lv_obj_set_style_bg_color(target.parent(),
                                  (command.type == CommandType::begin_frame) ? to_lv_color(command.payload.begin_frame.background)
                                                                             : to_lv_color(command.payload.clear.color),
                                  LV_PART_MAIN);
        lv_obj_set_style_bg_opa(target.parent(), LV_OPA_COVER, LV_PART_MAIN);
        return Status::ok;
    case CommandType::end_frame:
    case CommandType::nop:
        return Status::ok;
    case CommandType::draw_text:
        return draw_text(command.payload.text, target);
    case CommandType::draw_line:
        return draw_line(command.payload.line, target);
    case CommandType::draw_rect:
        return draw_rect(command.payload.rect, target);
    case CommandType::draw_circle:
        return draw_circle(command.payload.circle, target);
    case CommandType::draw_bitmap:
        return draw_bitmap(command.payload.bitmap, target);
    default:
        return Status::not_supported;
    }
}

Status LvglRenderer::draw_text(const TextCommand& command, LvglRenderTarget& target)
{
    lv_obj_t* label = lv_label_create(target.parent());
    if (label == nullptr) {
        return Status::not_ready;
    }
    lv_label_set_text_fmt(label, "%.*s", static_cast<int>(command.length), command.text);
    lv_obj_set_pos(label, to_lv_coord(command.area.x), to_lv_coord(command.area.y));
    lv_obj_set_size(label, to_lv_coord(command.area.w), to_lv_coord(command.area.h));
    lv_obj_set_style_text_color(label, to_lv_color(command.style.color), LV_PART_MAIN);
    lv_obj_set_style_text_opa(label, to_lv_opa(command.style.color.a), LV_PART_MAIN);
    lv_label_set_long_mode(label, command.style.wrap ? LV_LABEL_LONG_WRAP : LV_LABEL_LONG_CLIP);
    return Status::ok;
}

Status LvglRenderer::draw_line(const LineCommand& command, LvglRenderTarget& target)
{
    lv_point_precise_t* points = target.allocate_line_points();
    if (points == nullptr) {
        return Status::overflow;
    }
    points[0].x = command.start.x;
    points[0].y = command.start.y;
    points[1].x = command.end.x;
    points[1].y = command.end.y;

    lv_obj_t* line = lv_line_create(target.parent());
    if (line == nullptr) {
        return Status::not_ready;
    }
    lv_line_set_points(line, points, 2U);
    lv_obj_set_style_line_color(line, to_lv_color(command.stroke.color), LV_PART_MAIN);
    lv_obj_set_style_line_opa(line, to_lv_opa(command.stroke.color.a), LV_PART_MAIN);
    lv_obj_set_style_line_width(line, to_lv_coord(command.stroke.width), LV_PART_MAIN);
    return Status::ok;
}

Status LvglRenderer::draw_rect(const RectCommand& command, LvglRenderTarget& target)
{
    lv_obj_t* obj = lv_obj_create(target.parent());
    if (obj == nullptr) {
        return Status::not_ready;
    }
    lv_obj_remove_style_all(obj);
    lv_obj_set_pos(obj, to_lv_coord(command.rect.x), to_lv_coord(command.rect.y));
    lv_obj_set_size(obj, to_lv_coord(command.rect.w), to_lv_coord(command.rect.h));
    lv_obj_set_style_radius(obj, to_lv_coord(command.radius), LV_PART_MAIN);
    if ((command.mode == RectMode::fill) || (command.mode == RectMode::fill_stroke)) {
        lv_obj_set_style_bg_color(obj, to_lv_color(command.fill.color), LV_PART_MAIN);
        lv_obj_set_style_bg_opa(obj, to_lv_opa(command.fill.color.a), LV_PART_MAIN);
    }
    if ((command.mode == RectMode::stroke) || (command.mode == RectMode::fill_stroke)) {
        lv_obj_set_style_border_color(obj, to_lv_color(command.stroke.color), LV_PART_MAIN);
        lv_obj_set_style_border_opa(obj, to_lv_opa(command.stroke.color.a), LV_PART_MAIN);
        lv_obj_set_style_border_width(obj, to_lv_coord(command.stroke.width), LV_PART_MAIN);
    }
    return Status::ok;
}

Status LvglRenderer::draw_circle(const CircleCommand& command, LvglRenderTarget& target)
{
    RectCommand rect{};
    rect.rect = Rect{
        .x = command.center.x - command.radius,
        .y = command.center.y - command.radius,
        .w = command.radius * 2.0F,
        .h = command.radius * 2.0F,
    };
    rect.mode = command.mode;
    rect.fill = command.fill;
    rect.stroke = command.stroke;
    rect.radius = command.radius;
    return draw_rect(rect, target);
}

Status LvglRenderer::draw_bitmap(const BitmapCommand& command, LvglRenderTarget& target)
{
    if ((command.bitmap.format != AssetFormat::raw) || (command.bitmap.data == nullptr)) {
        return Status::not_supported;
    }
    lv_obj_t* image = lv_image_create(target.parent());
    if (image == nullptr) {
        return Status::not_ready;
    }
    lv_image_set_src(image, command.bitmap.data);
    lv_obj_set_pos(image, to_lv_coord(command.area.x), to_lv_coord(command.area.y));
    lv_obj_set_size(image, to_lv_coord(command.area.w), to_lv_coord(command.area.h));
    return Status::ok;
}

}  // namespace algorithm::graphics

#endif  // ALGORITHM_GRAPHICS_ENABLE_LVGL
