#include "graphics_basic_renderer.hpp"

#include <cmath>

namespace algorithm::graphics {

namespace {

int to_int(float value)
{
    return static_cast<int>((value >= 0.0F) ? (value + 0.5F) : (value - 0.5F));
}

Color apply_opacity(Color color, float opacity)
{
    if (opacity >= 1.0F) {
        return color;
    }
    if (opacity <= 0.0F) {
        color.a = 0U;
        return color;
    }
    color.a = static_cast<std::uint8_t>(static_cast<float>(color.a) * opacity);
    return color;
}

std::uint8_t luminance(Color color)
{
    return static_cast<std::uint8_t>((static_cast<std::uint16_t>(color.r) * 30U +
                                      static_cast<std::uint16_t>(color.g) * 59U +
                                      static_cast<std::uint16_t>(color.b) * 11U) /
                                     100U);
}

bool glyph_row(char ch, std::uint8_t row, std::uint8_t& bits)
{
    bits = 0U;
    if ((ch >= 'a') && (ch <= 'z')) {
        ch = static_cast<char>(ch - 'a' + 'A');
    }

    switch (ch) {
    case '0': {
        static constexpr std::uint8_t rows[] = {0x0EU, 0x11U, 0x13U, 0x15U, 0x19U, 0x11U, 0x0EU};
        bits = rows[row];
        return true;
    }
    case '1': {
        static constexpr std::uint8_t rows[] = {0x04U, 0x0CU, 0x04U, 0x04U, 0x04U, 0x04U, 0x0EU};
        bits = rows[row];
        return true;
    }
    case '2': {
        static constexpr std::uint8_t rows[] = {0x0EU, 0x11U, 0x01U, 0x02U, 0x04U, 0x08U, 0x1FU};
        bits = rows[row];
        return true;
    }
    case '3': {
        static constexpr std::uint8_t rows[] = {0x1EU, 0x01U, 0x01U, 0x0EU, 0x01U, 0x01U, 0x1EU};
        bits = rows[row];
        return true;
    }
    case '4': {
        static constexpr std::uint8_t rows[] = {0x02U, 0x06U, 0x0AU, 0x12U, 0x1FU, 0x02U, 0x02U};
        bits = rows[row];
        return true;
    }
    case '5': {
        static constexpr std::uint8_t rows[] = {0x1FU, 0x10U, 0x10U, 0x1EU, 0x01U, 0x01U, 0x1EU};
        bits = rows[row];
        return true;
    }
    case '6': {
        static constexpr std::uint8_t rows[] = {0x06U, 0x08U, 0x10U, 0x1EU, 0x11U, 0x11U, 0x0EU};
        bits = rows[row];
        return true;
    }
    case '7': {
        static constexpr std::uint8_t rows[] = {0x1FU, 0x01U, 0x02U, 0x04U, 0x08U, 0x08U, 0x08U};
        bits = rows[row];
        return true;
    }
    case '8': {
        static constexpr std::uint8_t rows[] = {0x0EU, 0x11U, 0x11U, 0x0EU, 0x11U, 0x11U, 0x0EU};
        bits = rows[row];
        return true;
    }
    case '9': {
        static constexpr std::uint8_t rows[] = {0x0EU, 0x11U, 0x11U, 0x0FU, 0x01U, 0x02U, 0x0CU};
        bits = rows[row];
        return true;
    }
    case 'A': {
        static constexpr std::uint8_t rows[] = {0x0EU, 0x11U, 0x11U, 0x1FU, 0x11U, 0x11U, 0x11U};
        bits = rows[row];
        return true;
    }
    case 'B': {
        static constexpr std::uint8_t rows[] = {0x1EU, 0x11U, 0x11U, 0x1EU, 0x11U, 0x11U, 0x1EU};
        bits = rows[row];
        return true;
    }
    case 'C': {
        static constexpr std::uint8_t rows[] = {0x0EU, 0x11U, 0x10U, 0x10U, 0x10U, 0x11U, 0x0EU};
        bits = rows[row];
        return true;
    }
    case 'D': {
        static constexpr std::uint8_t rows[] = {0x1EU, 0x11U, 0x11U, 0x11U, 0x11U, 0x11U, 0x1EU};
        bits = rows[row];
        return true;
    }
    case 'E': {
        static constexpr std::uint8_t rows[] = {0x1FU, 0x10U, 0x10U, 0x1EU, 0x10U, 0x10U, 0x1FU};
        bits = rows[row];
        return true;
    }
    case 'F': {
        static constexpr std::uint8_t rows[] = {0x1FU, 0x10U, 0x10U, 0x1EU, 0x10U, 0x10U, 0x10U};
        bits = rows[row];
        return true;
    }
    case 'G': {
        static constexpr std::uint8_t rows[] = {0x0EU, 0x11U, 0x10U, 0x17U, 0x11U, 0x11U, 0x0FU};
        bits = rows[row];
        return true;
    }
    case 'H': {
        static constexpr std::uint8_t rows[] = {0x11U, 0x11U, 0x11U, 0x1FU, 0x11U, 0x11U, 0x11U};
        bits = rows[row];
        return true;
    }
    case 'I': {
        static constexpr std::uint8_t rows[] = {0x0EU, 0x04U, 0x04U, 0x04U, 0x04U, 0x04U, 0x0EU};
        bits = rows[row];
        return true;
    }
    case 'J': {
        static constexpr std::uint8_t rows[] = {0x07U, 0x02U, 0x02U, 0x02U, 0x12U, 0x12U, 0x0CU};
        bits = rows[row];
        return true;
    }
    case 'K': {
        static constexpr std::uint8_t rows[] = {0x11U, 0x12U, 0x14U, 0x18U, 0x14U, 0x12U, 0x11U};
        bits = rows[row];
        return true;
    }
    case 'L': {
        static constexpr std::uint8_t rows[] = {0x10U, 0x10U, 0x10U, 0x10U, 0x10U, 0x10U, 0x1FU};
        bits = rows[row];
        return true;
    }
    case 'M': {
        static constexpr std::uint8_t rows[] = {0x11U, 0x1BU, 0x15U, 0x15U, 0x11U, 0x11U, 0x11U};
        bits = rows[row];
        return true;
    }
    case 'N': {
        static constexpr std::uint8_t rows[] = {0x11U, 0x19U, 0x15U, 0x13U, 0x11U, 0x11U, 0x11U};
        bits = rows[row];
        return true;
    }
    case 'O': {
        static constexpr std::uint8_t rows[] = {0x0EU, 0x11U, 0x11U, 0x11U, 0x11U, 0x11U, 0x0EU};
        bits = rows[row];
        return true;
    }
    case 'P': {
        static constexpr std::uint8_t rows[] = {0x1EU, 0x11U, 0x11U, 0x1EU, 0x10U, 0x10U, 0x10U};
        bits = rows[row];
        return true;
    }
    case 'Q': {
        static constexpr std::uint8_t rows[] = {0x0EU, 0x11U, 0x11U, 0x11U, 0x15U, 0x12U, 0x0DU};
        bits = rows[row];
        return true;
    }
    case 'R': {
        static constexpr std::uint8_t rows[] = {0x1EU, 0x11U, 0x11U, 0x1EU, 0x14U, 0x12U, 0x11U};
        bits = rows[row];
        return true;
    }
    case 'S': {
        static constexpr std::uint8_t rows[] = {0x0FU, 0x10U, 0x10U, 0x0EU, 0x01U, 0x01U, 0x1EU};
        bits = rows[row];
        return true;
    }
    case 'T': {
        static constexpr std::uint8_t rows[] = {0x1FU, 0x04U, 0x04U, 0x04U, 0x04U, 0x04U, 0x04U};
        bits = rows[row];
        return true;
    }
    case 'U': {
        static constexpr std::uint8_t rows[] = {0x11U, 0x11U, 0x11U, 0x11U, 0x11U, 0x11U, 0x0EU};
        bits = rows[row];
        return true;
    }
    case 'V': {
        static constexpr std::uint8_t rows[] = {0x11U, 0x11U, 0x11U, 0x11U, 0x11U, 0x0AU, 0x04U};
        bits = rows[row];
        return true;
    }
    case 'W': {
        static constexpr std::uint8_t rows[] = {0x11U, 0x11U, 0x11U, 0x15U, 0x15U, 0x15U, 0x0AU};
        bits = rows[row];
        return true;
    }
    case 'X': {
        static constexpr std::uint8_t rows[] = {0x11U, 0x11U, 0x0AU, 0x04U, 0x0AU, 0x11U, 0x11U};
        bits = rows[row];
        return true;
    }
    case 'Y': {
        static constexpr std::uint8_t rows[] = {0x11U, 0x11U, 0x0AU, 0x04U, 0x04U, 0x04U, 0x04U};
        bits = rows[row];
        return true;
    }
    case 'Z': {
        static constexpr std::uint8_t rows[] = {0x1FU, 0x01U, 0x02U, 0x04U, 0x08U, 0x10U, 0x1FU};
        bits = rows[row];
        return true;
    }
    case '-': {
        static constexpr std::uint8_t rows[] = {0x00U, 0x00U, 0x00U, 0x1FU, 0x00U, 0x00U, 0x00U};
        bits = rows[row];
        return true;
    }
    case ':': {
        static constexpr std::uint8_t rows[] = {0x00U, 0x04U, 0x04U, 0x00U, 0x04U, 0x04U, 0x00U};
        bits = rows[row];
        return true;
    }
    case '.': {
        static constexpr std::uint8_t rows[] = {0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x0CU, 0x0CU};
        bits = rows[row];
        return true;
    }
    case '/': {
        static constexpr std::uint8_t rows[] = {0x01U, 0x02U, 0x02U, 0x04U, 0x08U, 0x08U, 0x10U};
        bits = rows[row];
        return true;
    }
    case '%': {
        static constexpr std::uint8_t rows[] = {0x19U, 0x1AU, 0x02U, 0x04U, 0x08U, 0x0BU, 0x13U};
        bits = rows[row];
        return true;
    }
    case ' ': {
        bits = 0U;
        return true;
    }
    default:
        static constexpr std::uint8_t rows[] = {0x1FU, 0x11U, 0x02U, 0x04U, 0x04U, 0x00U, 0x04U};
        bits = rows[row];
        return true;
    }
}

}  // namespace

FrameBufferTarget::FrameBufferTarget(const FrameBufferConfig& config) : config_(config)
{
    if (config_.stride_bytes == 0U) {
        config_.stride_bytes = static_cast<std::size_t>(config_.width) * bytes_per_pixel();
        if (config_.pixel_format == PixelFormat::mono1) {
            config_.stride_bytes = (static_cast<std::size_t>(config_.width) + 7U) / 8U;
        }
    }
}

std::uint16_t FrameBufferTarget::width() const
{
    return config_.width;
}

std::uint16_t FrameBufferTarget::height() const
{
    return config_.height;
}

PixelFormat FrameBufferTarget::pixel_format() const
{
    return config_.pixel_format;
}

RenderCaps FrameBufferTarget::caps() const
{
    return RenderCaps{
        .level = (config_.pixel_format == PixelFormat::mono1) ? RenderLevel::mono_basic : RenderLevel::color_basic,
        .preferred_pixel_format = config_.pixel_format,
        .color = config_.pixel_format != PixelFormat::mono1,
        .alpha = config_.pixel_format == PixelFormat::argb8888,
        .transform = false,
        .clip = true,
        .bitmap = true,
        .path = false,
        .gradient = false,
        .rich_text = false,
        .svg = false,
        .lottie = false,
    };
}

TargetKind FrameBufferTarget::kind() const
{
    return TargetKind::frame_buffer;
}

Status FrameBufferTarget::set_pixel(std::uint16_t x, std::uint16_t y, Color color)
{
    if (!valid() || (x >= config_.width) || (y >= config_.height)) {
        return Status::invalid_argument;
    }

    std::uint8_t* const base = static_cast<std::uint8_t*>(config_.buffer) + static_cast<std::size_t>(y) * config_.stride_bytes;
    switch (config_.pixel_format) {
    case PixelFormat::mono1: {
        const std::size_t byte_index = static_cast<std::size_t>(x) / 8U;
        const std::uint8_t mask = static_cast<std::uint8_t>(0x80U >> (x & 0x07U));
        if (luminance(color) >= 128U) {
            base[byte_index] |= mask;
        } else {
            base[byte_index] &= static_cast<std::uint8_t>(~mask);
        }
        break;
    }
    case PixelFormat::gray8:
        base[x] = luminance(color);
        break;
    case PixelFormat::rgb565: {
        const std::uint16_t value = static_cast<std::uint16_t>(((color.r & 0xF8U) << 8U) |
                                                              ((color.g & 0xFCU) << 3U) |
                                                              (color.b >> 3U));
        base[static_cast<std::size_t>(x) * 2U] = static_cast<std::uint8_t>(value & 0xFFU);
        base[static_cast<std::size_t>(x) * 2U + 1U] = static_cast<std::uint8_t>(value >> 8U);
        break;
    }
    case PixelFormat::rgb888:
        base[static_cast<std::size_t>(x) * 3U] = color.r;
        base[static_cast<std::size_t>(x) * 3U + 1U] = color.g;
        base[static_cast<std::size_t>(x) * 3U + 2U] = color.b;
        break;
    case PixelFormat::argb8888:
        base[static_cast<std::size_t>(x) * 4U] = color.b;
        base[static_cast<std::size_t>(x) * 4U + 1U] = color.g;
        base[static_cast<std::size_t>(x) * 4U + 2U] = color.r;
        base[static_cast<std::size_t>(x) * 4U + 3U] = color.a;
        break;
    default:
        return Status::not_supported;
    }

    return Status::ok;
}

void* FrameBufferTarget::buffer() const
{
    return config_.buffer;
}

std::size_t FrameBufferTarget::stride_bytes() const
{
    return config_.stride_bytes;
}

bool FrameBufferTarget::valid() const
{
    return (config_.buffer != nullptr) && (config_.width > 0U) && (config_.height > 0U);
}

std::size_t FrameBufferTarget::bytes_per_pixel() const
{
    switch (config_.pixel_format) {
    case PixelFormat::gray8:
        return 1U;
    case PixelFormat::rgb565:
        return 2U;
    case PixelFormat::rgb888:
        return 3U;
    case PixelFormat::argb8888:
        return 4U;
    default:
        return 0U;
    }
}

BasicRenderer::BasicRenderer() : config_{}
{
}

BasicRenderer::BasicRenderer(const BasicRendererConfig& config) : config_(config)
{
}

RenderCaps BasicRenderer::caps() const
{
    return config_.caps;
}

Status BasicRenderer::render(const DrawListView& list, RenderTarget& target)
{
    const Status status = validate_draw_list(list, config_.caps);
    if (status != Status::ok) {
        return status;
    }

    State state{};
    state.clips[0] = Rect{.x = 0.0F, .y = 0.0F, .w = static_cast<float>(target.width()), .h = static_cast<float>(target.height())};
    state.clip_depth = 1U;

    for (std::size_t i = 0U; i < list.count; ++i) {
        const Status command_status = execute(list.commands[i], target, state);
        if (command_status != Status::ok) {
            return command_status;
        }
    }

    return target.present();
}

Status BasicRenderer::render(const LayerStackView& stack, RenderTarget& target)
{
    const Status status = validate_layer_stack(stack, config_.caps);
    if (status != Status::ok) {
        return status;
    }

    State state{};
    state.clips[0] = Rect{.x = 0.0F, .y = 0.0F, .w = static_cast<float>(target.width()), .h = static_cast<float>(target.height())};
    state.clip_depth = 1U;

    for (std::size_t i = 0U; i < stack.count; ++i) {
        const LayerView& layer = stack.layers[i];
        if (!layer.config.visible) {
            continue;
        }
        if (layer.config.mode != LayerMode::direct) {
            return Status::not_supported;
        }

        const float saved_opacity = state.opacity;
        state.opacity *= layer.config.opacity;

        bool pushed_clip = false;
        if (layer.config.clip_enabled) {
            if (state.clip_depth >= kMaxClipDepth) {
                return Status::overflow;
            }
            state.clips[state.clip_depth] = intersection(state.clips[state.clip_depth - 1U], layer.config.clip);
            ++state.clip_depth;
            pushed_clip = true;
        }

        for (std::size_t command_index = 0U; command_index < layer.draw_list.count; ++command_index) {
            const Status command_status = execute(layer.draw_list.commands[command_index], target, state);
            if (command_status != Status::ok) {
                return command_status;
            }
        }

        if (pushed_clip) {
            --state.clip_depth;
        }
        state.opacity = saved_opacity;
    }

    return target.present();
}

Status BasicRenderer::execute(const Command& command, RenderTarget& target, State& state)
{
    switch (command.type) {
    case CommandType::begin_frame:
        return fill_rect(target,
                         state,
                         Rect{.x = 0.0F,
                              .y = 0.0F,
                              .w = static_cast<float>(command.payload.begin_frame.width),
                              .h = static_cast<float>(command.payload.begin_frame.height)},
                         command.payload.begin_frame.background);
    case CommandType::end_frame:
        return Status::ok;
    case CommandType::push_clip:
        if (state.clip_depth >= kMaxClipDepth) {
            return Status::overflow;
        }
        state.clips[state.clip_depth] = intersection(state.clips[state.clip_depth - 1U], command.payload.clip.rect);
        ++state.clip_depth;
        return Status::ok;
    case CommandType::pop_clip:
        if (state.clip_depth <= 1U) {
            return Status::invalid_argument;
        }
        --state.clip_depth;
        return Status::ok;
    case CommandType::set_opacity:
        state.opacity = command.payload.opacity.opacity;
        return Status::ok;
    case CommandType::clear:
        return fill_rect(target,
                         state,
                         Rect{.x = 0.0F, .y = 0.0F, .w = static_cast<float>(target.width()), .h = static_cast<float>(target.height())},
                         command.payload.clear.color);
    case CommandType::draw_line:
        return draw_line(target, state, command.payload.line.start, command.payload.line.end, command.payload.line.stroke.color);
    case CommandType::draw_point:
        return put_pixel(target, state, to_int(command.payload.point.point.x), to_int(command.payload.point.point.y), command.payload.point.color);
    case CommandType::draw_polyline:
        return draw_polyline(target, state, command.payload.polyline);
    case CommandType::draw_cubic_bezier:
        return draw_cubic_bezier(target, state, command.payload.cubic_bezier);
    case CommandType::draw_rect:
        if ((command.payload.rect.mode == RectMode::fill) || (command.payload.rect.mode == RectMode::fill_stroke)) {
            const Status status = fill_rect(target, state, command.payload.rect.rect, command.payload.rect.fill.color);
            if (status != Status::ok) {
                return status;
            }
        }
        if ((command.payload.rect.mode == RectMode::stroke) || (command.payload.rect.mode == RectMode::fill_stroke)) {
            return stroke_rect(target,
                               state,
                               command.payload.rect.rect,
                               command.payload.rect.stroke.color,
                               command.payload.rect.stroke.width);
        }
        return Status::ok;
    case CommandType::draw_circle:
        return draw_circle(target,
                           state,
                           command.payload.circle.center,
                           command.payload.circle.radius,
                           (command.payload.circle.mode == RectMode::fill) ? command.payload.circle.fill.color : command.payload.circle.stroke.color,
                           command.payload.circle.mode == RectMode::fill);
    case CommandType::draw_ellipse:
        return draw_ellipse(target, state, command.payload.ellipse);
    case CommandType::draw_arc:
        return draw_arc(target, state, command.payload.arc);
    case CommandType::draw_triangle:
        return draw_triangle(target, state, command.payload.triangle);
    case CommandType::draw_polygon:
        return draw_polygon(target, state, command.payload.polygon);
    case CommandType::draw_progress_bar:
        return draw_progress_bar(target, state, command.payload.progress_bar);
    case CommandType::draw_text:
        return draw_text(target, state, command.payload.text);
    case CommandType::draw_bitmap:
        return draw_bitmap(target, state, command.payload.bitmap);
    case CommandType::nop:
        return Status::ok;
    default:
        return Status::not_supported;
    }
}

Status BasicRenderer::put_pixel(RenderTarget& target, State& state, int x, int y, Color color) const
{
    if ((x < 0) || (y < 0) || (x >= target.width()) || (y >= target.height()) || !in_clip(state, x, y)) {
        return Status::ok;
    }
    return target.set_pixel(static_cast<std::uint16_t>(x), static_cast<std::uint16_t>(y), apply_opacity(color, state.opacity));
}

Status BasicRenderer::fill_rect(RenderTarget& target, State& state, const Rect& rect, Color color) const
{
    const int x0 = to_int(rect.x);
    const int y0 = to_int(rect.y);
    const int x1 = to_int(rect.x + rect.w);
    const int y1 = to_int(rect.y + rect.h);
    for (int y = y0; y < y1; ++y) {
        for (int x = x0; x < x1; ++x) {
            const Status status = put_pixel(target, state, x, y, color);
            if (status != Status::ok) {
                return status;
            }
        }
    }
    return Status::ok;
}

Status BasicRenderer::stroke_rect(RenderTarget& target, State& state, const Rect& rect, Color color, float width) const
{
    const int line_width = (width <= 1.0F) ? 1 : to_int(width);
    for (int i = 0; i < line_width; ++i) {
        const int x0 = to_int(rect.x) + i;
        const int y0 = to_int(rect.y) + i;
        const int x1 = to_int(rect.x + rect.w) - 1 - i;
        const int y1 = to_int(rect.y + rect.h) - 1 - i;
        Status status = draw_line(target, state, Point{static_cast<float>(x0), static_cast<float>(y0)}, Point{static_cast<float>(x1), static_cast<float>(y0)}, color);
        if (status != Status::ok) {
            return status;
        }
        status = draw_line(target, state, Point{static_cast<float>(x1), static_cast<float>(y0)}, Point{static_cast<float>(x1), static_cast<float>(y1)}, color);
        if (status != Status::ok) {
            return status;
        }
        status = draw_line(target, state, Point{static_cast<float>(x1), static_cast<float>(y1)}, Point{static_cast<float>(x0), static_cast<float>(y1)}, color);
        if (status != Status::ok) {
            return status;
        }
        status = draw_line(target, state, Point{static_cast<float>(x0), static_cast<float>(y1)}, Point{static_cast<float>(x0), static_cast<float>(y0)}, color);
        if (status != Status::ok) {
            return status;
        }
    }
    return Status::ok;
}

Status BasicRenderer::draw_line(RenderTarget& target, State& state, Point start, Point end, Color color) const
{
    int x0 = to_int(start.x);
    int y0 = to_int(start.y);
    const int x1 = to_int(end.x);
    const int y1 = to_int(end.y);
    const int dx = (x0 < x1) ? (x1 - x0) : (x0 - x1);
    const int sx = (x0 < x1) ? 1 : -1;
    const int dy = (y0 < y1) ? (y0 - y1) : (y1 - y0);
    const int sy = (y0 < y1) ? 1 : -1;
    int error = dx + dy;

    while (true) {
        const Status status = put_pixel(target, state, x0, y0, color);
        if (status != Status::ok) {
            return status;
        }
        if ((x0 == x1) && (y0 == y1)) {
            break;
        }
        const int error2 = 2 * error;
        if (error2 >= dy) {
            error += dy;
            x0 += sx;
        }
        if (error2 <= dx) {
            error += dx;
            y0 += sy;
        }
    }
    return Status::ok;
}

Status BasicRenderer::draw_polyline(RenderTarget& target, State& state, const PolylineCommand& command) const
{
    for (std::size_t i = 1U; i < command.count; ++i) {
        const Status status = draw_line(target, state, command.points[i - 1U], command.points[i], command.stroke.color);
        if (status != Status::ok) {
            return status;
        }
    }
    if (command.closed && (command.count > 2U)) {
        return draw_line(target, state, command.points[command.count - 1U], command.points[0], command.stroke.color);
    }
    return Status::ok;
}

Status BasicRenderer::draw_cubic_bezier(RenderTarget& target, State& state, const CubicBezierCommand& command) const
{
    Point previous = command.p0;
    const std::uint8_t segments = (command.segments == 0U) ? 1U : command.segments;
    for (std::uint8_t i = 1U; i <= segments; ++i) {
        const float t = static_cast<float>(i) / static_cast<float>(segments);
        const Point current = cubic_point(command, t);
        const Status status = draw_line(target, state, previous, current, command.stroke.color);
        if (status != Status::ok) {
            return status;
        }
        previous = current;
    }
    return Status::ok;
}

Status BasicRenderer::draw_circle(RenderTarget& target, State& state, Point center, float radius, Color color, bool fill) const
{
    const int cx = to_int(center.x);
    const int cy = to_int(center.y);
    int x = to_int(radius);
    int y = 0;
    int error = 0;

    while (x >= y) {
        if (fill) {
            for (int px = cx - x; px <= cx + x; ++px) {
                (void)put_pixel(target, state, px, cy + y, color);
                (void)put_pixel(target, state, px, cy - y, color);
            }
            for (int px = cx - y; px <= cx + y; ++px) {
                (void)put_pixel(target, state, px, cy + x, color);
                (void)put_pixel(target, state, px, cy - x, color);
            }
        } else {
            (void)put_pixel(target, state, cx + x, cy + y, color);
            (void)put_pixel(target, state, cx + y, cy + x, color);
            (void)put_pixel(target, state, cx - y, cy + x, color);
            (void)put_pixel(target, state, cx - x, cy + y, color);
            (void)put_pixel(target, state, cx - x, cy - y, color);
            (void)put_pixel(target, state, cx - y, cy - x, color);
            (void)put_pixel(target, state, cx + y, cy - x, color);
            (void)put_pixel(target, state, cx + x, cy - y, color);
        }

        ++y;
        if (error <= 0) {
            error += 2 * y + 1;
        }
        if (error > 0) {
            --x;
            error -= 2 * x + 1;
        }
    }
    return Status::ok;
}

Status BasicRenderer::draw_ellipse(RenderTarget& target, State& state, const EllipseCommand& command) const
{
    const float cx = command.bounds.x + command.bounds.w * 0.5F;
    const float cy = command.bounds.y + command.bounds.h * 0.5F;
    const float rx = command.bounds.w * 0.5F;
    const float ry = command.bounds.h * 0.5F;
    if ((rx <= 0.0F) || (ry <= 0.0F)) {
        return Status::invalid_argument;
    }

    const int y0 = to_int(cy - ry);
    const int y1 = to_int(cy + ry);
    if (command.mode == RectMode::fill) {
        for (int y = y0; y <= y1; ++y) {
            const float dy = (static_cast<float>(y) - cy) / ry;
            const float inside = 1.0F - dy * dy;
            if (inside < 0.0F) {
                continue;
            }
            const int dx = to_int(rx * std::sqrt(inside));
            for (int x = to_int(cx) - dx; x <= to_int(cx) + dx; ++x) {
                const Status status = put_pixel(target, state, x, y, command.fill.color);
                if (status != Status::ok) {
                    return status;
                }
            }
        }
        return Status::ok;
    }

    Point previous{cx + rx, cy};
    constexpr int kSegments = 72;
    for (int i = 1; i <= kSegments; ++i) {
        const float angle = static_cast<float>(i) * 6.28318530718F / static_cast<float>(kSegments);
        Point current{cx + std::cos(angle) * rx, cy + std::sin(angle) * ry};
        const Status status = draw_line(target, state, previous, current, command.stroke.color);
        if (status != Status::ok) {
            return status;
        }
        previous = current;
    }
    return Status::ok;
}

Status BasicRenderer::draw_arc(RenderTarget& target, State& state, const ArcCommand& command) const
{
    const int segments = to_int((command.sweep_deg < 0.0F ? -command.sweep_deg : command.sweep_deg) / 6.0F) + 1;
    const float start_rad = command.start_deg * 0.01745329252F;
    const float sweep_rad = command.sweep_deg * 0.01745329252F;
    Point previous{
        command.center.x + std::cos(start_rad) * command.radius,
        command.center.y + std::sin(start_rad) * command.radius,
    };
    for (int i = 1; i <= segments; ++i) {
        const float t = static_cast<float>(i) / static_cast<float>(segments);
        const float angle = start_rad + sweep_rad * t;
        Point current{
            command.center.x + std::cos(angle) * command.radius,
            command.center.y + std::sin(angle) * command.radius,
        };
        const Status status = draw_line(target, state, previous, current, command.stroke.color);
        if (status != Status::ok) {
            return status;
        }
        previous = current;
    }
    return Status::ok;
}

Status BasicRenderer::draw_triangle(RenderTarget& target, State& state, const TriangleCommand& command) const
{
    const Point points[] = {command.p0, command.p1, command.p2};
    PolygonCommand polygon{
        .points = points,
        .count = 3U,
        .mode = command.mode,
        .fill = command.fill,
        .stroke = command.stroke,
    };
    return draw_polygon(target, state, polygon);
}

Status BasicRenderer::draw_polygon(RenderTarget& target, State& state, const PolygonCommand& command) const
{
    if ((command.mode == RectMode::fill) || (command.mode == RectMode::fill_stroke)) {
        int min_y = to_int(command.points[0].y);
        int max_y = min_y;
        for (std::size_t i = 1U; i < command.count; ++i) {
            const int y = to_int(command.points[i].y);
            if (y < min_y) {
                min_y = y;
            }
            if (y > max_y) {
                max_y = y;
            }
        }

        for (int y = min_y; y <= max_y; ++y) {
            int nodes[16]{};
            int node_count = 0;
            std::size_t j = command.count - 1U;
            for (std::size_t i = 0U; i < command.count; ++i) {
                const Point pi = command.points[i];
                const Point pj = command.points[j];
                if (((pi.y < static_cast<float>(y)) && (pj.y >= static_cast<float>(y))) ||
                    ((pj.y < static_cast<float>(y)) && (pi.y >= static_cast<float>(y)))) {
                    if (node_count < 16) {
                        nodes[node_count] = to_int(pi.x + (static_cast<float>(y) - pi.y) / (pj.y - pi.y) * (pj.x - pi.x));
                        ++node_count;
                    }
                }
                j = i;
            }
            for (int i = 1; i < node_count; ++i) {
                const int key = nodes[i];
                int k = i - 1;
                while ((k >= 0) && (nodes[k] > key)) {
                    nodes[k + 1] = nodes[k];
                    --k;
                }
                nodes[k + 1] = key;
            }
            for (int i = 0; i + 1 < node_count; i += 2) {
                for (int x = nodes[i]; x <= nodes[i + 1]; ++x) {
                    const Status status = put_pixel(target, state, x, y, command.fill.color);
                    if (status != Status::ok) {
                        return status;
                    }
                }
            }
        }
    }

    if ((command.mode == RectMode::stroke) || (command.mode == RectMode::fill_stroke)) {
        return draw_polyline(target,
                             state,
                             PolylineCommand{.points = command.points, .count = command.count, .stroke = command.stroke, .closed = true});
    }
    return Status::ok;
}

Status BasicRenderer::draw_progress_bar(RenderTarget& target, State& state, const ProgressBarCommand& command) const
{
    const float range = command.max - command.min;
    float ratio = (command.value - command.min) / range;
    if (ratio < 0.0F) {
        ratio = 0.0F;
    }
    if (ratio > 1.0F) {
        ratio = 1.0F;
    }

    Status status = fill_rect(target, state, command.area, command.background);
    if (status != Status::ok) {
        return status;
    }
    Rect fill_area = command.area;
    fill_area.w *= ratio;
    status = fill_rect(target, state, fill_area, command.foreground);
    if (status != Status::ok) {
        return status;
    }
    if (command.border_width > 0.0F) {
        return stroke_rect(target, state, command.area, command.border, command.border_width);
    }
    return Status::ok;
}

Status BasicRenderer::draw_text(RenderTarget& target, State& state, const TextCommand& command) const
{
    const Status target_status = target.draw_text(command);
    if (target_status == Status::ok) {
        return Status::ok;
    }
    if (!config_.use_builtin_ascii_font) {
        return target_status;
    }
    return draw_builtin_ascii(target, state, command);
}

Status BasicRenderer::draw_builtin_ascii(RenderTarget& target, State& state, const TextCommand& command) const
{
    const std::uint8_t scale = (config_.font_scale == 0U) ? 1U : config_.font_scale;
    int cursor_x = to_int(command.area.x);
    int cursor_y = to_int(command.area.y);
    const int origin_x = cursor_x;
    const int max_x = to_int(command.area.x + command.area.w);
    const int max_y = to_int(command.area.y + command.area.h);
    const int glyph_w = 6 * scale;
    const int glyph_h = 8 * scale;

    for (std::size_t i = 0U; i < command.length; ++i) {
        const char ch = command.text[i];
        if ((ch == '\n') || (command.style.wrap && ((cursor_x + glyph_w) > max_x))) {
            cursor_x = origin_x;
            cursor_y += glyph_h;
            if (ch == '\n') {
                continue;
            }
        }
        if ((cursor_y + glyph_h) > max_y) {
            break;
        }

        for (std::uint8_t row = 0U; row < 7U; ++row) {
            std::uint8_t bits = 0U;
            (void)glyph_row(ch, row, bits);
            for (std::uint8_t col = 0U; col < 5U; ++col) {
                if ((bits & (0x10U >> col)) == 0U) {
                    continue;
                }
                for (std::uint8_t sy = 0U; sy < scale; ++sy) {
                    for (std::uint8_t sx = 0U; sx < scale; ++sx) {
                        const Status status = put_pixel(target,
                                                        state,
                                                        cursor_x + static_cast<int>(col * scale + sx),
                                                        cursor_y + static_cast<int>(row * scale + sy),
                                                        command.style.color);
                        if (status != Status::ok) {
                            return status;
                        }
                    }
                }
            }
        }

        cursor_x += glyph_w;
    }

    return Status::ok;
}

Status BasicRenderer::draw_bitmap(RenderTarget& target, State& state, const BitmapCommand& command) const
{
    const Status target_status = target.draw_bitmap(command);
    if (target_status == Status::ok) {
        return Status::ok;
    }

    const int x0 = to_int(command.area.x);
    const int y0 = to_int(command.area.y);
    const int width = to_int(command.area.w);
    const int height = to_int(command.area.h);
    if ((width <= 0) || (height <= 0)) {
        return Status::invalid_argument;
    }

    for (int y = 0; y < height; ++y) {
        const std::uint16_t source_y = static_cast<std::uint16_t>((static_cast<std::uint32_t>(y) * command.source_height) /
                                                                  static_cast<std::uint32_t>(height));
        for (int x = 0; x < width; ++x) {
            const std::uint16_t source_x = static_cast<std::uint16_t>((static_cast<std::uint32_t>(x) * command.source_width) /
                                                                      static_cast<std::uint32_t>(width));
            const Status status = put_pixel(target, state, x0 + x, y0 + y, read_bitmap_pixel(command, source_x, source_y));
            if (status != Status::ok) {
                return status;
            }
        }
    }
    return Status::ok;
}

Color BasicRenderer::read_bitmap_pixel(const BitmapCommand& command, std::uint16_t x, std::uint16_t y) const
{
    const std::uint8_t* data = static_cast<const std::uint8_t*>(command.bitmap.data);
    switch (command.pixel_format) {
    case PixelFormat::mono1: {
        const std::size_t stride = (static_cast<std::size_t>(command.source_width) + 7U) / 8U;
        const std::uint8_t byte = data[static_cast<std::size_t>(y) * stride + static_cast<std::size_t>(x) / 8U];
        return ((byte & (0x80U >> (x & 0x07U))) != 0U) ? Color::white() : Color::black();
    }
    case PixelFormat::gray8: {
        const std::uint8_t gray = data[static_cast<std::size_t>(y) * command.source_width + x];
        return Color::rgb(gray, gray, gray);
    }
    case PixelFormat::rgb565: {
        const std::size_t offset = (static_cast<std::size_t>(y) * command.source_width + x) * 2U;
        const std::uint16_t value = static_cast<std::uint16_t>(data[offset] | (static_cast<std::uint16_t>(data[offset + 1U]) << 8U));
        return Color::rgb(static_cast<std::uint8_t>(((value >> 11U) & 0x1FU) << 3U),
                          static_cast<std::uint8_t>(((value >> 5U) & 0x3FU) << 2U),
                          static_cast<std::uint8_t>((value & 0x1FU) << 3U));
    }
    case PixelFormat::rgb888: {
        const std::size_t offset = (static_cast<std::size_t>(y) * command.source_width + x) * 3U;
        return Color::rgb(data[offset], data[offset + 1U], data[offset + 2U]);
    }
    case PixelFormat::argb8888: {
        const std::size_t offset = (static_cast<std::size_t>(y) * command.source_width + x) * 4U;
        return Color::rgba(data[offset + 2U], data[offset + 1U], data[offset], data[offset + 3U]);
    }
    default:
        return Color::black();
    }
}

bool BasicRenderer::in_clip(const State& state, int x, int y) const
{
    if (state.clip_depth == 0U) {
        return true;
    }
    const Rect& clip = state.clips[state.clip_depth - 1U];
    return contains(clip, Point{static_cast<float>(x), static_cast<float>(y)});
}

Point BasicRenderer::cubic_point(const CubicBezierCommand& command, float t)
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

}  // namespace algorithm::graphics
