# 逐字节核验进度

目标为 1.10a (Japanese)，使用 VC 14.00.50727.762，音频解码库使用 VC 12.00.8168。运行 `make progress` 可更新此表。

已匹配的游戏函数覆盖原版 `.text` 段的 **87.88%**（3,991,914 / 4,542,539 字节）。
分母采用 PE 节表中的虚拟大小，包含运行库和对齐间隙。分子只计入完整匹配的游戏函数，不包含下表单列的库函数和编译器辅助代码。此比例不能代表整份 EXE 的完成率。

| 模块 | 通过的游戏函数 | 通过的字节 |
| --- | ---: | ---: |
| [`background`](../config/background.csv) | 52 | 31,857 |
| [`battle`](../config/battle.csv) | 335 | 133,168 |
| [`core`](../config/core.csv) | 29 | 2,250 |
| [`effects`](../config/effects.csv) | 19 | 30,474 |
| [`fighters`](../config/fighters.csv) | 459 | 3,442,198 |
| [`framework`](../config/framework.csv) | 87 | 15,701 |
| [`game`](../config/game.csv) | 296 | 84,374 |
| [`graphics`](../config/graphics.csv) | 100 | 12,767 |
| [`image`](../config/image.csv) | 25 | 13,002 |
| [`input`](../config/input.csv) | 415 | 134,602 |
| [`io`](../config/io.csv) | 36 | 7,308 |
| [`network`](../config/network.csv) | 28 | 9,868 |
| [`pattern`](../config/pattern.csv) | 109 | 39,587 |
| [`replay`](../config/replay.csv) | 23 | 7,694 |
| [`script`](../config/script.csv) | 29 | 5,936 |
| [`sound`](../config/sound.csv) | 64 | 11,227 |
| [`startup`](../config/startup.csv) | 16 | 2,555 |
| [`text`](../config/text.csv) | 14 | 4,900 |
| [`texture`](../config/texture.csv) | 11 | 2,446 |
| **合计** | **2,147** | **3,991,914** |

按首地址去重。多个名称共用同一段代码时，表中只归入首个登记模块。
以下内容独立核验，均不计入游戏函数的数量和字节数。

| 类别 | 通过的项数 | 通过的字节 |
| --- | ---: | ---: |
| 库函数 | 1,528 | 314,306 |
| 多入口运行库代码块 | 21 | 14,075 |
| 编译器生成函数 | 442 | 18,401 |
| 异常处理代码段 | 471 | 29,518 |
| 异常展开表 | 471 | 30,576 |
| 虚表（含前置指针） | 352 | 11,664 |
| RTTI | 1,719 | 40,870 |
| 常量与字符串 | 1,847 | 104,331 |

去重后核对了 148,914 处重定位，无掩码。另有 694 个符号仅用于提供地址。
各符号的候选对象、重定位数、首个差异和编译参数见 `build/match-sp1.json`。
整份 EXE 仍待重建和核对。复现方法见[匹配流程](matching.md)。
