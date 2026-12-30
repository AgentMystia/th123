# 逐字节核验进度

目标为 1.10a (Japanese)，使用 VC 14.00.50727.762。运行 `make progress` 可更新此表。

已匹配的游戏函数覆盖原版 `.text` 段的 **76.28%**（3,465,003 / 4,542,539 字节）。
分母采用 PE 节表中的虚拟大小，包含运行库和对齐间隙。分子只计入完整匹配的游戏函数，不包含下表单列的库函数和编译器辅助代码。此比例不能代表整份 EXE 的完成率。

| 模块 | 通过的游戏函数 | 通过的字节 |
| --- | ---: | ---: |
| [`background`](../config/background.csv) | 52 | 31,857 |
| [`battle`](../config/battle.csv) | 332 | 132,960 |
| [`core`](../config/core.csv) | 29 | 2,250 |
| [`effects`](../config/effects.csv) | 13 | 28,859 |
| [`fighters`](../config/fighters.csv) | 428 | 3,043,488 |
| [`framework`](../config/framework.csv) | 61 | 11,763 |
| [`game`](../config/game.csv) | 213 | 71,309 |
| [`graphics`](../config/graphics.csv) | 98 | 12,587 |
| [`image`](../config/image.csv) | 4 | 758 |
| [`input`](../config/input.csv) | 269 | 96,519 |
| [`io`](../config/io.csv) | 33 | 6,489 |
| [`replay`](../config/replay.csv) | 22 | 7,588 |
| [`script`](../config/script.csv) | 28 | 5,537 |
| [`sound`](../config/sound.csv) | 51 | 7,021 |
| [`startup`](../config/startup.csv) | 7 | 1,270 |
| [`text`](../config/text.csv) | 9 | 2,302 |
| [`texture`](../config/texture.csv) | 11 | 2,446 |
| **合计** | **1,660** | **3,465,003** |

按首地址去重。多个名称共用同一段代码时，表中只归入首个登记模块。
以下内容独立核验，均不计入游戏函数的数量和字节数。

| 类别 | 通过的项数 | 通过的字节 |
| --- | ---: | ---: |
| 库函数 | 549 | 100,716 |
| 编译器生成函数 | 349 | 15,883 |
| 异常处理代码段 | 329 | 21,410 |
| 异常展开表 | 329 | 21,584 |
| 虚表（含前置指针） | 282 | 10,412 |
| RTTI | 1,379 | 33,116 |
| 常量与字符串 | 1,234 | 27,329 |

去重后核对了 124,258 处重定位，无掩码。另有 542 个符号仅用于提供地址。
各符号的候选对象、重定位数、首个差异和编译参数见 `build/match-sp1.json`。
整份 EXE 仍待重建和核对。复现方法见[匹配流程](matching.md)。
