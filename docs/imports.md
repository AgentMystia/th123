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

## 直接链接 SDK

有完整 x86 SDK 时可运行 `make check-link SDK=1`，没有原版时可运行 `make check-records SDK=1`。这两条命令都在应用链接中加入十个导入库。为保持设备顺序和 GUID 的来源，检查器先从两份已核对摘要的 SDK 库提取 `dilib5.obj`、`dilib2.obj`、`dilib3.obj`、`dxguid.obj`，再把它们放到游戏对象之前。导入库放在应用和运行库输入之后。LINK 按实际引用决定保留的入口。

[链接检查](../tools/linked_sdk.py)读取临时 PE，要求 DLL 的顺序、每组名称、提示值和序号，以及四个导入区间的长度全部一致。每组 IAT 与 ILT 必须逐项相等。检查器另行报告各组与原版的槽位顺序差异。当前有七组的顺序仍然不同，导入目录也未到达原版地址。[导入区间重建](#从-sdk-重建导入区间)独立检查原版次序。

[导入符号检查](../tools/import_thunks.py)用各库短导入记录中的修饰名定位映射表里的 171 个 `__imp_` 符号。它从每个 PE 描述符单独计算各槽的虚拟地址，同时核对提供者、节内偏移、每组的空槽、十个描述符和末尾的空描述符。

VC8 还在 `.text` 生成了 21 个导入跳板，共 126 字节。原版中四个输入法入口始于 `0080162e`，五个图形入口和十个套接字入口始于 `0081f6a0`，另外两处为 `0084b2b0` 与 `0084bbba`。每个跳板必须是完整的 6 字节绝对间接跳转，并指向本次链接中对应的导入槽。通过这项核对后才按原版地址排序，将原地址、修饰名、实际指令中地址之前的字节和原版的目标槽地址合并计算 SHA-256，核对[记录](../config/import_layout.json)中的 `thunks_sha256`。有原版时还直接解码原版的 21 个跳板，核对各自的目标及同一摘要。检查只读取映像，跳板仍以引用登记，单独报告。

检查器从映射表核对三个输入格式和 18 个 GUID 的地址、节偏移和 SDK 成员，再用本次链接的地址重建[两段静态数据](#directx-静态数据)，与临时映像中的 6,820 字节逐一比较。当前只允许地址表中仍为 `reference` 的五个已知应用符号未解析。链接日志会列出它们，新增的未解析符号会使检查失败。诊断映像不会执行，核验后立即删除。

## 核对链接结果

`make check-imports CANDIDATE=build/sp1/th123.exe` 另行读取独立链接的候选文件。检查器核对映像基址、两个导入目录的 RVA 和文件位置，并逐字节比较以下四段，包括终止项和名称对齐字节。

| 原版 RVA | 字节 | 内容 |
| --- | ---: | --- |
| `00457000` | 724 | 导入地址表（IAT），每个 DLL 各有一个空槽作为结尾 |
| `00480ee4` | 220 | 导入描述符，含一个全零描述符 |
| `00480fc0` | 724 | 导入查找表（ILT），各槽与绑定前的 IAT 一致 |
| `00481294` | 2,918 | DLL 名、提示值和导入名称，覆盖至 `.rdata` 的有效末尾 |

## 从 SDK 重建导入区间

`make check-imports` 每次都用[重建工具](../tools/import_layout.py)在内存中生成上述四段，共 4,586 字节。生成过程使用 SDK 库成员、[导入槽地址](../config/verified.json)及[名称排列](../config/import_layout.json)。原版 PE 只用作比较基准。无原版时，`python3 tools/import_layout.py --snapshot` 将生成结果与四个区间各自的 SHA-256 核对。

三个次序分别决定最终位置。

- 描述符采用[导入库清单](../config/imports.json)中的 DLL 顺序。
- 导入地址表和查找表按 DLL 名区分大小写排序。每组按登记的槽地址排列，计算每个槽的实际位置并核对，组末保留空槽。
- 名称区先写入各组的首批名称和相应的 DLL 名，随后依次补入 KERNEL32、USER32、GDI32 和 ole32 的其余名称。提示值和按序号导入的编号均来自 SDK。Winsock 的 14 个入口由 COFF 中的 stdcall 符号确定槽位，名称区没有这些函数名。

重建检查不执行映像，不计入函数覆盖率。它只覆盖这四段数据，尚不能证明最终的 VC8 链接具有相同的导入布局。传入 `CANDIDATE` 时还会独立检查实际的 PE 文件。最终仍由 `make check-exe` 核对整个文件。

## DirectX 静态数据

`make check-directx` 另行核验静态链接的两个区间。需要 April 2007 SDK 的 x86 版 `dinput8.lib` 和 `dxguid.lib`。若本机的 SDK 目录只有 D3D 导入库，可通过 `TH123_DXSDK_LIB` 指定包含原始库的目录。[检查器](../tools/check_directx.py)先按[清单](../config/directx.json)核对库文件的 SHA-256，再从 COFF 成员重建数据并逐字节比对原版。

| 原版区间（右端不含） | 长度 | 来源 |
| --- | ---: | --- |
| `0080f330–008106a0` | 4,976 | `dilib5.obj`、`dilib2.obj`、`dilib3.obj` 中的鼠标、键盘、手柄对象描述符，共 11 + 256 + 44 项 |
| `00867068–0086779c` | 1,844 | 三份设备顺序表和 `DIDATAFORMAT`、两处四字节对齐间隙及 `dxguid.obj` 中的 18 个 GUID |

对象描述符位于 `.text`，不计入游戏函数覆盖率。检查器按 `dxguid.obj` 中节的先后排列保留的 GUID，再解析每个对象的 `pguid` 以及三个格式定义指向各自对象表的绝对重定位。已经在地址表登记的符号还要与计算出的位置相符。两个区间均检查长度和摘要。`python3 tools/check_directx.py --snapshot` 可在没有原版时复核相同的 SDK 构建结果。
