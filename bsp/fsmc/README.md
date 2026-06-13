# FSMC/FMC BSP

`MemoryMappedBus` 用于访问 FSMC/FMC 映射到地址空间的外部设备，例如外部 SRAM、NOR Flash、8080 并口屏幕寄存器。

## 参数含义

- `base_address`：外部设备映射起始地址。
- `size`：可访问区域大小。设为 0 时不做上界检查。

## 使用模式

对 8080 屏幕可把命令地址和数据地址分别建成两个 `MemoryMappedBus`，用 `write8/write16` 写寄存器和显存。对外部 SRAM 可使用 `read32/write32` 或 `write_buffer16`。

## CubeMX 配置

启用 FSMC 或 FMC，按外设数据宽度配置地址线、数据线、片选、读写时序。CubeMX 可能生成 `fsmc.h` 或 `fmc.h`，本模块会自动识别。
