# 逐字节核验进度

目标为 1.10a (Japanese)，使用 VC 14.00.50727.762，音频解码库使用 VC 12.00.8168。运行 `make progress` 可更新此表。

已匹配的游戏函数覆盖原版 `.text` 段的 **86.83%**（3,944,211 / 4,542,539 字节）。
分母采用 PE 节表中的虚拟大小，包含运行库和对齐间隙。分子只计入完整匹配的游戏函数，不包含下表单列的库函数和编译器辅助代码。此比例不能代表整份 EXE 的完成率。

| 模块 | 通过的游戏函数 | 通过的字节 |
| --- | ---: | ---: |
| [`background`](../config/background.csv) | 52 | 31,857 |
| [`battle`](../config/battle.csv) | 335 | 133,168 |
| [`core`](../config/core.csv) | 29 | 2,250 |
| [`effects`](../config/effects.csv) | 19 | 30,474 |
| [`fighters`](../config/fighters.csv) | 459 | 3,442,198 |
| [`framework`](../config/framework.csv) | 87 | 15,701 |
| [`game`](../config/game.csv) | 224 | 73,948 |
| [`graphics`](../config/graphics.csv) | 100 | 12,767 |
| [`image`](../config/image.csv) | 21 | 12,120 |
| [`input`](../config/input.csv) | 416 | 134,609 |
| [`io`](../config/io.csv) | 35 | 7,138 |
| [`network`](../config/network.csv) | 8 | 1,122 |
| [`pattern`](../config/pattern.csv) | 63 | 14,578 |
| [`replay`](../config/replay.csv) | 23 | 7,694 |
| [`script`](../config/script.csv) | 29 | 5,936 |
| [`sound`](../config/sound.csv) | 59 | 8,750 |
| [`startup`](../config/startup.csv) | 16 | 2,555 |
| [`text`](../config/text.csv) | 14 | 4,900 |
| [`texture`](../config/texture.csv) | 11 | 2,446 |
| **合计** | **2,000** | **3,944,211** |

按首地址去重。多个名称共用同一段代码时，表中只归入首个登记模块。
以下内容独立核验，均不计入游戏函数的数量和字节数。

| 类别 | 通过的项数 | 通过的字节 |
| --- | ---: | ---: |
| 库函数 | 1,200 | 255,528 |
| 编译器生成函数 | 429 | 18,052 |
| 异常处理代码段 | 422 | 26,490 |
| 异常展开表 | 422 | 27,452 |
| 虚表（含前置指针） | 333 | 11,196 |
| RTTI | 1,625 | 38,998 |
| 常量与字符串 | 1,602 | 73,625 |

去重后核对了 143,999 处重定位，无掩码。另有 495 个符号仅用于提供地址。
各符号的候选对象、重定位数、首个差异和编译参数见 `build/match-sp1.json`。
整份 EXE 仍待重建和核对。复现方法见[匹配流程](matching.md)。
