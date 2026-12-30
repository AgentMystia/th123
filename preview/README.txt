TH123 · 1.10a 日文版 · Windows x86 开发预览

请解压到单独的目录，保留原版程序和存档。包中仅包含开发版程序、说明和校验值。
需要 DirectX 9 运行时（含 d3dx9_33.dll）。本程序没有附带游戏数据。

在终端执行 th123.exe --self-test 可检查全局初始化、随机数和三角函数。
成功时输出 TH123 preview: startup checks passed，退出码为 0。
双击程序显示本说明的英文摘要。

使用 th123.exe --loose 可尝试从程序旁的 data 目录加载自行提供的普通资源。
此模式尚未验证完整对局。资源包和转换文本读取尚未完成，原版 DAT 不能直接使用。
爱丽丝的对象更新函数仍有差异。该文件未通过 make check-exe，不能替换原版。

校验文件可在 Windows 上用 Get-FileHash .\th123.exe -Algorithm SHA256 复核。
项目及进度 https://github.com/AgentMystia/th123
