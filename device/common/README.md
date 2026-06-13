# Device Common

该目录存放设备层公共占位或工具代码。当前 `device_dummy.cpp` 只用于在没有任何 CubeMX 外设头文件时保持 `device` 静态库可以被 CMake 正常生成。

业务设备仍放在 `motor`、`imu`、`screen`、`sensor`、`remote`、`servo` 等类型目录中。
