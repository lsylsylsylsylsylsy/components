# screen 设备库使用说明

本目录存放屏幕设备层驱动。设备层只依赖 BSP 抽象，例如 `bsp::I2cBus`、`bsp::SpiBus`、`bsp::MemoryMappedBus`、`bsp::GpioPin`、`bsp::Clock`，不直接使用 STM32 HAL 类型。以后迁移到 ESP、ROS 或其他平台时，保持设备层接口不变，只需要重写 BSP 层同名类。

## 已支持型号

第一优先级：

- `Lcd1602`：HD44780 兼容 LCD1602 字符屏，支持 GPIO 4bit 和 PCF8574 IIC 背包。
- `SSD1306`：常见 128x64/128x32 OLED，支持 IIC 和 4 线 SPI。
- `SH1106`：常见 128x64 OLED，支持 IIC 和 4 线 SPI，默认列偏移为 2。
- `ST7789`：常见 240x240/240x320 SPI TFT，RGB565 输入。
- `ILI9341`：常见 240x320 SPI TFT，RGB565 输入。

第二优先级：

- `ST7735`：覆盖 ST7735/ST7735S，常见 128x160 SPI TFT。
- `GC9A01`：常见 240x240 圆屏 SPI TFT。
- `ILI9486`：常见 320x480 SPI TFT，RGB565 输入。
- `ILI9488`：常见 320x480 SPI TFT，输入为 RGB565，默认在总线上转换为 RGB666。
- `ST7796`：常见 320x480 SPI TFT，RGB565 输入。
- `ST7920`：常见 128x64 点阵液晶，支持 ST7920 串行模式。
- `PCD8544`：Nokia5110 84x48 单色 LCD，4 线 SPI。

第三优先级：

- `ST7565`：常见 128x64 单色 LCD，4 线 SPI。
- `UC1701`：常见 128x64 单色 LCD，4 线 SPI。
- `UC1609C`：常见 192x64 单色 LCD，4 线 SPI。
- `SSD1963`：常见 800x480 TFT 控制器，FSMC/FMC 8080 并口。
- `NT35510`：常见 480x800 TFT 控制器，FSMC/FMC 8080 并口。
- `RM68140`：常见 480x800 TFT 控制器，FSMC/FMC 8080 并口。
- `HX8357`：常见 320x480 TFT 控制器，FSMC/FMC 8080 并口。
- `SSD1680`：常见小尺寸黑白电子纸控制器，SPI。
- `SSD1681`：常见 1.54 寸黑白电子纸控制器，SPI。
- `UC8176`：常见 4.2 寸黑白电子纸控制器，SPI。
- `IL0373`：常见小尺寸黑白电子纸控制器，SPI。

## 公共接口配置

图形屏幕使用 `ScreenInterfaceConfig` 描述外部连接：

- `interface`：连接方式。`iic` 用于 IIC OLED，`spi_4wire` 用于 CS/DC/RST 的 SPI 屏，`st7920_serial` 用于 ST7920 串行模式，`parallel_8080` 用于 FSMC/FMC 8080 并口屏。
- `clock`：BSP 时钟对象，用于复位延时、初始化延时和电子纸 BUSY 超时。
- `iic_bus`：BSP IIC 对象，仅 IIC 模式需要。
- `iic_address_8bit`：HAL 使用的 8 位 IIC 地址。SSD1306/SH1106 常见为 `0x78` 或 `0x7A`。
- `spi_bus`：BSP SPI 对象，仅 SPI 模式需要。
- `parallel_bus`：BSP `MemoryMappedBus` 对象，仅 FSMC/FMC 并口模式需要。
- `chip_select`：SPI 片选脚。硬件固定片选时可为 `nullptr`。
- `data_command`：SPI 命令/数据选择脚。普通 SPI 彩屏、单色屏和电子纸必填；ST7920 串行模式不需要。
- `reset`：屏幕复位脚。没有接复位脚时可为 `nullptr`。
- `backlight`：背光脚。OLED、电子纸或无背光控制时可为 `nullptr`。
- `timeout_ms`：单次阻塞传输超时时间。
- `reset_low_ms`：复位脚拉低保持时间。
- `reset_wait_ms`：复位释放后的等待时间。

## 不同模式

IIC 单色屏：

- 使用 `SSD1306` 或 `SH1106`。
- `interface.interface = ScreenInterfaceType::iic`。
- 必填 `clock`、`iic_bus`、`iic_address_8bit`。
- framebuffer 为页式单色格式：纵向 8 像素 1 字节，索引为 `x + page * width`。

SPI 单色屏：

- 使用 `SSD1306`、`SH1106`、`PCD8544`、`ST7565`、`UC1701`、`UC1609C`。
- `interface.interface = ScreenInterfaceType::spi_4wire`。
- 必填 `clock`、`spi_bus`、`data_command`，推荐配置 `chip_select` 和 `reset`。
- `MonoScreen::Config::column_offset` 可修正显存列偏移，SH1106 常用 `2`。

SPI RGB565 彩屏：

- 使用 `ST7789`、`ILI9341`、`ST7735`、`GC9A01`、`ILI9486`、`ILI9488`、`ST7796`。
- framebuffer 输入为 RGB565，每像素 2 字节。
- `ILI9488` 默认使用 `rgb666_from_rgb565`，驱动会把 RGB565 转为总线 RGB666。
- `column_offset`、`row_offset` 用于修正小屏或异形模块的显示偏移。

FSMC/FMC 并口彩屏：

- 使用 `SSD1963`、`NT35510`、`RM68140`、`HX8357`。
- `interface.interface = ScreenInterfaceType::parallel_8080`。
- 必填 `clock` 和 `parallel_bus`。
- `command_offset` / `data_offset` 对应 FSMC 映射出的命令地址和数据地址。常见 16bit FSMC 设计中命令偏移为 `0`，数据偏移由 LCD_RS 地址线决定。
- framebuffer 输入为 RGB565，驱动通过 `MemoryMappedBus::write_buffer16()` 写入。

黑白电子纸：

- 使用 `SSD1680`、`SSD1681`、`UC8176`、`IL0373`。
- `interface.interface = ScreenInterfaceType::spi_4wire`。
- 必填 `clock`、`spi_bus`、`data_command`，推荐配置 `busy`、`chip_select`、`reset`。
- framebuffer 为横向 8 像素 1 字节，通常 `1` 表示白色，`0` 表示黑色。
- 当前实现优先支持黑白全屏刷新；三色电子纸可在 `EpaperBwScreen` 基础上继续扩展第二颜色 RAM。

## CubeMX 配置要求

IIC OLED：

- 开启 I2C，生成 `i2c.h`。
- Speed Mode 可从 Standard/Fast 开始，短线 OLED 通常可用 400 kHz。
- SDA/SCL 需要上拉电阻或模块自带上拉。

SPI 屏幕和电子纸：

- 开启 SPI Master，Data Size 选择 8 Bits。
- CPOL/CPHA 通常使用 Mode 0。
- NSS 建议 Software，由 `GpioPin chip_select` 控制。
- 配置 CS/DC/RST/BL/BUSY 等 GPIO。
- 工程需要生成 `spi.h` 和 `main.h`。

FSMC/FMC 并口屏：

- 开启 FSMC/FMC NOR/SRAM 模式，数据宽度按硬件选择 8bit 或 16bit，当前驱动默认 16bit 写入。
- 配置 LCD_CS、LCD_RS、WR、RD、D0-D15 等引脚。
- 根据屏幕数据手册配置 Address setup、Data setup、Bus turnaround 等时序。
- 工程需要生成 `fsmc.h` 或 `fmc.h`，并创建 `bsp::MemoryMappedBus` 指向 LCD 映射地址。

LCD1602：

- GPIO 4bit 模式下，RS、EN、D4-D7 配置为 GPIO Output。
- PCF8574 背包模式下，开启 I2C，并设置背包地址，常见为 `0x4E` 或 `0x7E`。

## 使用示例

SPI 彩屏：

```cpp
device::ST7789::Config config = device::ST7789::default_config();
config.interface.clock = &clock;
config.interface.spi_bus = &spi1;
config.interface.chip_select = &lcd_cs;
config.interface.data_command = &lcd_dc;
config.interface.reset = &lcd_rst;
config.interface.backlight = &lcd_bl;

device::ST7789 screen(config);
screen.init();
screen.clear(false);
```

FSMC 并口屏：

```cpp
bsp::MemoryMappedBus lcd_bus({
    .base_address = 0x60000000U,
    .size = 0U,
});

device::NT35510::Config config = device::NT35510::default_config();
config.interface.clock = &clock;
config.interface.parallel_bus = &lcd_bus;
config.command_offset = 0U;
config.data_offset = 0x20000U;

device::NT35510 screen(config);
screen.init();
```

电子纸：

```cpp
device::SSD1680::Config config = device::SSD1680::default_config();
config.interface.clock = &clock;
config.interface.spi_bus = &spi1;
config.interface.chip_select = &epd_cs;
config.interface.data_command = &epd_dc;
config.interface.reset = &epd_rst;
config.busy = &epd_busy;
config.busy_level = true;

device::SSD1680 epaper(config);
epaper.init();
epaper.clear(false);
```

## 和 graphics 层配合

屏幕设备层只负责初始化、开窗和刷新像素。文字、线条、矩形、圆、bitmap、路径、三次样条、图层等渲染逻辑应放在 `algorithm/graphics` 层完成。低性能 MCU 使用 `BasicRenderer` 渲染到单色或 RGB565 framebuffer；未来迁移到 ROS、LVGL、ThorVG 时，可以保持业务层输出命令一致，只替换渲染后端和 BSP。
