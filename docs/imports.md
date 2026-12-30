# PE32 导入表

`make check-imports` 读取固定摘要的原版 `th123.exe`，按 DLL 名和描述符次序检查[导入库清单](../config/imports.json)。[检查器](../tools/check_imports.py)先核实每份库的 SHA-256，再读取 COFF 库成员的 x86 短导入记录。所有按名称导入的函数须有唯一的导出名和对应的提示值（hint）。对按序号导入的函数，直接读取 PE 槽位中的序号并在库中核对。部分 PE 读取器为已知序号显示的名称不参与这一步。

原版共 10 个 DLL 和 171 个导入槽，其中 157 个按名称导入，14 个按序号导入。描述符按链接库的次序排列，各 DLL 的槽位分组在表中的顺序与描述符顺序不同。下表按描述符顺序列出地址表起点。

| DLL | 导入库 | 槽数 | IAT 起始 RVA |
| --- | --- | ---: | --- |
| KERNEL32.dll | Kernel32.Lib | 105 | `00457030` |
| USER32.dll | User32.Lib | 31 | `004571d8` |
| GDI32.dll | Gdi32.Lib | 6 | `00457000` |
| ole32.dll | Ole32.Lib | 3 | `004572c4` |
| WINMM.dll | WinMM.Lib | 2 | `00457258` |
| IMM32.dll | Imm32.Lib | 4 | `0045701c` |
| d3dx9_33.dll | d3dx9.lib | 4 | `004572a8` |
| d3d9.dll | d3d9.lib | 1 | `004572a0` |
| WS2_32.dll | WS2_32.Lib | 14 | `00457264` |
| imagehlp.dll | ImageHlp.Lib | 1 | `004572bc` |

## SDK 路径

`TH123_PLATFORM_LIB` 和 `TH123_DXSDK_LIB` 分别指定存放 x86 导入库的目录。默认值为 `$TH123_DEV/tools/msvc8-rtm/PlatformSDK/Lib` 和 `$TH123_DEV/tools/dxsdk-apr2007/lib`。文件名查找忽略大小写，同名候选超过一个时检查失败。

DirectX SDK 的原始导入库可从[工具链配置脚本](../tools/ci/setup_toolchain.sh)固定的 April 2007 安装包中取得。现有工作区还可使用一份仅包含所需四个入口的生成版 `d3dx9.lib`。April 与 August 2007 两个版本的 `d3d9.lib` 逐字节一致。检查结果按摘要标明来源。生成版核对的四个名称和提示值为 `D3DXCreateEffect`（48）、`D3DXCreateTexture`（93）、`D3DXVec2Hermite`（304）和 `D3DXVec2Normalize`（305）。同一环境里的 `d3dx9-msvc.lib` 保留了 `@参数字节数` 后缀，无法生成这些导入名称。

## 核对链接结果

`make check-imports CANDIDATE=build/sp1/th123.exe` 另行读取独立链接的候选文件。检查器核对映像基址、两个导入目录的 RVA 和文件位置，并逐字节比较以下四段，包括终止项和名称对齐字节。

| 原版 RVA | 字节 | 内容 |
| --- | ---: | --- |
| `00457000` | 724 | 导入地址表（IAT），每个 DLL 各有一个空槽作为结尾 |
| `00480ee4` | 220 | 导入描述符，含一个全零描述符 |
| `00480fc0` | 724 | 导入查找表（ILT），各槽与绑定前的 IAT 一致 |
| `00481294` | 2,918 | DLL 名、提示值和导入名称，覆盖至 `.rdata` 的有效末尾 |

未传入 `CANDIDATE` 时只验证原版布局和 SDK 来源。该命令不生成导入表、不执行映像，也不把这些字节计入函数覆盖率。最终仍由 `make check-exe` 核对整个文件。

## DirectX 静态数据

`make check-directx` 另行核验静态链接的两个区间。需要 April 2007 SDK 的 x86 版 `dinput8.lib` 和 `dxguid.lib`。若本机的 SDK 目录只有 D3D 导入库，可通过 `TH123_DXSDK_LIB` 指定包含原始库的目录。[检查器](../tools/check_directx.py)先按[清单](../config/directx.json)核对库文件的 SHA-256，再从 COFF 成员重建数据并逐字节比对原版。

| 原版区间（右端不含） | 长度 | 来源 |
| --- | ---: | --- |
| `0080f330–008106a0` | 4,976 | `dilib5.obj`、`dilib2.obj`、`dilib3.obj` 中的鼠标、键盘、手柄对象描述符，共 11 + 256 + 44 项 |
| `00867068–0086779c` | 1,844 | 三份设备顺序表和 `DIDATAFORMAT`、两处四字节对齐间隙及 `dxguid.obj` 中的 18 个 GUID |

对象描述符位于 `.text`，不计入游戏函数覆盖率。检查器按 `dxguid.obj` 中节的先后排列保留的 GUID，再解析每个对象的 `pguid` 以及三个格式定义指向各自对象表的绝对重定位。已经在地址表登记的符号还要与计算出的位置相符。两个区间均检查长度和摘要。`python3 tools/check_directx.py --snapshot` 可在没有原版时复核相同的 SDK 构建结果。
