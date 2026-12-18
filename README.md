# 小车实验室 · STM32F103 与 HAL

**整理与发布 · [老实人w](https://github.com/laoshirenw)**　｜　20 课互动讲义 · 12 个分步实验 · 1 套整车工程

手机发出一个字节 `01`，两只车轮为什么会转？从第一课开始，跟着串口接收、主循环和定时器，一步步找到控制车轮的代码。没有开发板也能在浏览器里回放指令、切换循迹探头、计算 PWM 和模拟超声波计时。

**[下载完整 ZIP](https://github.com/laoshirenw/STM32-CarStudy/archive/refs/heads/main.zip)**　·　[在线阅读 20 课讲义](CarLab/课程讲义.md)　·　[版权与使用声明](LICENSE.md)　·　[配图出处与第三方许可](THIRD_PARTY_NOTICES.md)

## 新增实战复盘

打开离线课件，点击「实战复盘」可直接进入第 18～20 课。

| 课次 | 实验 | 对照源码 |
| --- | --- | --- |
| 18 · 误停 | 对比单帧异常和连续异常，观察同侧探头交替见线后何时恢复行驶 | [Track 与 RecoveryPattern](CarCheck/App/drive.c#L223) |
| 19 · 过弯 | 对比入弯后 20 ms 和 80 ms 的输出，观察搜线时越过黑线后怎样纠偏 | [CornerStep](CarCheck/App/drive.c#L152) |
| 20 · 转角标定 | 比较每段右转 600 ms 和新版 360 ms 的差别，再记录三次实测角度，比较中位数 | [AVOID_SPIN_MS](CarCheck/App/drive.h#L29) · [边界测试](CarCheck/Tests/navigation.c#L14) |

## 怎么开始

1. 下载并解压整个仓库，双击根目录的 **`小车实验室.html`**。课件可离线使用。保留同级工程目录，方便从课件跳转到源码。
2. 打开第 1 课，回放一次前进、换挡和停车。展开 [Check_Step](CarCheck/App/check.c#L306)、[Manual](CarCheck/App/drive.c#L38) 和 [Motor](CarCheck/App/board.c#L19)，对照两轮输出。
3. 想自己写代码，先做 [CarLab 的闪灯实验](CarLab/README.md)。要检查整车，先读 [CarCheck 接线和停车说明](CarCheck/README.md)。第 17 课有实验编号对照表。

课件的进度和笔记保存在当前浏览器。换设备、移动文件或清理浏览器数据前，请先复制重要记录。点击 GitHub 源码链接需要联网。

## 选对工程

| 目录 | 用途 | 入口 |
| --- | --- | --- |
| [CarLab](CarLab/) | 从点灯、串口、PWM 开始，逐步加入舵机、测距、循迹和避障 | [练习单](CarLab/README.md) · [选择 LAB](CarLab/App/lab.h) · [主循环](CarLab/App/lab.c) |
| [CarCheck](CarCheck/) | 整车版，含蓝牙遥控、三挡调速、循迹、避障、OLED 和看门狗 | [操作说明](CarCheck/README.md) · [命令与参数](CarCheck/App/check.h) · [控制逻辑](CarCheck/App/drive.c) |
| [Tests](Tests/) | 在电脑上测试 CarLab 的控制逻辑和模拟串口会话 | [运行方法](Tests/README.md) · [逻辑检查](Tests/check.c) · [模拟会话](Tests/session.c) |

20 课以 **CarCheck** 为准。CarLab 的 LAB 编号和课号不一一对应。两个工程的命令超时、状态编号和丢线处理也有差别。

> [!WARNING]
> **CarCheck 在蓝牙断开后可能继续行驶。** 普通行驶和自动模式命令 `01`～`06` 会保持生效。松手发出的 HEX 字节 `00` 如果丢失，车辆可能不停。首次调试请先断开电机电源核对接线，再架空车轮测试停车，确保能随时切断电机供电。请勿在行驶时打断点。

## 编译

目标为 STM32F103C8T6。准备 CMake 3.22 或更高版本、Ninja 和 GNU Arm 嵌入式工具链，将它们的 `bin` 目录加入 PATH。以下命令在仓库根目录执行，只进行编译和链接。

```sh
cd CarLab
cmake --preset Debug
cmake --build --preset Debug
cd ../CarCheck
cmake --preset Debug
cmake --build --preset Debug
```

- 两个工程分别在自己的 `build/Debug/` 下生成 ELF。CarCheck 还会生成 HEX、BIN。
- CarLab 默认运行 LAB 1。要切换到 LAB 6，在 `CarLab` 目录运行 `cmake --preset Debug -DCAR_LAB=6` 再构建。用 `cmake --preset Debug -UCAR_LAB` 清除覆盖值，恢复由 `lab.h` 选择。
- 用 VS Code 时，请直接打开其中一个工程目录。随附任务使用 Windows 下的 STM32Cube 工具路径。版本不同时可修改该工程的 `.vscode/tasks.json`，或使用上面的命令。

## 验证范围

**实车验证**　老实人w 已在实车上验证 CarCheck 的蓝牙遥控、三挡调速、循迹、避障和 OLED 显示。换车或更换模块后，请重新核对供电、电机方向、传感器极性和制动距离。

**本次发布复测**　在电脑上使用 CMake 4.4.3、Ninja 1.13.2 和 Arm GCC 15.3.1 完成 CarCheck 和 CarLab 全部 12 个 LAB 的 Debug 构建。MSVC C11 运行的 [234 项整车导航断言](CarCheck/Tests/navigation.c)、47 项练习逻辑检查和一组模拟串口会话均通过。详见 [测试记录](Tests/README.md)。本次复测未上车测量新参数对应的转角。

## 使用和联系

© 2026 老实人w。对本人有权授权的内容，允许个人非商业学习和实验，保留其他权利。转载、另行发布或商用前，请通过 [GitHub Issues](https://github.com/laoshirenw/STM32-CarStudy/issues) 联系并取得许可。第三方代码和图片按各自的权利声明处理。
