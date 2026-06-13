# SDIO / SDMMC BSP

`SdBlockDevice` 封装 SDIO/SDMMC SD 卡块读写，不包含 FatFS 文件系统逻辑。

## 参数含义

- `block_address`：起始块地址。
- `block_count`：块数量，通常每块 512 字节。
- `timeout_ms`：阻塞读写超时。

## 使用模式

先由 CubeMX 初始化 SDIO/SDMMC，再创建 `SdBlockDevice sd(hsd)`。文件系统可在更高层通过本类实现磁盘读写接口。

## CubeMX 配置

启用 SDIO 或 SDMMC，配置总线宽度、时钟分频和 DMA。CubeMX 可能生成 `sdio.h` 或 `sdmmc.h`，本模块会自动识别。
