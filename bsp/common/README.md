# BSP Common

`common` 提供 BSP 公共状态码和聚合头文件。

## 状态码

- `Status::ok`：成功。
- `invalid_argument`：参数非法。
- `not_ready`：对象未初始化或外设未准备好。
- `busy`：外设忙。
- `timeout`：阻塞操作超时。
- `hal_error`：底层 HAL 错误。
- `no_message`：当前无可读数据。
- `overflow`：对象注册表已满。
- `unsupported`：当前模式不支持。

`Error` 保存 `status`、`hal_error` 和静态诊断字符串。

## 聚合头文件

包含 `bsp.hpp` 后，会按 CubeMX 头文件自动包含可用外设封装。缺少对应头文件时，该模块不会暴露为可编译实现。
