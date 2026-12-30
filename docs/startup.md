# 全局对象的构造与析构

[地址登记](../config/startup.csv) · [源码](../src/startup) · [应用测试](../tests/framework/application_test.cpp)

## 可执行文件入口

原版 PE32 的首选基址为 `00400000`，入口 RVA 为 `004218b2`。[运行库清单](../config/metadata/runtime.csv)核验 VC8 SP1 静态库 `libcmt.lib` 的 `wincrt0.obj`，四个完整函数合计 591 字节、53 个重定位。

| 原版 VA | 函数 | 字节 | 重定位 |
| --- | --- | ---: | ---: |
| `0082166d` | `_fast_error_exit` | 36 | 4 |
| `00821691` | `_check_managed_app` | 65 | 6 |
| `008216d2` | `___tmainCRTStartup` | 480 | 41 |
| `008218b2` | `_WinMainCRTStartup` | 10 | 2 |

`___ImageBase` 指向 PE 头，只允许在运行库清单中作为零长度引用。比较器核实它等于原版首选基址，启动函数的地址也必须与 PE 头的入口一致。COFF 对象不能定义这个符号或将它作为弱别名。`make check-link` 在应用映射表中逐项检查基址、`<linker-defined>` 来源、默认入口及四个函数的提供者。诊断链接的入口地址仍受先前各代码节的大小和顺序影响，整份文件由 `make check-exe` 核对。

公开入口 `_WinMainCRTStartup` 的最后一条指令跳转到同一成员中的 `___tmainCRTStartup`。后者有三处直接调用 `_fast_error_exit`，另有一处直接调用 `_check_managed_app`。这三个私有函数都以 `local:libcmt:build/intel/mt_obj/wincrt0.obj!` 为前缀登记，应用 MAP 必须在静态符号区给出各自的函数行和正确的成员名。`link.runtime.libcmt.private_tails` 只声明公开入口和跳转目标，校验工具从完整的 COFF 节核对这次跳转及后续的每处直接调用。

[独立窗口程序测试](../tests/core/entry_test.cpp)使用默认 CRT 入口。它在全局构造阶段取得模块句柄，进入 `WinMain` 后核实该句柄、实例参数和链接器给出的映像基址一致。测试不创建窗口。

## 首段代码的位置

`make check-link` 的应用链接按[地址表](../config)顺序向 VC8 LINK 传入 `/ORDER` 文件，逐项读取 `application.map` 核对实际布局。当前从 `00401000` 到 `004021b0` 之前，应用映射表中的 51 个登记名对应 44 个不同入口。函数正文共 4,199 字节，另有 329 字节的对齐间隔。

| 首个 VA | 登记名数量 | 提供对象 | 内容 |
| --- | ---: | --- | --- |
| `00401000` | 7 | `graphics/renderer.obj` | 场景、提交、清屏、绘制和直线 |
| `00401220` | 1 | `background/workers.obj` | VC8 数组构造辅助函数 |
| `00401260` | 2 | `graphics/renderer.obj` | 两个 `DrawRect` 重载 |
| `00401430` | 1 | `framework/framework_ltcg.obj` | `CRenderer::Initialize` |
| `004014c0` | 2 | `graphics/render_state.obj` | 设备重置与丢失 |
| `00401630` | 2 | `io/string_ops.obj` | `std::bad_alloc` 析构与标量删除析构 |
| `00401670` | 1 | `text/text_ltcg.obj` | `std::logic_error` 的字符串构造函数 |
| `004016e0` | 1 | `text/text_ltcg.obj` | `std::logic_error::what` |
| `004016f0` | 3 | `text/text_ltcg.obj`、`input/progress.obj` | `logic_error`、`length_error`、`out_of_range` 的标量删除析构函数 |
| `00401740` | 3 | `text/text_ltcg.obj`、`input/progress.obj` | 上述三种异常的析构函数 |
| `00401780` | 1 | `input/progress.obj` | `std::out_of_range` 复制构造函数 |
| `004017a0` | 1 | `text/text_ltcg.obj` | `std::logic_error` 复制构造函数 |
| `00401820` | 2 | `framework/framework_ltcg.obj` | `CWaveBuffer` 析构函数、`CDSBuffer::SetVolume` |
| `00401850` | 2 | `framework/framework_ltcg.obj` | `NativeSectionGuard` 构造和析构 |
| `00401880` | 2 | `startup/startup_ltcg.obj` | `SoundManager` 构造和析构 |
| `00401990` | 7 | `framework/framework_ltcg.obj` | 初始化、关闭、加载、释放、两个音量设置重载和播放 |
| `00401dc0` | 1 | `io/string_ops.obj` | `std::string` 的 C 字符串构造函数 |
| `00401e00` | 3 | `io/string_ops.obj`、`framework/framework_ltcg.obj`、`game/scenario_init.obj` | 字符串、CSV 标记、命令工厂表元素的析构函数 |
| `00401e30` | 2 | `io/string_ops.obj` | `std::string` 的只读 `_Myptr` 和 `c_str` |
| `00401e40` | 6 | `startup/startup_ltcg.obj` | 波形和音效句柄管理器的构造、析构和标量删除析构 |
| `004020d0` | 1 | `io/string_ops.obj` | `std::string::assign` 的子串重载 |

[接收循环](../src/network/session_receive.cpp)处理上游心跳时在 `0041db99` 调用 `NativeSectionGuard` 构造函数。这一调用让 `00401850` 在自然入口链接中得以保留。多个模块生成了相同定义。声音与图形等模块合并编译后，链接映射表显示这两个入口都来自 `framework_ltcg.obj`。

[顺序检查](../tools/text_layout.py)从[配置](../project.toml)读取 `link.text_prefix_end` 作为范围的右端点。扩大范围时，地址表需覆盖每个按 16 字节对齐的完整函数 COMDAT。顺序文件仅列出符号名，既不传入地址，也不强制保留任何函数。对象归属按实际输入顺序及 `link.select_any` 计算。映射表只给出对象文件名，遇到同名文件就拒绝推断来源。这一段的映射表中还会出现六个 `??_E` 别名，均须由同一对象内的 COFF 弱引用指向对应的标量删除析构函数。

在 `00401e00` 共用一个入口的三个析构函数各有 38 字节。另两个具有相同正文的析构函数在原版共用 `00456a90`，分别销毁注册命令时的临时键值对和区域设置表中的元素。[剧情初始化](../src/game/scenario_init.cpp)与[区域设置](../src/pattern/locale_owner.cpp)为这两个模板实例选择了 `.text$s`。VC8 在首次包含 `<utility>` 时记录子节，显式实例化析构函数后才会按该子节输出。这样链接器会保留两份相同的正文。`link.text_folds` 要求第二份在单独的 38 字节子节内，核对两个符号的同址关系、各自的对象来源及完整节长。它还没有排到原版地址。

[字符串访问函数](../src/io/string_ops.cpp)的两个 `_Myptr` 重载和 `c_str` 共用 `00401e30`。三个函数均由同一对象提供，每个完整函数长 14 字节。应用只引用两个只读接口。`link.text_unreferenced` 将未用的可写重载与只读重载配对。[校验器](../tools/text_duplicates.py)要求二者不含重定位且正文相同，检查所有输入对象中有无对可写重载的弱引用、代码或数据引用。只有可丢弃的 `.debug$F` 栈帧记录可以指向它。

子集链接关闭相同代码折叠，检查两个重载的不同入口、所属对象及各自的完整正文。应用链接必须剔除可写重载，将两个只读名称排到原址。检查器再从链接映像读取这 14 字节，核对它们与两个重载的内容一致。未用名称不写入应用顺序文件，也不计入上述 51 个名称。

原版的 `std::logic_error::what` 和 `std::runtime_error::what` 各有 14 个相同字节，分别位于 `004016e0` 和 `0083a930`。后者与正则表达式库中的异常处理函数相邻。原版 `boost::regex_error` 和 `std::runtime_error` 的析构函数共用 `0083a8f0`，标量删除析构函数共用 `0083a940`。

[正则表达式异常](../src/pattern/error.cpp)先在主代码段引入异常复制模板，再将 `pattern/error.h` 和 `regex_error` 的构造、析构定义置于 `.text$p` 子节。其余成员及抛出函数回到主代码段，参与地址顺序检查。`link.select_any` 选用这个对象的 `std::runtime_error::what`。VC8 的相同代码折叠保留在子节内部，两份 `what` 分开，两组析构函数各自共用入口。子节名和编译单元的组织是重建时的选择，无法从成品确认原编译方式。[异常测试](../tests/pattern/compiler_test.cpp)核实这些函数来自正式对象，并检查异常类型和消息。

[静态库输入顺序](matching.md#静态运行库)保证 `std::invalid_argument` 的析构入口由 VC8 库提供，避免与 `004016f0` 和 `00401740` 的代码合并。映射表能验证位置与来源，重定位后的实际内容、对齐字节和其余节仍由 `make check-exe` 作整文件比较。

## 应用代码的相对位置

首段之后，应用链接还检查 [`link.text_ranges`](../project.toml) 指定的 183 个区间。每对地址从首个入口开始，到最后一个函数正文结束后的首字节为止。应用在这些区间保留 4,293 个登记名、3,387 个不同入口和 4,203,560 字节正文。区间内的对齐间隔共 23,544 字节。

另有 8 个未被应用引用的模板实例，分别来自会话条目和地址结构的填充与移动、正则表达式的分组与字符对处理。这些名称按首段 `_Myptr` 的规则逐一验证。例如，`00414770` 有三个 58 字节的算法实例。子集链接必须保留三个独立的完整函数，应用只保留 `_Unchecked_move_backward`，两个未用的辅助函数不能在应用映射表中出现。核对保留的正文时使用它在新映像中的实际地址。未用名称和折叠的副本都不增加正文覆盖率。

[顺序检查](../tools/text_layout.py)按地址排序后依次提取区间内所有函数及别名，要求每个入口紧接前一个函数按 16 字节对齐后的末尾。VC8 LINK 在首段后依次排入这些区间，每段开头也对齐到 16 字节。预期位置等于区间在此次链接中的起点加上函数在原区间内的偏移。`application.map` 先单独验证首段的绝对地址，再按这个布局核验完整顺序、节内偏移、提供方和折叠关系。指定区间之外的代码仍参加链接。

`CharacterEx::DecodeCommands` 从原版的 `00487020` 排到 `0047f690`，`WinMain` 从 `007fb590` 排到 `007ddb40`。此后还核对图像、音频、标准库和正则表达式匹配器等区间。VC8 x86 的 `/ORDER` 会为 C 函数添加前导下划线，所以顺序文件写 `WinMain@16`、`sinf` 和 `fabsf`，映射表中核对的仍是 `_WinMain@16`、`_sinf` 和 `_fabsf`。

VC8 在映射表中列出了 80 个位于父函数正文内部的 `__catch$` 标号。检查器从选中的 COFF 函数节读取每个静态标号的偏移，再核对映射表中的绝对位置、节内位置和所属对象。标号随父函数移动，不单独写入顺序文件。对于 `0042d010` 的两种双端队列插入函数和 `0083be00` 的三种向量插入函数，LINK 会把同一地址的静态标号都归给保留的那份代码。检查器先核对每个公开名称及其来源，再要求参与折叠的函数具有相同的标号编号和偏移，整组静态标号只能来自其中一个对象。`effect_manager.obj` 中四种 `CEffectManager` 的向量删除析构名由 COFF 弱外部记录指向对应的标量删除析构函数，因此[地址表](../config/battle.csv)只需登记实际函数。次要基类的四个调整函数仍按各自完整的 8 字节核验。

`make check-link` 在删除临时映像前，直接核对 LINK 生成的 `.text` 节中 2,994 处对齐间隔。原版首段 41 处共 329 字节，含末尾对齐。其余 183 个区间内部有 2,953 处，共 23,544 字节。原版和重建映像的这些字节均为 `0xCC`。`make check-records` 不需要原版文件，仍检查实际生成的映像。不同区间紧凑排列后新增的间隔没有对应的原版范围，不参与这个统计。`0084bbba` 到 `0084bbc0` 的 6 个字节属于 `RtlUnwind` 的导入跳板，因此两边的正则表达式和 Ogg 函数分成两个区间。对齐字节单独报告，函数覆盖率保持不变。

区间之间的原始距离尚待恢复。例如，原版的 `std::list<unsigned>::erase` 和 `std::list<int>::erase` 分别位于 `00402970` 和 `0057a500`，当前应用链接会折叠两者。因此相邻区间分别在 `0057a4fa` 结束、在 `0057a560` 开始。相对位置检查不增加正文覆盖率，最终地址、对齐内容和整文件仍由 `make check-exe` 验证。

## 动态初始化

[全局初始值](../config/metadata/initializers.csv)核对 27 个完整输入节的 59 个 C++ 构造指针，共 236 字节。原表从 `008572d8` 起有 60 项。前 51 项到 `008573a0` 的三角函数表为止，缺少 `008573a4` 一项，随后 8 项从 `008573a8` 的系统对象排到 `008573c4` 的套接字锁。内部标签用 `literal+N` 表示在所属输入节中的偏移，重叠部分只计一次。

原版指针可确定构造顺序。重建选择以下 VC8 分组来实现该顺序，无法从原版推断原作者使用过哪些编译指令。

| LINK 子节 | 指针数 | 对象顺序 |
| --- | ---: | --- |
| `.CRT$XCU` | 55 | 从系统卡片纹理到 INI 文件。启动优化组依次放入音效管理器、音频流管理器、纹理管理器、应用和调色板 |
| `.CRT$XCV` | 1 | 图形设备 |
| `.CRT$XCW` | 1 | 声音设备管理对象 |
| `.CRT$XCX` | 2 | 帧计时器、套接字锁 |

启动优化组同时生成 `.CRT$XCU`、`.CRT$XCV` 和 `.CRT$XCX`，声音设备管理对象由独立的[声音模块](../src/sound/device_lifetime.cpp)生成。后面三个子节使用 `#pragma init_seg`。自定义子节名会触发 VC8 的 C4075 提示。LINK 按子节名排序，同一子节中再按对象文件的输入顺序排列。计时器因此在两种设备的清理函数均已登记后启动，退出时先停止计时器。输入组先编译设备生命周期，再编译输入法，单独编译与合组时均保留两者的顺序。

[构造指针检查](../tools/cpp_initializers.py)分别核对两个链接结果。每个输入节必须是只读指针数组，元素通过 `DIR32` 直接引用同一对象文件中的私有构造入口。检查器按输入和子节顺序收集各节，从 MAP 的静态符号区核对提供者和地址，再读取临时映像中 `___xc_a` 与 `___xc_z` 之间的实际指针。各子节在虚拟地址和文件位置上都必须紧邻，长度与输入对象一致。无原版的 `check-records` 通过已验证摘要核对已登记位置的重定位结果，两次 LINK 仍须直接验证全部已生成指针。

构造入口的代码顺序单独核对。所有构造入口都在 `.text$yc`，顺序由输入文件与文件内的 COFF 节号决定，和指针的阶段分组无关。每个代码节都须独占一个私有入口，MAP 中的位置和长度须与全部参与链接的代码节一致。工具同时核对链接映像两入口之间的 `CC` 对齐字节。有原版时还逐字节核对已登记入口之间不足 16 字节的对齐区间。原址间隔跨过下一个对齐边界时另起一段，不推断中间的内容。代码长度、实链对齐量和两者共有的对齐量分别列出，均不重复计入覆盖率。

应用链接按已登记的构造指针顺序排列对应的完整对象，并保留其他对象之间的相对顺序。默认插入点是原表第一项所在的对象。若某个选定的 COMDAT 在其他对象里也有定义，插入点会提前，以保留选定提供者的优先级。若两种顺序冲突，检查立即失败。强制选择提供者的子集链接保持原有模块顺序，只计算参与本次链接的对象。

应用链接从表首起 51 个构造入口的相对位置与原版一致。当前没有为缺少的入口预留空位，所以后 8 项在临时映像中均提前 4 字节。这 8 项核对相互顺序和原版在各自地址上的内容。最终地址和整份文件仍由 `make check-exe` 验证。

[菜单资源](../src/input/menu_assets.cpp)按原版顺序定义 14 个有动态初始化的全局对象，从对话框字体到两组齿轮。共用句柄表的 128 个元素随[角色与天气表](../src/game/table_lifetime.cpp)一起初始化。角色通用动作数据先于索引和纹理，系统卡片表先于卡片字体。

VC8 为每个有动态初始化的全局对象生成入口，放进 CRT 的初始化表，并在构造成功后登记退出函数。下表分开列出源码定义的构造函数与编译器生成的入口。地址按日文版 1.10a 的虚拟地址记录。

| 对象 | 构造函数 | 动态初始化 | 退出函数 |
| --- | --- | --- | --- |
| [渲染器](../src/startup/renderer_state.cpp) | 内联设置深度比较函数 | `00855130` | `00855970` |
| [音效管理器](../src/startup/audio_state.cpp) | `00401880` | `00855140` | `00855980` |
| [音频流管理器](../src/startup/audio_state.cpp) | `004035d0` | `00855160` | `00855990` |
| [纹理管理器](../src/startup/textures.cpp) | `004052a0`（句柄池） | `00855180` | `008559a0` |
| [应用](../src/startup/application.cpp) | `00407870` | `008551c0` | `008559b0` |
| [调色板](../src/startup/palette.cpp) | 静态清零 | `008551e0` | `00855a00` |
| [系统目录](../src/io/system.cpp) | 清空目录字符串 | `00855220` | `00855a30` |
| [配置文件](../src/io/ini.cpp) | 清空路径字符串 | `00855290` | `00855a60` |
| [图形设备](../src/startup/graphics.cpp) | `00414dd0` | `008552c0` | `00855a70` |
| [声音设备](../src/sound/device_lifetime.cpp) | 登记退出函数 | `008552e0` | `00855a80` |
| [帧计时器](../src/startup/frame_timer.cpp) | `004190a0` | `008552f0` | `00855a90` |
| [网络引用计数锁](../src/startup/network_state.cpp) | 内联初始化临界区 | `00855310` | `00855aa0` |
| [系统卡片纹理](../src/startup/battle_state.cpp) | 空向量 | `00855330` | `00855ad0` |
| [系统卡片表](../src/startup/battle_state.cpp) | 空映射 | `00855340` | `00855ae0` |
| [卡片字体](../src/startup/battle_state.cpp) | 调用 `CFont` 构造函数 | `00855380` | `00855ac0` |
| [相机](../src/battle/camera.cpp) | `00428df0` | `008553a0` | 无 |
| [曲目路径](../src/sound/track_state.cpp) | 空字符串 | `008555c0` | `00855bb0` |
| [通用角色动作数据](../src/battle/pattern_state.cpp) | 空双端队列 | `008558c0` | `00855f70` |
| [通用角色动作索引](../src/battle/pattern_state.cpp) | 空映射 | `008558d0` | `00855f30` |
| [通用角色纹理](../src/battle/pattern_state.cpp) | 空向量 | `00855910` | `00855ef0` |

这些条目覆盖各对象的初始化和清理。整份程序的 CRT 表顺序、节布局和退出顺序仍需在最终链接时核验。[应用框架](framework.md) 另行说明窗口创建、图形初始化和消息循环。

## 资源归属

`g_Application` 的当前场景与待切换场景初始均为空，运行标志为真。成员对象各自构造，包含应用设置、场景列表、临界区和线程。全局静态存储在动态初始化前已清零，不能据此推断栈上临时对象的所有成员也会清零。

`g_System` 和 `g_Ini` 的构造函数只调用 `strcpy_s` 写入空字符串。两条退出路径各自保留一个空析构函数。声音设备的退出函数直接调用 [ReleaseSoundDevice](../src/sound/direct_sound.cpp)，依次释放监听器、主缓冲区和设备，每释放一个接口就清空对应指针。[离线测试](../tests/sound/sound_test.cpp)用模拟接口检查顺序和重复清理。

`g_TextureManager` 内的 [CHandleManager](../src/core/handle_manager.h) 在构造时把代次置零。其析构函数 `00405370` 清理槽位容器、代次表、空闲列表和同步对象。纹理自身的引用计数由图形模块处理。

`g_Palette` 的色深和颜色指针初始为零。`008551e0` 只登记退出函数，`00855a00` 在颜色指针非空时释放存储。应用测试使用自行分配的缓冲区覆盖这个退出分支。

`g_GraphicsDevice` 先构造临界区及恢复监听器列表，再清空 Direct3D 接口、设备和交换链指针。析构函数 `00414e60` 调用 `GraphicsDevice::Shutdown`，然后释放监听器列表与临界区。正常退出时，应用在窗口关闭阶段也会调用同一个清理函数。

[应用测试](../tests/framework/application_test.cpp) 检查全局图形设备的初始状态与清理调用顺序。单独测试绘制和资源时使用[隔离的设备对象](../tests/graphics/test_device.h)，便于在各个测试中控制模拟接口的生命周期。

`g_SoundManager` 分别构造波形和音效句柄池、32 个普通通道和 32 个空间通道。`g_Streams` 的构造函数先建立工作线程对象、临界区、缓冲区池和三条队列，最后清空事件句柄和运行标志。[启动检查](../tests/framework/audio_checks.h) 验证应用初始化前通道尚未绑定设备，工作线程尚未启动。两个管理器分别由 `00401910` 和 `004036a0` 析构，缓冲区的所有权见[音频流](sound.md)。

[网络引用计数锁](../src/startup/network_state.cpp)保留到 CRT 退出。最后一个会话停止时才释放套接字库，参见[会话清理](game.md#会话清理)。

## 默认状态与容器

`g_Renderer` 的深度比较函数初始为 `D3DCMP_LESSEQUAL`，深度测试和写入开关仍为零。纹理默认保留一个层级，起始层级为零。`Camera` 的构造函数只返回当前对象，场景初始化时再绑定角色坐标。

[启动状态测试](../tests/startup/state_test.cpp) 检查图形、卡片、天气、相机和音频指针的初始值，写入卡片表、纹理向量和曲目路径后交由 CRT 清理。[动作数据测试](../tests/battle/pattern_test.cpp) 和[曲目测试](../tests/sound/track_test.cpp) 分别使用正式的全局容器，覆盖加载、访问和清空。

## 帧计时线程

帧计时器在进入应用主循环前就启动。初始间隔为 16 毫秒，额外延迟为零。构造函数调用 `timeBeginPeriod(1)`，启动 `TickThread` 并请求 `THREAD_PRIORITY_TIME_CRITICAL`。每次注册都会取得一个独立的自动复位事件。

析构函数 `004191a0` 先清除运行标记并等待工作线程退出，再进入临界区，逐个置位并关闭事件，清空列表后离开临界区。调用者不能在这里再自行关闭已登记的事件。

[帧计时测试](../tests/framework/timer_checks.h) 在入口处检查 CRT 启动的线程，注册两个事件并限时等待它们同时到达。随后停止线程，用 4 毫秒间隔与 2 毫秒的一次性延迟重启，检查延迟清除和事件自动复位。测试进程显式调用 `timeEndPeriod(1)` 平衡自己的请求。计时器析构函数只执行原版已确认的清理操作。

## 构建与复现

启动组与设置、临界区、线程共用部分源文件。构建器根据所选模块决定它们进入哪个对象，详见[匹配流程](matching.md)。同时选中下列模块可核对跨模块内联和各个动态初始化入口。

```sh
make match MODULES="core framework startup"
python tools/test_cpp.py --module framework --test application_test
python tools/test_cpp.py --module startup --test state_test
```
