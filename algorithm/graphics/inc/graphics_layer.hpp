#ifndef ALGORITHM_GRAPHICS_LAYER_HPP_
#define ALGORITHM_GRAPHICS_LAYER_HPP_

#include "graphics_draw_list.hpp"

#include <cstddef>
#include <cstdint>

namespace algorithm::graphics {

struct OffscreenLayerConfig {
    void* buffer = nullptr;
    std::uint16_t width = 0U;
    std::uint16_t height = 0U;
    PixelFormat pixel_format = PixelFormat::unknown;
    std::size_t stride_bytes = 0U;
};

struct NativeLayerConfig {
    void* handle = nullptr;
    std::uint32_t backend_id = 0U;
};

struct LayerConfig {
    std::uint16_t id = 0U;
    std::int16_t z_order = 0;
    LayerMode mode = LayerMode::direct;
    bool visible = true;
    float opacity = 1.0F;
    BlendMode blend = BlendMode::src_over;
    bool clip_enabled = false;
    Rect clip{};
    OffscreenLayerConfig offscreen{};
    NativeLayerConfig native{};
};

struct LayerView {
    LayerConfig config{};
    DrawListView draw_list{};
    Rect dirty_area{};
};

struct LayerStackView {
    const LayerView* layers = nullptr;
    std::size_t count = 0U;
};

bool is_valid(const LayerConfig& config);
bool is_supported(LayerMode mode, const RenderCaps& caps);
Status validate_layer_stack(const LayerStackView& stack, const RenderCaps& caps);

template <std::size_t MaxCommands>
class FixedLayer {
public:
    FixedLayer() = default;
    explicit FixedLayer(const LayerConfig& config) : config_(config) {}

    LayerConfig& config()
    {
        return config_;
    }

    const LayerConfig& config() const
    {
        return config_;
    }

    FixedDrawList<MaxCommands>& draw_list()
    {
        return draw_list_;
    }

    const FixedDrawList<MaxCommands>& draw_list() const
    {
        return draw_list_;
    }

    Rect& dirty_area()
    {
        return dirty_area_;
    }

    const Rect& dirty_area() const
    {
        return dirty_area_;
    }

    void clear()
    {
        draw_list_.clear();
        dirty_area_ = Rect{};
    }

    LayerView view() const
    {
        return LayerView{.config = config_, .draw_list = draw_list_.view(), .dirty_area = dirty_area_};
    }

private:
    LayerConfig config_{};
    FixedDrawList<MaxCommands> draw_list_{};
    Rect dirty_area_{};
};

template <std::size_t MaxLayers, std::size_t MaxCommandsPerLayer>
class FixedLayerStack {
public:
    Status add_layer(const LayerConfig& config, std::size_t* index = nullptr)
    {
        if (!is_valid(config)) {
            return Status::invalid_argument;
        }
        if (count_ >= MaxLayers) {
            return Status::overflow;
        }
        layers_[count_] = FixedLayer<MaxCommandsPerLayer>(config);
        if (index != nullptr) {
            *index = count_;
        }
        ++count_;
        sort_by_z_order();
        return Status::ok;
    }

    FixedLayer<MaxCommandsPerLayer>* layer_at(std::size_t index)
    {
        if (index >= count_) {
            return nullptr;
        }
        return &layers_[index];
    }

    const FixedLayer<MaxCommandsPerLayer>* layer_at(std::size_t index) const
    {
        if (index >= count_) {
            return nullptr;
        }
        return &layers_[index];
    }

    FixedLayer<MaxCommandsPerLayer>* find_layer(std::uint16_t id)
    {
        for (std::size_t i = 0U; i < count_; ++i) {
            if (layers_[i].config().id == id) {
                return &layers_[i];
            }
        }
        return nullptr;
    }

    const FixedLayer<MaxCommandsPerLayer>* find_layer(std::uint16_t id) const
    {
        for (std::size_t i = 0U; i < count_; ++i) {
            if (layers_[i].config().id == id) {
                return &layers_[i];
            }
        }
        return nullptr;
    }

    void clear()
    {
        count_ = 0U;
    }

    std::size_t size() const
    {
        return count_;
    }

    constexpr std::size_t capacity() const
    {
        return MaxLayers;
    }

    void sort_by_z_order()
    {
        for (std::size_t i = 1U; i < count_; ++i) {
            FixedLayer<MaxCommandsPerLayer> current = layers_[i];
            std::size_t j = i;
            while ((j > 0U) && (layers_[j - 1U].config().z_order > current.config().z_order)) {
                layers_[j] = layers_[j - 1U];
                --j;
            }
            layers_[j] = current;
        }
    }

    LayerStackView view() const
    {
        for (std::size_t i = 0U; i < count_; ++i) {
            view_cache_[i] = layers_[i].view();
        }
        return LayerStackView{.layers = view_cache_, .count = count_};
    }

private:
    FixedLayer<MaxCommandsPerLayer> layers_[MaxLayers]{};
    mutable LayerView view_cache_[MaxLayers]{};
    std::size_t count_ = 0U;
};

}  // namespace algorithm::graphics

#endif  // ALGORITHM_GRAPHICS_LAYER_HPP_
