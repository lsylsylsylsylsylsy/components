# graphics 图形命令层

`algorithm/graphics` 是平台无关的图形生成和渲染抽象层。它只描述“要画什么”和“由哪个后端解释”，不负责屏幕初始化、总线通信和 CubeMX 外设配置。

## 目录结构

- `inc/graphics_types.hpp`：颜色、矩形、像素格式、渲染能力、状态码。
- `inc/graphics_command.hpp`：稳定的图形命令格式，包含文字、线、矩形、圆、bitmap、path、gradient、SVG、Lottie。
- `inc/graphics_draw_list.hpp`：固定容量命令列表，不使用动态内存。
- `inc/graphics_layer.hpp`：固定容量图层和图层栈，支持 direct/offscreen/native 三种模式。
- `inc/graphics_canvas.hpp`：业务侧命令生成器。
- `inc/graphics_renderer.hpp`：`RenderTarget` 和 `Renderer` 抽象接口。
- `inc/graphics_basic_renderer.hpp`：低性能基础帧缓冲渲染器。
- `inc/graphics_u8g2_renderer.hpp`：U8g2 单色屏适配器，可选编译。
- `inc/graphics_lvgl_renderer.hpp`：LVGL UI 对象适配器，可选编译。
- `inc/graphics_thorvg_renderer.hpp`：ThorVG 矢量渲染适配器，可选编译。

外部库已放在根目录 `third_party`：

- `third_party/lvgl`
- `third_party/u8g2`
- `third_party/thorvg`

## 配置参数的意义

- `RenderLevel`
  - `text_only`：字符屏，例如 1602/2004。
  - `mono_basic`：单色图形屏，例如 SSD1306/SH1106。
  - `color_basic`：彩色图形屏，例如 ST7789/ILI9341。
  - `gui_widget`：GUI 框架后端，例如 LVGL。
  - `vector_full`：完整矢量后端，例如 ThorVG/ROS/PC。
- `RenderCaps`：细粒度能力开关，例如 `bitmap`、`path`、`gradient`、`svg`、`lottie`。
- `TargetKind`：渲染目标类型，用于在关闭 RTTI 的嵌入式工程里安全区分 `frame_buffer`、`u8g2`、`lvgl`、`thorvg`。
- `LayerMode`
  - `direct`：顺序绘制，不占额外 framebuffer，适合低性能 MCU。
  - `offscreen`：先绘制到离屏 framebuffer，再合成到目标屏幕，适合需要透明、缓存、局部刷新的场景。
  - `native`：映射到 LVGL/ThorVG/ROS 等后端的原生图层或容器。
- `FixedDrawList<MaxCommands>`：固定容量命令列表，`MaxCommands` 决定一帧最多记录多少条命令。
- `FixedLayerStack<MaxLayers, MaxCommandsPerLayer>`：固定容量图层栈，按 `z_order` 从小到大排序。
- `AssetRef`：图片、SVG、Lottie 等资源引用。资源内存由调用者持有，命令层只保存指针和长度。
- `PathElement` / `PathRef`：平台无关路径格式，可由 ThorVG、ROS 或其他矢量后端解释。

## CMake 开关

默认只编译 `BasicRenderer`，不强制依赖任何第三方 GUI 库。

```cmake
-DCOMPONENTS_GRAPHICS_ENABLE_U8G2=ON
-DCOMPONENTS_GRAPHICS_ENABLE_LVGL=ON
-DCOMPONENTS_GRAPHICS_ENABLE_THORVG=ON
```

- `U8g2Renderer`：开启后会把 `third_party/u8g2/csrc/*.c` 编成 `u8g2` 静态库，并链接到 `algorithm`。
- `LvglRenderer`：开启后编译 LVGL 适配器。用户工程需要提供 LVGL 的 `lv_conf.h`，并自行把 LVGL 核心库加入最终工程。
- `ThorvgRenderer`：开启后编译 ThorVG 适配器。ThorVG 使用 Meson 构建，用户工程需要自行构建并链接 ThorVG 库。

## 当前图形命令

基础命令：

- `begin_frame` / `end_frame`
- `clear`
- `push_clip` / `pop_clip`
- `set_transform` / `set_opacity`

基础几何：

- `draw_point`
- `draw_line`
- `draw_polyline`
- `draw_cubic_bezier`：三次贝塞尔曲线，低性能后端使用分段折线近似。
- `draw_rect`：支持圆角半径。
- `draw_circle`
- `draw_ellipse`
- `draw_arc`
- `draw_triangle`
- `draw_polygon`
- `draw_progress_bar`

内容和高级矢量：

- `draw_text`
- `draw_bitmap`
- `draw_path`
- `draw_gradient`
- `draw_svg`
- `draw_lottie`

`BasicRenderer` 支持上述基础几何、文本和 bitmap；`U8g2Renderer` 支持单色屏常用几何、文本和 mono bitmap；`ThorvgRenderer` 主要支持 path、gradient、SVG、Lottie 和矢量形状。

## 不同模式下如何使用

### BasicRenderer：低性能帧缓冲

适合简单 TFT/OLED 或离屏缓冲。支持文字、线、矩形、圆和常见 bitmap。内置字体只覆盖常见 ASCII 数字/字母/符号；中文和复杂字体建议使用 U8g2 或 LVGL。

```cpp
#include "graphics.hpp"

std::uint16_t kFrameBuffer[128 * 64]{};

algorithm::graphics::FrameBufferTarget kTarget{
    algorithm::graphics::FrameBufferConfig{
        .buffer = kFrameBuffer,
        .width = 128U,
        .height = 64U,
        .pixel_format = algorithm::graphics::PixelFormat::rgb565,
        .stride_bytes = 128U * 2U,
    },
};

algorithm::graphics::FixedDrawList<32> kDrawList;
algorithm::graphics::Canvas<32> kCanvas(kDrawList);
algorithm::graphics::BasicRenderer kRenderer;

const algorithm::graphics::TextStyle kTextStyle{
    .font_id = 0U,
    .size_px = 8U,
    .color = algorithm::graphics::Color::white(),
    .horizontal_align = algorithm::graphics::Align::start,
    .vertical_align = algorithm::graphics::Align::start,
    .wrap = false,
    .rich_text = false,
};

void build_screen()
{
    kDrawList.clear();
    (void)kCanvas.begin_frame(128U, 64U, algorithm::graphics::Color::black());
    (void)kCanvas.text({.x = 0.0F, .y = 0.0F, .w = 128.0F, .h = 12.0F}, "RPM:3200", kTextStyle);
    (void)kCanvas.fill_rect({.x = 0.0F, .y = 20.0F, .w = 80.0F, .h = 8.0F},
                            algorithm::graphics::Color::rgb(0U, 255U, 0U));
    (void)kCanvas.end_frame();
    (void)kRenderer.render(kDrawList.view(), kTarget);
}
```

### 图层模式

图层用于把背景、普通 UI、弹窗、调试信息等分开组织。第一版 `BasicRenderer` 完整支持 `direct` 图层；`offscreen` 和 `native` 已经有独立配置结构，后续由对应 Renderer 覆盖实现。

```cpp
algorithm::graphics::FixedLayerStack<4, 32> kLayers;

void init_layers()
{
    (void)kLayers.add_layer(algorithm::graphics::LayerConfig{
        .id = 0U,
        .z_order = 0,
        .mode = algorithm::graphics::LayerMode::direct,
        .visible = true,
        .opacity = 1.0F,
        .blend = algorithm::graphics::BlendMode::src_over,
        .clip_enabled = false,
    });

    (void)kLayers.add_layer(algorithm::graphics::LayerConfig{
        .id = 1U,
        .z_order = 10,
        .mode = algorithm::graphics::LayerMode::direct,
        .visible = true,
        .opacity = 0.8F,
        .blend = algorithm::graphics::BlendMode::src_over,
        .clip_enabled = true,
        .clip = {.x = 0.0F, .y = 0.0F, .w = 128.0F, .h = 32.0F},
    });
}

void render_layers()
{
    algorithm::graphics::FixedLayer<32>* background = kLayers.find_layer(0U);
    algorithm::graphics::FixedLayer<32>* overlay = kLayers.find_layer(1U);
    if ((background == nullptr) || (overlay == nullptr)) {
        return;
    }

    algorithm::graphics::Canvas<32> bg_canvas(background->draw_list());
    algorithm::graphics::Canvas<32> overlay_canvas(overlay->draw_list());

    background->draw_list().clear();
    overlay->draw_list().clear();

    (void)bg_canvas.begin_frame(128U, 64U, algorithm::graphics::Color::black());
    (void)bg_canvas.fill_rect({.x = 0.0F, .y = 40.0F, .w = 128.0F, .h = 24.0F},
                              algorithm::graphics::Color::rgb(0U, 32U, 64U));
    (void)overlay_canvas.text({.x = 4.0F, .y = 4.0F, .w = 120.0F, .h = 12.0F}, "LAYER", kTextStyle);

    (void)kRenderer.render(kLayers.view(), kTarget);
}
```

### U8g2Renderer：单色屏

适合 SSD1306、SH1106、ST7565 等单色屏。U8g2 自己负责字体和底层缓冲，graphics 层只把命令翻译成 U8g2 API。

```cpp
algorithm::graphics::U8g2RenderTarget kTarget{
    algorithm::graphics::U8g2TargetConfig{
        .handle = &u8g2,
        .width = 128U,
        .height = 64U,
        .font = u8g2_font_6x10_tf,
        .send_buffer_after_render = true,
    },
};

algorithm::graphics::U8g2Renderer kRenderer;
```

### LvglRenderer：复杂 UI

适合触摸屏、复杂控件、动画和布局。该后端把命令翻译成 LVGL 对象，例如 `label`、`line`、`obj`、`image`。

```cpp
algorithm::graphics::LvglRenderTarget kTarget{
    algorithm::graphics::LvglTargetConfig{
        .parent = lv_scr_act(),
        .width = 240U,
        .height = 240U,
        .clean_before_render = true,
    },
};

algorithm::graphics::LvglRenderer kRenderer;
```

注意：`LvglRenderer` 的 bitmap 命令默认认为 `AssetRef::data` 指向 LVGL 原生 `lv_image_dsc_t`。PNG/JPEG 解码应通过 LVGL 自身配置完成。

### ThorvgRenderer：SVG/Lottie/路径/渐变

适合高性能平台或未来 ROS/PC 后端。支持 `path`、`gradient`、`svg`、`lottie` 和 ARGB8888 bitmap。

```cpp
algorithm::graphics::ThorvgRenderTarget kTarget{
    algorithm::graphics::ThorvgTargetConfig{
        .canvas = tvg_canvas,
        .width = 480U,
        .height = 320U,
        .clear_before_render = true,
    },
};

algorithm::graphics::ThorvgRenderer kRenderer;
```

## CubeMX 配置

`algorithm/graphics` 本身不需要 CubeMX 配置。

具体屏幕仍需要在 BSP/Device 层配置：

- SPI/IIC/FSMC/LTDC/RGB：屏幕通信。
- GPIO：CS、DC、RST、BL、TE 等引脚。
- DMA：提高刷屏效率，可选。
- TIM：背光 PWM 或周期刷新，可选。

graphics 层不直接包含 CubeMX 外设头文件。迁移到 ESP、ROS 或 PC 时，保持 `DrawList` 输出不变，只替换 `RenderTarget` 和 `Renderer`。
