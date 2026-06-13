# Motor 设备库

电机库采用“纯虚模板基类 + 具体型号完整实现”的结构。

- `DjiMotor` 只定义 DJI 电机共有数据结构和纯虚接口，不实现 CAN 协议。
- `DamiaoMotor` 只定义达妙电机共有模式、反馈、profile 和纯虚接口，不实现 CAN/CANFD 协议。
- 具体型号文件负责保存配置、打包控制帧、解析反馈帧和执行安全保护，方便工程按需复制单个型号。

## 文档

- DJI 文档：当前目录内已有 `RM C610...pdf`、`RoboMaster C620...pdf`、`RoboMaster GM6020...pdf` 和 `RoboMaster M3508...pdf`。
- 达妙文档：`docx/damiao/<型号>` 内已从 kit-miao 各型号仓库批量复制说明书 PDF；`DM-J3507-2EC` 仓库本次克隆中断，暂未拿到单独说明书。
- 达妙 2026 选型手册和选型表保存在 `docx/damiao` 根目录。

## 达妙电机

`DamiaoJ4310.hpp/cpp` 是达妙 J4310 的具体型号实现。其它达妙型号文件与它保持同样结构，并在各自 hpp 的 `default_profile()` 中直接定义默认参数。

profile 字段含义：

- `p_max/v_max/t_max`：MIT 映射范围，必须与驱动器内 PMAX/VMAX/TMAX 一致；默认值可直接在对应型号 hpp 中查看和修改。
- `max_continuous_torque_nm`：软件连续扭矩保护，来自说明书额定扭矩。
- `max_peak_torque_nm`：峰值扭矩，来自说明书峰值扭矩。
- `rated_phase_current_a/peak_phase_current_a`：额定/峰值相电流，用于力位混控电流比例保护。
- `max_rotor_temperature_c/max_mos_temperature_c/critical_mos_temperature_c`：温度保护阈值；默认按 DM-J4310 手册建议电机不超过 100 摄氏度、MOS 临界 120 摄氏度设置。

使用示例：

```cpp
#include "DamiaoJ8009.hpp"

device::DamiaoJ8009::Config cfg{};
cfg.can_id = 1;
cfg.master_id = 0;
cfg.mode = device::DamiaoMotor::ControlMode::mit;
cfg.auto_enable = true;

device::DamiaoJ8009 motor(&can_bus, cfg);
motor.init();
motor.set_mit_command(0.0F, 0.0F, 10.0F, 0.5F, 1.0F);
motor.transmit();
```

## DJI 电机

`DjiMotor` 是纯虚模板类。M2006/C610、M3508/C620、GM6020 已按各自文档放到独立文件中实现。

已确认差异：

- M2006/C610：电流控制，控制帧使用 `0x200/0x1FF` 分组，原始范围 `-10000~10000`，反馈 ID 为 `0x200 + esc_id`。
- M3508/C620：电流控制，控制帧使用 `0x200/0x1FF` 分组，原始范围 `-16384~16384`，反馈 ID 为 `0x200 + esc_id`。
- GM6020：默认实现电压控制，控制帧使用 `0x1FF/0x2FF` 分组，原始范围 `-25000~25000`，反馈 ID 为 `0x204 + esc_id`。

## CubeMX 配置

1. 启用 CAN 或 FDCAN。
2. 普通 CAN 1Mbps 时使用经典 CAN 过滤器即可。
3. 达妙驱动波特率高于 1Mbps 时，手册说明反馈会切到 CAN FD，上位控制器必须启用 FDCAN。
4. 建议先配置全接收过滤器调通，再按反馈 ID 收窄。
5. BSP CAN/FDCAN 层应维护设备指针列表，接收中断中读取 `CanFrame` 后遍历设备调用 `receive(frame)`。
