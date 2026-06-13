#ifndef ALGORITHM_GRAPHICS_U8G2_RENDERER_HPP_
#define ALGORITHM_GRAPHICS_U8G2_RENDERER_HPP_

#include "graphics_renderer.hpp"

#if defined(ALGORITHM_GRAPHICS_ENABLE_U8G2)
#include "u8g2.h"

namespace algorithm::graphics {

struct U8g2TargetConfig {
    u8g2_t* handle = nullptr;
    std::uint16_t width = 0U;
    std::uint16_t height = 0U;
    const std::uint8_t* font = nullptr;
    bool send_buffer_after_render = true;
};

class U8g2RenderTarget : public RenderTarget {
public:
    explicit U8g2RenderTarget(const U8g2TargetConfig& config);

    std::uint16_t width() const override;
    std::uint16_t height() const override;
    PixelFormat pixel_format() const override;
    RenderCaps caps() const override;
    TargetKind kind() const override;
    Status present() override;

    u8g2_t* handle() const;
    const std::uint8_t* font() const;

private:
    U8g2TargetConfig config_;
};

class U8g2Renderer : public Renderer {
public:
    using Renderer::render;

    RenderCaps caps() const override;
    Status render(const DrawListView& list, RenderTarget& target) override;

private:
    Status execute(const Command& command, U8g2RenderTarget& target);
    Status draw_text(const TextCommand& command, U8g2RenderTarget& target);
};

}  // namespace algorithm::graphics
#endif  // ALGORITHM_GRAPHICS_ENABLE_U8G2

#endif  // ALGORITHM_GRAPHICS_U8G2_RENDERER_HPP_
