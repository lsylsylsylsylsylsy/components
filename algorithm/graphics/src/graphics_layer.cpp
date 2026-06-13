#include "graphics_layer.hpp"

namespace algorithm::graphics {

bool is_valid(const LayerConfig& config)
{
    if ((config.opacity < 0.0F) || (config.opacity > 1.0F)) {
        return false;
    }
    if (config.clip_enabled && is_empty(config.clip)) {
        return false;
    }
    if (config.mode == LayerMode::offscreen) {
        return (config.offscreen.buffer != nullptr) &&
               (config.offscreen.width > 0U) &&
               (config.offscreen.height > 0U) &&
               (config.offscreen.pixel_format != PixelFormat::unknown);
    }
    if (config.mode == LayerMode::native) {
        return config.native.handle != nullptr;
    }
    return true;
}

bool is_supported(LayerMode mode, const RenderCaps& caps)
{
    switch (mode) {
    case LayerMode::direct:
        return caps.layer_direct;
    case LayerMode::offscreen:
        return caps.layer_offscreen;
    case LayerMode::native:
        return caps.layer_native;
    default:
        return false;
    }
}

Status validate_layer_stack(const LayerStackView& stack, const RenderCaps& caps)
{
    if ((stack.layers == nullptr) && (stack.count > 0U)) {
        return Status::invalid_argument;
    }

    for (std::size_t i = 0U; i < stack.count; ++i) {
        const LayerView& layer = stack.layers[i];
        if (!is_valid(layer.config)) {
            return Status::invalid_argument;
        }
        if (!layer.config.visible) {
            continue;
        }
        if (!is_supported(layer.config.mode, caps)) {
            return Status::not_supported;
        }
        const Status status = validate_draw_list(layer.draw_list, caps);
        if (status != Status::ok) {
            return status;
        }
    }

    return Status::ok;
}

}  // namespace algorithm::graphics
