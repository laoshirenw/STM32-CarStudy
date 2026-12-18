# 小车实验室 · VS Code 练习单

**整理与发布 · 老实人w**　｜　[项目首页](../README.md) · [使用声明](../LICENSE.md) · [资料来源](../THIRD_PARTY_NOTICES.md)

在 VS Code 里按 `Ctrl+Shift+V` 预览。先读 [20 课讲义](课程讲义.md) 或 [互动课件](../小车实验室.html)。练习工程 CarLab 只有 12 个 LAB，整车工程 [CarCheck](../CarCheck/README.md) 不用切换 LAB。两套程序的状态值、命令超时和丢线处理有差别，实车行为请对照整车源码。

## 打开工程后，先走三步

1. [main.c](Core/Src/main.c) 中找到 Lab_Init 和 Lab_Step，按 F12 看定义。前者只执行一次，后者一直重复。生成的 GPIO、USART1、TIM2～4 初始化都在前面。
2. 打开 [lab.c](App/lab.c)，搜索 `if (LAB == 3)`。先看它后面的闪灯分支。若 F12 暂时不能跳转，先生成 `build/Debug/compile_commands.json`，再重载 VS Code 窗口。
3. 阅读对应课的原理，先在练习副本里写，再对照源码。**不要在行驶时打断点。** CPU 停下后，硬件定时器可能继续输出。断开驱动电源再调试。观察串口时要注意，停在断点期间不会继续执行主循环。

## 每个 LAB 完成一个小改动

打开 [lab.h](App/lab.h) 修改 LAB，默认 1。若 CMake 显式设置了 CAR_LAB，编译定义优先。按 Ctrl+Shift+B 编译。下载前请将车架空，确认供电和接线。设计题不需要修改 LAB。

|LAB|看哪里|先做再核对|配套课件与整车函数|
|---|---|---|---|
|01|[lab.c](App/lab.c) 的 led_tick|把翻转周期改到 125 ms。计时 2 秒，应该有 8 个完整亮灭周期。|[第 2 课](../小车实验室.html#l2) · `MX_GPIO_Init`|
|02|[lab.c](App/lab.c) 的 Print|令串口每 1 秒打印一次，灯仍每 500 ms 翻转。在串口助手启用时间戳核对。|[第 3 课](../小车实验室.html#l3) · `Check_Step`|
|03|[lab.c](App/lab.c) 的 rx、latest、received|在不接电机时用 HEX 分别发 01、31、00。解释为什么第 2 个字节让灯灭。|[第 5 课](../小车实验室.html#l5) · `ReadCommand`|
|04|[tim.c](Core/Src/tim.c) 与 [lab.c](App/lab.c)|断开驱动电源。设左右占空比为 25%、75%，写出 CCR2 = 1800、CCR1 = 5400，测周期是否共为 200 μs。|[第 6 课](../小车实验室.html#l6) · `Board_Start`|
|05|[board.c](App/board.c) 的 Motor|纸上推演左 1800、右 −3600，算出 PB5～PB8 为 0101。再用电机断电的调试板核对。|[第 6 课](../小车实验室.html#l6) · `Motor`|
|06|[drive.c](App/drive.c) 的 Pulse|先算 45° 和 135°，应为 100 和 200。通过串口 03、04 的分支换成这两个角度。|[第 7 课](../小车实验室.html#l7) · `Pulse`|
|07|[board.c](App/board.c) 的 t0、width、echo|用 20 cm 平板测五次。把原始微秒数和厘米数一起记录，区分抖动与固定偏差。不要单步跨越回波。|[第 8 课](../小车实验室.html#l8) · `Range_Step`|
|08|[board.c](App/board.c) 的 Sensors|每次只遮一只探头，找出 X2 和 X1 的实物位置。若实物次序不同，画一份自己的位序表。|[第 9 课](../小车实验室.html#l9) · `Sensors`|
|09|[display.c](App/display.c) 的 row、online|保持串口数据不变，只交换屏幕的距离行和循迹行。数据没变，改的是显示位置。|[第 11 课](../小车实验室.html#l11) · `Display_Step`|
|10|[drive.c](App/drive.c) 的 Track|对 1001、1101、1100、0000 写出下一步动作。从 FOLLOW 进入时依次为直行、右修、右直角候选、故障停车。每个用例单独复位状态。|[第 10 课](../小车实验室.html#l10) · `BridgeGap`|
|11|[drive.c](App/drive.c) 的 Avoid|左右都不超过 20 cm 时进入 FAULT。先在电脑上写一条失败测试，再改 LOOK_R 分支。|[第 12 课](../小车实验室.html#l12) · `CheckSide`|
|12|[lab.c](App/lab.c) 的 ChangeMode|画出 05 扫描中收到 00 的调用顺序。验证不会随后执行后退。|[第 16 课](../小车实验室.html#l16) · `RunMode`|
|选做|[任务划分](../小车实验室.html#l14)|只做设计。列出任务、共享变量、唯一电机控制者，以及每个任务允许的最长阻塞时间。|[第 14 课](../小车实验室.html#l14) · `Avoid`|

## 整车实战复盘

下面三题使用 CarCheck 整车代码。上表 LAB 10、11 的原始练习仍属于 CarLab。

|课次|先预测|再验证|
|---|---|---|
|[18　误停](../小车实验室.html#l18)|行驶中一次 0000 和连续 0000、0110，输出有何不同？|看 [Track 和 RecoveryPattern](../CarCheck/App/drive.c)，再让 1101、1110 交替出现。|
|[19　过弯](../小车实验室.html#l19)|入弯 20 ms 再次看见直线时，是否退出转弯？|把时间拖到 80、90 ms，再比较两次对侧探头见线时的输出。|
|[20　标定](../小车实验室.html#l20)|把每段右转从 600 ms 缩到 360 ms，最多四段共少转多久？|在 [drive.h](../CarCheck/App/drive.h) 找 AVOID_SPIN_MS。纯转动时间少 960 ms。真实角度另测。|

**电脑练习**　打开 [navigation.c](../CarCheck/Tests/navigation.c)，先预测 359 ms 和 360 ms 的动作，再对照 short_right_turns。两者相差 1 ms，足以检查比较条件是否把边界推迟了一拍。实车主循环可能越过这个时刻。

**排查横杠**　打开[第 13 课](../小车实验室.html#l13)，找到 55 ms 和 135 ms 的超声波读数。解释为什么第一次读到 50 cm 时车轮仍为零，为什么 WDG 不能当作喂狗次数。

## 调试时查这张表

- `Ctrl+Shift+B` 只编译。运行和调试中选 `CarLab | ST-Link | Debug`，F5 会下载并停在 main，再按 F5 执行。Shift+F5 结束。此配置沿用本机的 ST-Link 端口 61334，关闭 Live Watch。连接前请按本机的调试器和端口配置核对。
- `.vscode/tasks.json` 使用本机 ST 的 CMake 4.4.3+st.1、Ninja 1.13.2+st.1 和 GCC 15.3.1+st.1。若改装了工具链，同时检查两条任务中的路径与 settings.json 的 query-driver。新环境可使用 PATH 里的对应工具运行 CMake Debug 预设。
- 只读 [CarLab.ioc](CarLab.ioc) 即可查看 CubeMX 配置。重新生成时，App 目录需保留，根 [CMakeLists.txt](CMakeLists.txt) 尾部要继续登记四个源文件和 App 头文件目录。不要在 cmake/stm32cubemx 的自动生成清单里手改。
- `App/drive.c` 不包含 HAL 头文件，可以脱离开发板做 [逻辑测试](../Tests/check.c)。[会话测试](../Tests/session.c) 用 fake 目录模拟 HAL，只在电脑执行。**不能把 Tests 加进单片机工程。**
- 参考工程包含电机方向控制、遥控、直角循迹、避障、舵机和状态显示。原库里的字库、演示绘图、未被主程序调用的接口未逐项移植。舵机、方向、探头高度和阈值须根据实物标定。

## 实验记录

|日期 / 课次|我预测什么|实际看到什么|只改变哪个条件|复测结果|
|---|---|---|---|---|---|
| | | | | |
