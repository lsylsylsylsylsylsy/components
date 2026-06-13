# CRC 算法

CRC 模块位于算法层，默认提供软件 CRC。若工程 include path 中存在 `crc.h`，头文件会额外启用 `algorithm::stm32::HardwareCrc`，用于调用 STM32 硬件 CRC。

## 软件 CRC

- `CrcConfig::width`：CRC 位宽，支持 1 到 32。
- `polynomial`：多项式，使用未反射形式。
- `initial`：初始值。
- `xor_out`：最终异或值。
- `reflect_input`：是否反射输入字节。
- `reflect_output`：是否反射输出值。

快捷函数：

- `crc32()`：标准 CRC-32。
- `crc16_ccitt_false()`：CRC-16/CCITT-FALSE。
- `crc16_modbus()`：CRC-16/MODBUS。

## 硬件 CRC

`HardwareCrc` 只在能包含 `crc.h` 时启用，数据单位遵循 HAL CRC API，一般为 32 位 word。CubeMX 中启用 CRC 外设后生成 `crc.h`。
