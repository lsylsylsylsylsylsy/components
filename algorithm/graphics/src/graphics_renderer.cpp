#include "graphics_renderer.hpp"

namespace algorithm::graphics {

TargetKind RenderTarget::kind() const
{
    return TargetKind::generic;
}

Status RenderTarget::set_pixel(std::uint16_t x, std::uint16_t y, Color color)
{
    (void)x;
    (void)y;
    (void)color;
    return Status::not_supported;
}

Status RenderTarget::draw_text(const TextCommand& command)
{
    (void)command;
    return Status::not_supported;
}

Status RenderTarget::draw_bitmap(const BitmapCommand& command)
{
    (void)command;
    return Status::not_supported;
}

Status RenderTarget::present()
{
    return Status::ok;
}

Status Renderer::render(const LayerStackView& stack, RenderTarget& target)
{
    const Status status = validate_layer_stack(stack, caps());
    if (status != Status::ok) {
        return status;
    }

    for (std::size_t i = 0U; i < stack.count; ++i) {
        const LayerView& layer = stack.layers[i];
        if (!layer.config.visible) {
            continue;
        }
        if (layer.config.mode != LayerMode::direct) {
            return Status::not_supported;
        }
        const Status layer_status = render(layer.draw_list, target);
        if (layer_status != Status::ok) {
            return layer_status;
        }
    }

    return Status::ok;
}

Status validate_draw_list(const DrawListView& list, const RenderCaps& caps)
{
    if ((list.commands == nullptr) && (list.count > 0U)) {
        return Status::invalid_argument;
    }

    for (std::size_t i = 0U; i < list.count; ++i) {
        const Command& command = list.commands[i];
        if (!is_valid(command)) {
            return Status::invalid_argument;
        }
        if (!supports(caps, required_caps(command))) {
            return Status::not_supported;
        }
    }

    return Status::ok;
}

}  // namespace algorithm::graphics
