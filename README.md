# latexindent-cjk

适用于包含 CJK 字符的 LaTeX 文档，作为代理通过 latexindent 进行最终格式化，使用前请确定 latexindent 已经包含在系统 PATH 中。

如果传入参数，本程序会使用参数列表中第一个可以读取的文件作为输入，否则会尝试读取标准输入。

在大多数情况下，这应该可以与大多数使用 latexindent 的程序进行良好的兼容。