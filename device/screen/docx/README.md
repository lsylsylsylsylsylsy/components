# screen/docx

这里存放屏幕模块的数据手册、接线表、厂家初始化序列说明和项目补充文档。

当前驱动已经内置常见初始化序列；如果某个屏幕模块显示偏移、颜色顺序或 gamma 不正确，请把模块资料放到本目录，并在对应型号的 `Config` 中覆盖 `column_offset`、`row_offset`、`madctl` 或 `init_sequence`。
