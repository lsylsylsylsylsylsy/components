# Sensor 设备

当前包含 `TSL1401` 线性 CCD。

## 参数含义

- `adc`：已创建的 `bsp::AdcDma`。
- `adc_buffer`、`adc_length`：ADC DMA 原始采样缓冲区和长度，长度至少 128。
- `trigger_timer`：由 ADC DMA 启动的触发 TIM。
- `si`：TSL1401 SI 引脚，类型为 `bsp::GpioPin*`。
- `clk`：手动 CLK 模式下的 CLK 引脚。
- `manual_clock`：是否由软件翻转 CLK；正式采样建议用 TIM 输出 CLK/触发 ADC。
- `black_level`、`white_level`：归一化黑白电平。

## 使用模式

推荐使用 TIM 触发 ADC + DMA，调用 `start_capture()` 后等待 `AdcDma` 完成回调，驱动会生成 128 点归一化像素。`manual_clock` 只适合低速调试。

## CubeMX 配置

配置 ADC 外部触发源为 TIM TRGO，DMA 长度不少于 128。SI/CLK GPIO 配置为输出；若用 TIM 输出 CCD CLK，则 CLK 对应引脚配置为 TIM PWM/Toggle。
