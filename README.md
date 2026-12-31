# 东方非想天则 · TH123

<a href="docs/progress.md">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="resources/progress_dark.svg">
    <img src="resources/progress.svg" width="100%" alt="TH123 原版 .text 代码段逐字节核验进度，点击查看完整统计">
  </picture>
</a>

[![CI](https://github.com/AgentMystia/th123/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/AgentMystia/th123/actions/workflows/ci.yml)　[**下载 Windows 开发版**](#下载-windows-开发版)　·　[模块进度](docs/progress.md)　·　[匹配方法](docs/matching.md)　·　[持续集成](docs/ci.md)

用可读的 C++03 源码重建《东方非想天则》日文版 1.10a，目标是用原版工具链生成逐字节一致的 `th123.exe`。

进度图按原版 **`.text` 代码段** 中已逐字节匹配的范围统计。共用同一段代码的函数只计一次，分项和总计分别四舍五入。其余区间包含待匹配代码和对齐间隙。整份 EXE 及完整对局回放仍待验证。

## 下载 Windows 开发版

打开 [GitHub Actions 的主线构建](https://github.com/AgentMystia/th123/actions/workflows/ci.yml?query=branch%3Amain+is%3Asuccess)，选择最近一次成功构建，在 **Artifacts** 下载 **`th123-preview-win32`**。下载需要登录 GitHub，产物保留 30 天。

请解压到独立目录，勿覆盖原版。开发版不含游戏数据，将自行拥有的原版 `th123a.dat`、`th123b.dat`、`th123c.dat`（以及可选的 `configex123.ini`）复制到同目录后，在安装了 DirectX 9 运行时的 Windows 上双击即可直接读取原版 DAT 包并启动游玩。也可在空目录执行以下命令检查程序启动、随机数、三角函数、DAT 归档解密与转换文本读取：

```powershell
.\th123.exe --self-test
```

[开发版说明](preview/README.txt)介绍了校验值和 `--loose` 普通资源模式。配置好工具链后，执行 `make preview` 即可从源码构建开发版，无需原版文件。验收完整逐字节重建仍使用 `make check-exe`。

## 用 Podman 在 Linux 上复现

在 x86-64 主机上用普通用户运行以下命令。首次构建需要联网，后续编译、比对和测试均在断网的临时容器内执行。退出时 Podman 自动删除容器，保留工具链镜像和工作区的 `build/`。

```sh
./ci build
./ci
```

将自备的日文版 1.10a 放在 `orig/th123.exe` 后，`./ci` 会额外核对原版及进度报告。日常可运行 `./ci make match MODULES=io`。原版目录布局、单项测试和可选的 Ghidra 分析见[本地容器说明](docs/ci.md#用-podman-在本地运行)。

## 在现有工作区复现

```sh
source /workspace/th123-dev/activate.sh
cd /workspace/th123
python tools/setup_runtime.py
make check-inputs
make check-resources
make check-imports
make progress
make check-link
make test-tools
make test-retail
```

首次运行 `tools/setup_runtime.py` 需要 `curl`、`cabextract` 和 `7z`。脚本从 [Microsoft KB971090](https://www.microsoft.com/en-ca/download/details.aspx?id=25287) 提取 x86 静态 C 运行库并验证指纹。离线时可运行 `python tools/setup_runtime.py --package /path/to/VS80sp1-KB971090-X86-INTL.exe`。已核验的库可重复使用，CI 自动完成这一步。

`make check` 一次执行输入校验、全仓逐项比较、链接来源校验和常规测试。需要读取原版生成的文件样本时，再执行 `make test-retail`。所有构建和测试产物写入 `build/`。比较工具以只读方式访问外部原始文件，测试使用独立的临时目录。

Wine 的调试器可能在 x86 断言失败后返回零。测试运行器同时检查退出状态和诊断输出，遇到断言失败、未处理异常或调试器回溯就终止该组测试。

| 任务 | 命令 |
| --- | --- |
| 构建并自检开发版 | `make preview` |
| [核对工具链与输入文件指纹](config/inputs.json) | `make check-inputs` |
| 增量编译并比较 | `make match` |
| 忽略对象缓存重新编译 | `make rebuild` |
| 分析某模块的首个差异 | `make diff MODULES=io VA=434fb0` |
| 列出编译出的函数和重定位 | `make list MODULES=core` |
| 输出包含候选对象与编译选项的 JSON | `make report` |
| 单独运行一个 x86 测试 | `python tools/test_cpp.py --module io --test profile_test --retail` |
| [验证 Windows 资源段](docs/resources.md) | `make check-resources` |
| [重建导入表并核对 SDK 来源](docs/imports.md) | `make check-imports` |
| [核对 DirectInput 格式和 DirectX GUID](docs/imports.md#directx-静态数据) | `make check-directx` |
| 核对已链接候选文件的导入表 | `make check-imports CANDIDATE=build/sp1/th123.exe` |
| 核对未来的完整链接产物 | `make check-exe CANDIDATE=build/sp1/th123.exe` |

工具依赖同级目录 `th123-dev`、`th123-original` 和 `th123-env`。现有环境的启动说明在 `/workspace/th123-dev/START.md`。默认使用 VC2005 SP1。Wine32 经 QEMU 在工作区专用容器中运行。原版文件、编译器、SDK 和游戏素材均位于仓库外。

## 从哪里读起

| 模块 | 入口与验证 |
| --- | --- |
| [基础设施](docs/core.md) | 三角表、随机数、路径索引、压缩块、角色目录名、临界区与资源句柄 |
| [全局对象](docs/startup.md) | 应用、帧计时线程和纹理句柄池的构造与析构 |
| [应用框架](docs/framework.md) | Windows 入口、主消息循环、场景管理和加载线程 |
| [比赛流程](docs/game.md) | 卡组与设备、解锁条件、出场名单、对战阶段、剧情对白与结算 |
| [角色](docs/fighters.md) | 角色工厂、回合重置、[输入判定](docs/fighter_input.md)、[动作初始化](docs/actions.md)、[逐帧动作](docs/fighter_update.md)、姿态队列与对象池 |
| [对战](docs/battle.md) | 动画、碰撞、角色状态、伤害与防御 |
| [输入](docs/input.md) | 键盘、手柄、按键回放、配置与菜单 |
| [文件](docs/io.md) | Win32 文件、配置、卡组、INI 和 CSV 字段 |
| [回放](docs/replay.md) | 双人录制、文件格式、重名保存与逐帧输入 |
| [图形](docs/graphics.md) | D3D9 设备、状态、精灵与界面元素 |
| [文字](docs/text.md) | 字形绘制、标签和排版 |
| [文字纹理](docs/graphics.md#文字纹理) | 文字位图上传、纹理句柄分配与释放 |
| [背景](docs/background.md) | 场景资源、纹理块和各舞台的绘制逻辑 |
| [特效](docs/effects.md) | 精灵特效与天气对象 |
| [音效](docs/sound.md) | DirectSound 缓冲区、系统音效、曲目切换与进度记录 |

目录 `src/` 保存游戏实现，`tests/` 分开存放行为测试和工具回归。`config/` 按模块登记原版虚拟地址、完整长度、类别与修饰符号。跨模块的虚表、RTTI 与异常处理记录在全仓构建时单独核验。

`src/core/zlib` 收录 [zlib 1.2.3](docs/core.md#库源码与复现) 的部分未修改源码。版权归 Jean-loup Gailly 与 Mark Adler 所有，许可见 [zlib.h](src/core/zlib/zlib.h)。

`src/png/libpng` 收录 [libpng 1.5.2 的读取代码与 zlib 1.2.5 头文件](docs/graphics.md#png-读取库)。许可与版权说明见 [libpng LICENSE](src/png/libpng/LICENSE) 和 [zlib.h](src/png/libpng/zlib.h)。

`src/codec` 收录 [libogg 1.1.1 与 libvorbis 1.0.1](docs/codec.md) 的 C 源码。版权归 Xiph.org Foundation 所有，许可见 [Ogg COPYING](src/codec/ogg/COPYING) 和 [Vorbis COPYING](src/codec/vorbis/COPYING)。该模块单独使用 VC6 12.00.8168。已有开发环境可运行 `tools/ci/setup_toolchain.sh` 补齐所需文件。

## 验收标准

首页的深浅色进度图参考 [GensokyoClub/th06](https://github.com/GensokyoClub/th06) 的展示方式，图形由本仓库的[进度脚本](tools/progress_chart.py)生成。

参考 [TH06 的匹配项目](https://github.com/Cirno-Labs/th06/tree/a91710acb572a1f556edf2278ed398cc81ff7f06) 的逐函数与整文件核验，以及 [OpenTouhou](https://github.com/Cirno-Labs/opentouhou/tree/68d612b2547ef4db03e1311d71e265bc1f847f68) 的状态和画面回归方法。以下证据分别报告。

1. 函数和数据按完整长度比较，解析全部重定位。未实现的引用、库函数、编译器生成代码与游戏逻辑分开计数。
2. 完整链接后核对文件大小和每一个字节，包括 PE 头、时间戳、对齐、导入、资源和元数据。
3. 固定种子、时钟、控制器序列和存档，比较原版重复运行及重建版的逐帧状态、画面和声音事件。记录首个分歧与自然结束条件。
4. 覆盖角色、招式、命中、卡组、天气、计时、暂停、回合、故事、练习、存档与回放。需要 TH105 联动资源的案例单独注明前提。

提交实现时保留领域语义、调用约定和关键布局断言。只用源码表达对象、状态和算法。匹配不得依赖原程序机器码、手工补丁、内联汇编、跳过差异字节或截断函数。无法兼顾可读性和精确生成时，保留为未完成项。
