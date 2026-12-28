# 全局对象的构造与析构

[地址登记](../config/startup.csv) · [源码](../src/startup) · [应用测试](../tests/framework/application_test.cpp)

VC8 为每个有动态初始化的全局对象生成入口，放进 CRT 的初始化表，并在构造成功后登记退出函数。下表分开列出源码定义的构造函数与编译器生成的入口。地址按日文版 1.10a 的虚拟地址记录。

| 对象 | 构造函数 | 动态初始化 | 退出函数 |
| --- | --- | --- | --- |
| [纹理管理器](../src/startup/textures.cpp) | `004052a0`（句柄池） | `00855180` | `008559a0` |
| [应用](../src/startup/application.cpp) | `00407870` | `008551c0` | `008559b0` |
| [调色板](../src/startup/palette.cpp) | 静态清零 | `008551e0` | `00855a00` |
| [图形设备](../src/startup/graphics.cpp) | `00414dd0` | `008552c0` | `00855a70` |
| [帧计时器](../src/startup/frame_timer.cpp) | `004190a0` | `008552f0` | `00855a90` |

这些条目覆盖各对象的初始化和清理。整份程序的 CRT 表顺序、节布局和退出顺序仍需在最终链接时核验。[应用框架](framework.md) 另行说明窗口创建、图形初始化和消息循环。

## 资源归属

`g_Application` 的当前场景与待切换场景初始均为空，运行标志为真。成员对象各自构造，包含应用设置、场景列表、临界区和线程。全局静态存储在动态初始化前已清零，不能据此推断栈上临时对象的所有成员也会清零。

`g_TextureManager` 内的 [CHandleManager](../src/core/handle_manager.h) 在构造时把代次置零。其析构函数 `00405370` 清理槽位容器、代次表、空闲列表和同步对象。纹理自身的引用计数由图形模块处理。

`g_Palette` 的色深和颜色指针初始为零。`008551e0` 只登记退出函数，`00855a00` 在颜色指针非空时释放存储。应用测试使用自行分配的缓冲区覆盖这个退出分支。

`g_GraphicsDevice` 先构造临界区及恢复监听器列表，再清空 Direct3D 接口、设备和交换链指针。析构函数 `00414e60` 调用 `GraphicsDevice::Shutdown`，然后释放监听器列表与临界区。正常退出时，应用在窗口关闭阶段也会调用同一个清理函数。

[应用测试](../tests/framework/application_test.cpp) 检查全局图形设备的初始状态与清理调用顺序。单独测试绘制和资源时使用[隔离的设备对象](../tests/graphics/test_device.h)，便于在各个测试中控制模拟接口的生命周期。

## 帧计时线程

帧计时器在进入应用主循环前就启动。初始间隔为 16 毫秒，额外延迟为零。构造函数调用 `timeBeginPeriod(1)`，启动 `TickThread` 并请求 `THREAD_PRIORITY_TIME_CRITICAL`。每次注册都会取得一个独立的自动复位事件。

析构函数 `004191a0` 先清除运行标记并等待工作线程退出，再进入临界区，逐个置位并关闭事件，清空列表后离开临界区。调用者不能在这里再自行关闭已登记的事件。

[帧计时测试](../tests/framework/timer_checks.h) 在入口处检查 CRT 启动的线程，注册两个事件并限时等待它们同时到达。随后停止线程，用 4 毫秒间隔与 2 毫秒的一次性延迟重启，检查延迟清除和事件自动复位。测试进程显式调用 `timeEndPeriod(1)` 平衡自己的请求。计时器析构函数只执行原版已确认的清理操作。

## 构建与复现

启动组与设置、临界区、线程共用部分源文件。构建器根据所选模块决定它们进入哪个对象，详见[匹配流程](matching.md)。同时选中下列模块可核对跨模块内联和各个动态初始化入口。

```sh
make match MODULES="core framework startup"
python tools/test_cpp.py --module framework --test application_test
```
