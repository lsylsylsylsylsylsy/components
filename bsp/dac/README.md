# DAC BSP

`DacOutput` 封装 STM32 DAC 输出，支持单点输出和 DMA 波形输出。

## 参数含义

- `channel`：DAC 输出通道，常用 `DAC_CHANNEL_1` 或 `DAC_CHANNEL_2`。
- `alignment`：数据对齐方式，支持 `DAC_ALIGN_8B_R`、`DAC_ALIGN_12B_R`、`DAC_ALIGN_12B_L`。
- `initial_value`：初始化时写入的初始 DAC 码值。8 位模式范围 0 到 255，12 位模式范围 0 到 4095。
- `auto_start`：`init()` 成功后是否自动调用 `HAL_DAC_Start`。

## 使用模式

单点输出适合设置固定模拟电压：

```cpp
bsp::DacOutput dac(hdac);
bsp::DacOutput::Config cfg{};
cfg.channel = DAC_CHANNEL_1;
cfg.alignment = DAC_ALIGN_12B_R;
cfg.initial_value = 2048;
dac.init(cfg);
dac.set_value(3000);
```

DMA 输出适合配合 TIM Trigger 生成波形：

```cpp
static std::uint32_t wave[128] = {};
dac.start_dma(wave, 128);
```

## CubeMX 配置

启用 DAC 通道，GPIO 选择 Analog 模式。单点输出可选择 Software Trigger 或不使用触发。DMA 波形输出需要在 DAC Channel 中选择 TIM Trigger，并为 DAC 配置 DMA 请求；TIM 的 TRGO 频率决定波形更新率。

## 注意事项

`start_dma()` 只负责启动 DAC DMA，波形缓冲区生命周期由调用者保证。若使用循环 DMA，需要在 CubeMX DMA 配置中选择 Circular 模式。
