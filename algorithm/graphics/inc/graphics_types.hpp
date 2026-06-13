#ifndef ALGORITHM_GRAPHICS_TYPES_HPP_
#define ALGORITHM_GRAPHICS_TYPES_HPP_

#include <cstddef>
#include <cstdint>

namespace algorithm::graphics {

/**
 * @brief graphics 模块通用返回状态。
 */
enum class Status : std::uint8_t {
    ok = 0,             /**< 操作成功。 */
    invalid_argument,   /**< 参数非法，例如空指针或非法尺寸。 */
    not_supported,      /**< 当前后端不支持该能力。 */
    overflow,           /**< 固定容量缓冲区已满。 */
    not_ready,          /**< 对象尚未初始化。 */
};

/**
 * @brief 像素格式，用于描述屏幕或帧缓冲的颜色布局。
 */
enum class PixelFormat : std::uint8_t {
    unknown = 0,
    mono1,      /**< 1 bit 单色。 */
    gray8,      /**< 8 bit 灰度。 */
    rgb565,     /**< 16 bit RGB565。 */
    rgb888,     /**< 24 bit RGB888。 */
    argb8888,   /**< 32 bit ARGB8888。 */
};

/**
 * @brief 渲染能力分级，业务层可据此选择降级策略。
 */
enum class RenderLevel : std::uint8_t {
    text_only = 0,  /**< 字符屏，仅支持简单文本。 */
    mono_basic,     /**< 单色图形屏，支持文字和基础 2D 图形。 */
    color_basic,    /**< 彩色图形屏，支持颜色、图片和基础 2D 图形。 */
    gui_widget,     /**< GUI 后端，支持控件、布局和动画。 */
    vector_full,    /**< 矢量后端，支持 path、gradient、SVG、Lottie 等。 */
};

enum class LayerMode : std::uint8_t {
    direct = 0,  /**< 顺序绘制，不占额外 framebuffer。 */
    offscreen,   /**< 离屏 framebuffer 合成。 */
    native,      /**< 映射到 LVGL/ThorVG/ROS 原生图层。 */
};

/**
 * @brief 文本水平/垂直对齐方式。
 */
enum class Align : std::uint8_t {
    start = 0,
    center,
    end,
};

/**
 * @brief 线段端点样式。
 */
enum class LineCap : std::uint8_t {
    butt = 0,
    round,
    square,
};

/**
 * @brief 路径连接样式。
 */
enum class LineJoin : std::uint8_t {
    miter = 0,
    round,
    bevel,
};

/**
 * @brief 混合模式。低性能后端可以只支持 src_over。
 */
enum class BlendMode : std::uint8_t {
    src_over = 0,
    src,
    add,
    multiply,
};

/**
 * @brief 图片或矢量资源编码格式。
 */
enum class AssetFormat : std::uint8_t {
    raw = 0,
    bitmap,
    png,
    jpeg,
    svg,
    lottie,
};

enum class TargetKind : std::uint8_t {
    generic = 0,
    frame_buffer,
    u8g2,
    lvgl,
    thorvg,
};

struct Point {
    float x = 0.0F;
    float y = 0.0F;
};

struct Size {
    float w = 0.0F;
    float h = 0.0F;
};

struct Rect {
    float x = 0.0F;
    float y = 0.0F;
    float w = 0.0F;
    float h = 0.0F;
};

struct Color {
    std::uint8_t r = 0U;
    std::uint8_t g = 0U;
    std::uint8_t b = 0U;
    std::uint8_t a = 255U;

    static constexpr Color rgb(std::uint8_t red, std::uint8_t green, std::uint8_t blue)
    {
        return Color{red, green, blue, 255U};
    }

    static constexpr Color rgba(std::uint8_t red, std::uint8_t green, std::uint8_t blue, std::uint8_t alpha)
    {
        return Color{red, green, blue, alpha};
    }

    static constexpr Color black() { return Color{0U, 0U, 0U, 255U}; }
    static constexpr Color white() { return Color{255U, 255U, 255U, 255U}; }
    static constexpr Color transparent() { return Color{0U, 0U, 0U, 0U}; }
};

/**
 * @brief 2D 仿射变换矩阵。
 *
 * 坐标变换为：
 * x' = a * x + c * y + tx
 * y' = b * x + d * y + ty
 */
struct Transform {
    float a = 1.0F;
    float b = 0.0F;
    float c = 0.0F;
    float d = 1.0F;
    float tx = 0.0F;
    float ty = 0.0F;

    static constexpr Transform identity() { return Transform{}; }
};

struct GradientStop {
    float offset = 0.0F;  /**< 0.0 到 1.0。 */
    Color color{};
};

struct RenderCaps {
    RenderLevel level = RenderLevel::text_only;
    PixelFormat preferred_pixel_format = PixelFormat::unknown;
    bool color = false;
    bool alpha = false;
    bool transform = false;
    bool clip = false;
    bool bitmap = false;
    bool path = false;
    bool gradient = false;
    bool rich_text = false;
    bool svg = false;
    bool lottie = false;
    bool layer_direct = true;
    bool layer_offscreen = false;
    bool layer_native = false;
};

struct CommandCaps {
    bool color = false;
    bool alpha = false;
    bool transform = false;
    bool clip = false;
    bool bitmap = false;
    bool path = false;
    bool gradient = false;
    bool rich_text = false;
    bool svg = false;
    bool lottie = false;
};

bool is_empty(const Rect& rect);
bool contains(const Rect& rect, Point point);
bool intersects(const Rect& lhs, const Rect& rhs);
Rect intersection(const Rect& lhs, const Rect& rhs);
bool supports(const RenderCaps& renderer, const CommandCaps& required);

}  // namespace algorithm::graphics

#endif  // ALGORITHM_GRAPHICS_TYPES_HPP_
