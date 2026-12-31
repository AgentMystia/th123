TH123 · 1.10a 日文版 · Windows x86 开发版

请解压到单独的目录，保留原版程序和存档。包中仅包含开发版程序、说明和校验值。
需要 DirectX 9 运行时（含 d3dx9_33.dll）。本程序没有附带游戏数据。

将原版的 th123a.dat、th123b.dat、th123c.dat（以及可选的 configex123.ini，用于联动
TH105 的 th105a.dat / th105b.dat）复制到本程序同目录后，直接双击 th123.exe 即可
读取原版 DAT 资源包并启动游戏。若目录中缺少 th123a.dat，双击会显示使用说明。

在终端执行 th123.exe --self-test 可在不依赖原版数据的情况下检查全局初始化、随机数、
三角函数、DAT 归档解密和 cv0/cv1 转换文本读取。成功时输出：
TH123 preview: startup checks passed（退出码 0）。

使用 th123.exe --loose 可尝试从程序旁的 data 目录加载自行提供的普通资源。
本开发版已实现全部资源包和转换文本读取，但爱丽丝的对象更新函数及部分包系统/文本
内部函数仍未逐字节匹配，该文件未通过 make check-exe，不能替代整文件验收产物。

校验文件可在 Windows 上用 Get-FileHash .\th123.exe -Algorithm SHA256 复核。
项目及进度 https://github.com/AgentMystia/th123
