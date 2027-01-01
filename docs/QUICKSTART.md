# TyPiSet

Extract the entire archive. Keep the executable, `fonts/`, `pdfjs/` and `licenses/` together. Run these commands from the extracted folder. In PowerShell use `.\typiset.exe` in place of `./typiset`.

解压整个软件包，保留程序、字体、预览资源和许可证的目录结构。在解压目录中运行以下命令。Windows PowerShell 用户请将 `./typiset` 换成 `.\typiset.exe`。

```sh
./typiset init ieee my-paper
./typiset preview my-paper/paper.md --style my-paper/paper.scss
```

Open the printed local URL. Edit `my-paper/paper.md` and save to refresh. Press Ctrl+C to stop the server before continuing. Only preview trusted files on a trusted computer. Other local users can access the preview.

打开终端打印的本机网址。编辑并保存 `my-paper/paper.md` 即可刷新预览。按 Ctrl+C 退出后继续导出。仅在可信设备上预览可信文件，本机其他用户也能访问预览。

```sh
./typiset build my-paper/paper.md my-paper/paper.typs --style my-paper/paper.scss
./typiset export my-paper/paper.typs print.pdf --target 595x842 --format pdf
./typiset export my-paper/paper.typs phone.pdf --target 280x540 --format pdf
```

The Windows build may require Microsoft's Visual C++ x64 Redistributable. The macOS CLI is not notarized. Use the matching platform and CPU archive. See SOURCE.txt in release packages for the source revision.

Windows 版可能需要 Microsoft Visual C++ x64 运行库。macOS 版未经 Apple 公证。请使用与系统和处理器架构相符的软件包。发布包的 SOURCE.txt 记录对应源码版本。
