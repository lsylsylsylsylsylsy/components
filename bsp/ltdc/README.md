# LTDC BSP 使用说明

`LtdcDisplay` 封装 STM32 LTDC 外设，用于 RGB 并口屏、GUI framebuffer、双缓冲图层等场景。

## CubeMX 配置

- 在 Connectivity/Multimedia 中启用 `LTDC`。
- 按屏幕数据手册配置同步信号、极性、前后肩、有效宽高和像素时钟。
- 配置 RGB 数据线、HSYNC、VSYNC、DE、CLK 对应 GPIO 复用功能。
- 若 framebuffer 放在 SDRAM，请同时配置 FMC/FSMC 和 MPU/Cache 策略。
- 工程需要生成 `ltdc.h`。

## 配置参数

- `Config::line_callback`：LTDC 行事件回调，通常用于安全切换 framebuffer。
- `Config::reload_callback`：配置 reload 生效后的回调。
- `Config::error_callback`：HAL 错误回调。
- `LayerConfig::layer_index`：LTDC 图层序号。
- `LayerConfig::framebuffer_address`：显存首地址。
- `LayerConfig::x0/y0/width/height`：图层窗口。
- `LayerConfig::pixel_format`：HAL 的 LTDC 像素格式，例如 `LTDC_PIXEL_FORMAT_RGB565`。
- `LayerConfig::alpha/alpha0`：图层透明度和默认透明度。
- `LayerConfig::blending_factor1/2`：HAL 混合因子。
- `LayerConfig::default_color`：默认背景色，格式按 `0x00RRGGBB` 填写。

## 使用方式

```cpp
bsp::LtdcDisplay ltdc(hltdc);
ltdc.init({});

bsp::LtdcDisplay::LayerConfig layer{
    .layer_index = 0U,
    .framebuffer_address = reinterpret_cast<std::uint32_t>(framebuffer),
    .x0 = 0U,
    .y0 = 0U,
    .width = 480U,
    .height = 272U,
    .pixel_format = LTDC_PIXEL_FORMAT_RGB565,
    .alpha = 255U,
    .alpha0 = 0U,
    .blending_factor1 = LTDC_BLENDING_FACTOR1_CA,
    .blending_factor2 = LTDC_BLENDING_FACTOR2_CA,
    .default_color = 0x000000U,
};
ltdc.configure_layer(layer);
ltdc.reload();
```
