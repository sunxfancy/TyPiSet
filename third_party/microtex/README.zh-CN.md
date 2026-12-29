# TyPiSet 内置的 MicroTeX

[English](README.md)

源码与字体选自 [NanoMichael/MicroTeX 的 0e3707f 提交](https://github.com/NanoMichael/MicroTeX/tree/0e3707f6dafebb121d98b53c64364d16fefe481d)。原始压缩包 SHA-256 为 `9da82a0d05ff4edec080938570ac86e3024c8d461c2d739a5eb3b6259aa69c1a`。

保留 [LICENSE](LICENSE) 和 `res/fonts` 下的全部字体许可。此处包含核心 C++ 源码、头文件和原始字体，未引入平台绘制后端、演示程序或上游构建脚本。

TyPiSet 增加了根盒访问接口、运算符断点信息和记录矢量路径偏移的绘制回调。Unix 资源查找改用 free 释放 asprintf 分配的内存。静态库与内嵌字体的构建见 [cmake/Native.cmake](../../cmake/Native.cmake)。升级时请保留这些改动，并运行公式、旧文件和重排测试。

导入时统一了文本文件的行尾空白，字体二进制文件保持原样。
