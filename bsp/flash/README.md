# Flash / EEPROM BSP

`FlashMemory` 封装内部 Flash 解锁、上锁、读和编程；`EepromEmulator` 在固定 Flash 区域上保存参数块。

## 参数含义

- `FlashMemory::erase_callback`：用户提供的页/扇区擦除函数。不同 STM32 系列擦除结构差异较大，因此这里不写死。
- `auto_lock`：写入或擦除后是否自动重新锁定 Flash。
- `EepromEmulator::base_address`：仿真 EEPROM 区域起始地址。
- `EepromEmulator::size`：仿真区域大小。
- `erase_before_write`：写入前是否先擦除整个区域。

## 使用模式

保存 PID 参数、标定值、设备 ID 时，先在链接脚本中预留 Flash 末尾区域，再配置 `EepromEmulator` 读写结构体。写入偏移需要 4 字节对齐。

## CubeMX 配置

保持 HAL Flash 支持即可。擦除回调中根据芯片系列填写 `FLASH_EraseInitTypeDef`，例如按 page 或 sector 擦除。
