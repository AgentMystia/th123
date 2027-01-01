# 持续集成与逐字节核验

[CI](https://github.com/AgentMystia/th123/actions/workflows/ci.yml) 先检查工具和仓库内第三方源码，再编译 x86 对象、核对重定位后的内容、检查 LINK 映射表并运行行为测试。作业摘要会标明本次是否直接读取了原版 EXE。

## 用 Podman 在本地运行

在支持 i386 的 x86-64 Linux 上以普通用户执行 `./ci build`。根目录的 [Containerfile](../Containerfile) 固定了 Debian Bookworm 的 Python 3.12 基础镜像摘要与 Python 依赖版本。系统软件包从 Bookworm 仓库安装。镜像构建复用 Actions 的 [运行库提取脚本](../tools/setup_runtime.py) 和 [工具链脚本](../tools/ci/setup_toolchain.sh)，核验 VC2005 SP1、RTM、VC6、KB971090 运行库和 DirectX SDK 输入。更新这些脚本或工具链指纹后再次运行 `./ci build`。

镜像设置 `TH123_TOOLCHAIN=ci`。[输入清单](../config/inputs.json) 的 `ci_tool_directories` 同时指定 SP1 静态库、DirectX SDK 头文件和库目录的指纹，其余十个目录与原工作区共用指纹。构建可通过 `./ci build -v "$cache:/cache/th123-tools:ro"` 复用已有的 CI 工具目录，`cache` 为 `th123-dev/tools` 的绝对路径。缓存和首次下载都要通过同一套检查。

[入口脚本](../ci) 使用 `podman run --rm --init --network=none`。源码和原版只读挂载，普通命令只把 `build/` 写回工作区。Wine32 前缀随镜像初始化，运行期间的前缀变动随容器删除。宿主机无需激活虚拟环境、设置 Wine 或安装编译器。请将包含工具链的镜像留在本地。

Podman 镜像和 GitHub Actions 的 x86 任务都安装 Samba 的 `winbind`。VC8 在 `/GL /Z7` 生成原生对象和 `LINK /DEBUG` 链接时会用到 mspdb80.dll。Wine 需要 `ntlm_auth` 连接本机的 mspdbsrv。缺少它时 LINK 可能报 `LNK1101: incorrect MSPDB80.DLL version`。纯 Python 测试无需安装 VC8 或 Wine。

镜像还用 `gcc-multilib` 把 [fake_time.c](../tools/ci/fake_time.c) 编成 `/usr/lib/i386-linux-gnu/` 与 `/usr/lib/x86_64-linux-gnu/` 下的 `libth123faketime.so` 并登记到 `ldconfig`。VC8 LINK 把读取到的墙上时钟写进 PE `TimeDateStamp` 与调试目录；Wine 8 的 ntdll 在 i386 上通过 glibc 的 `__clock_gettime64` 等时间函数读取该时钟，发行版的 `libfaketime` 不拦截这些符号，所以包裹整个 Wine 或只包裹 `wineserver` 都不改变结果，而且冻结的 wineserver 会让所有带超时的等待挂起。`TH123_FAKE_TIME=<秒>` 存在时，该库把 `CLOCK_REALTIME`、`CLOCK_REALTIME_COARSE`、`gettimeofday` 与 `time` 的 32 位和 64 位变体替换为这个固定值，其余时钟原样传递；按 `/proc/self/exe` 识别 `wineserver` 并保持惰性。`make candidate` 只给 LINK 命令设置这两个变量，镜像内其他流程不受影响。该层放在工具链层之后，修改源码不会重新下载工具链。

直接运行 `./ci` 会执行[本地检查](../tools/ci/verify.sh)，包括 Python 工具、资源编译、SDK 快照、全模块编译、两种 LINK 检查、开发版自检、校验和及 x86 测试。若有 `orig/th123.exe`，还会对照原版生成 `build/match-sp1.json`，检查链接、资源、导入、DirectX 数据，并在容器临时目录重算进度和快照。该流程不会发布产物或改写仓库中的进度。

### 原版文件

原版和构建目录均由 Git 忽略，镜像构建上下文仅含配置工具链所需的文件。只做逐字节比对时提供 `orig/th123.exe` 即可。核对完整发行包时，将原目录解压到 `orig/full/`，再建立相对链接。以下命令用于尚未解包的新工作区，`archive` 指向自备的 RAR 文件。

```sh
mkdir -p orig/full
podman run --rm --network=none -v "$archive:/input.rar:ro" -v "$PWD/orig/full:/out:rw" \
  localhost/th123-ci:local bsdtar -xf /input.rar -C /out --no-same-owner --no-same-permissions
ln -s 'full/[th123] 东方非想天则 (日文版)/th123.exe' orig/th123.exe
./ci make check-inputs
```

可选的 `./ci make test-retail` 另需原版生成的 `orig/retail-game/profile/profile1p.pf` 和 `orig/retail-game/config123.dat`。测试驱动按 `project.toml` 校验两个样本的 SHA-256。发行压缩包未包含这两个样本，常规 CI 无需它们。

### 继续匹配

1. 对照[匹配方法](matching.md)与 `config/<模块>.csv` 核实入口、完整长度、调用约定和符号。仅提供地址的 `reference` 项不计入匹配进度。
2. 修改源文件后运行 `./ci make match MODULES=io`。用 `./ci make list MODULES=io` 查看对象和重定位，或用 `./ci make diff MODULES=io VA=434fb0` 查看该入口失配时的反汇编差异。地址用原版 VA。
3. 用 `./ci python3 tools/test_cpp.py --module io --test profile_test` 运行单项测试。全仓执行 `./ci make match` 和 `./ci make check-link SDK=1`，检查跨模块的符号选择和链接次序。
4. 完整匹配通过并准备更新统计时，显式运行 `./ci make progress`。只有这条命令会将 `config/`、`docs/` 和 `resources/` 挂载为可写。检查差异后运行 `./ci`。

### Ghidra

已安装 Ghidra 时可用 `./ci ghidra -import /orig/th123.exe -max-cpu 8` 创建本地工程。脚本只读挂载 `/opt/ghidra`（可通过 `GHIDRA_HOME` 指定），首次使用时拉取固定摘要的 JDK 25 镜像。工程保存在 `build/ghidra/th123.gpr` 和同名的 `.rep` 目录中。已有工程可用 `./ci ghidra -process th123.exe -noanalysis -readOnly` 只读打开，无需重复导入。

## Windows x86 开发版

运行 `make preview`。它先执行与 `make check-records SDK=1` 相同的检查，再用一份独立的 VC8 响应文件链接开发版。诊断映像仍在临时目录中核验后删除，开发版链接不允许未解析的符号。启动入口来自 `win_main.obj`，按原版顺序排列全局初始化对象，用自绘图标和仓库内的清单编译资源。

构建只为开发版重新编译带 `TH123_PREVIEW` 的 [WinMain](../src/framework/win_main.cpp) 并加入[开发版入口辅助代码](../preview/launch.cpp)。所有资源包与转换文本入口均直接链接自真实游戏对象，不再需要占位桩。将原版 `th123a.dat` / `th123b.dat` / `th123c.dat` 放到同目录即可直接启动游玩，`--loose` 仍可读取独立目录中的普通文件。上述开发版入口辅助代码不计入匹配统计。

构建脚本检查 PE32 类型、入口与资源，再用 Wine 在空目录中执行 `th123.exe --self-test`，检查全局初始化、随机数、三角函数以及合成 DAT 归档与 `.cv0`/`.cv1` 转换文本读取。只有进程正常结束、输出明确的通过标记且没有崩溃报告，才会把程序写入 `build/sp1/preview/`。CI 在行为测试和校验和检查通过后上传 `th123-preview-win32`，其中仅有程序、说明和 `SHA256SUMS`。构建页摘要提供下载链接。开发版和未来的整文件验收候选保存在不同路径。

## 首页进度图

`make progress` 同步更新两套 SVG。只重绘时运行 `make progress-chart`，脚本先核对 `docs/progress.md` 与已提交摘要，再分别用游戏函数和全部代码的字节数计算进度条宽度。CI 通过 `make check-progress-chart` 检查两张图。共用入口、数据记录和未完成的函数不会重复增加覆盖率。

## 没有原版文件时

在已配好工具链的工作区运行 `make check-records`。它会编译当前源码，读取 [已核验记录的摘要](../config/verified.json)，对每个登记项解析完整的重定位。每个模块的 SHA-256 绑定了修饰名、类型、入口地址、区间起点、长度、重定位数和完整字节的 SHA-256。共享同一地址的各个名称都参与核对。缺失定义、冲突副本、无法解析的重定位、长度变化或模块摘要不同都会使检查失败。

快照还保存目标 EXE 和[进度表](progress.md)的 SHA-256，以及具名导入槽地址。比较工具用这些地址解析导入引用，并核对从 SDK 重新排列的各个 IAT 槽。这个文件不含原版代码，也不参与编译或链接。LINK 映射表的来源检查与 `make check-link` 共用同一套逻辑。

`make check-records` 会核对同一次 `make progress` 生成的进度表。遗漏更新进度表或手动更改百分比都会使检查失败。x86 测试通过后，GitHub Actions 在任务摘要中显示进度表，链接指向该次构建的提交。缺少原版文件时，摘要会说明覆盖率来自快照。

`python3 tools/import_layout.py --snapshot` 从 10 个 SDK 导入库重建[四个导入区间](imports.md#从-sdk-重建导入区间)，核对各自的摘要。按序号导入的 14 个 Winsock 入口另行检查 COFF 名称与编号。

CI 用同一批对象和快照先运行 `make check-records SDK=0`，再通过 `make preview` 运行 SDK 核验与开发版自检。两次分别检查默认链接与加入 SDK 输入后的链接。VC8 折叠的私有函数可能分别来自不同的运行库成员，两次检查都按[对应的配置](../project.toml)核实提供者和地址。加入 SDK 时还从[实际的 VC8 链接映像](imports.md#直接链接-sdk)核对 10 个 DLL、171 个导入项及两段 DirectX 数据。缺少原版时以 SDK 和快照重建的导入表为比较基准。没有完整 SDK 的本地工作区仍可单独运行默认的 `make check-records` 或 `make check-link`。

快照检查能发现构建结果相对已核验版本的变化。它依赖仓库内快照的可信度，不能独立证明快照来自原版。涉及快照变更的评审应结合原版复核。

公开环境用 `python3 tools/check_directx.py --snapshot` 从固定的 x86 SDK 库还原 [DirectX 静态数据](imports.md#directx-静态数据)，分别检查两个区间的长度和 SHA-256。

公开环境还会用 `make test-resources` 编译一幅合成图标与应用清单。实际图标和完整[资源段](resources.md)在有私有输入时单独核验。

## 有原版文件时

使用 [项目环境](../README.md#在现有工作区复现) 的原始文件和工具链。变更源码、登记项或链接来源后，依次执行以下命令。

```sh
make check
make progress
make check-records
make check-records SDK=1
make check-resources
make check-directx
make test-retail
```

`make progress` 会重新读取固定指纹的 EXE 和当前对象。只有完整比较通过、报告和当前输入相符后，才会写入 [进度表](progress.md) 与快照。两份文件和对应进度图随变更一起提交。请勿根据未通过的构建手动填写摘要。

配置了 `TH123_ORIGINAL_EXE_URL` 的受信任 GitHub Actions 环境还会核对下载文件的 SHA-256，执行 `make match`、`make check-link SDK=1`、`make check-resources`、`make check-imports`、`make check-directx` 和 `make progress`，检查已提交的进度表、记录摘要与两张图是否仍可复现。请勿将原版文件、私有下载地址或访问凭据提交到仓库。

上述检查覆盖已登记的完整区间。最终交付仍须由 `make check-exe` 对比实际链接产物与原版文件的全部字节。
