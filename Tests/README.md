# 本机验证记录

**整理与发布 · 老实人w**　｜　[项目首页](../README.md) · [使用声明](../LICENSE.md) · [资料来源](../THIRD_PARTY_NOTICES.md)

本课用 CubeMX 6.17.0 和 STM32Cube FW_F1 V1.8.7 生成底层代码。12 个档位使用 GNU Arm 工具链分别编译与链接。以下是 Debug 构建的链接器结果，RAM 只是链接占用，未测实车运行时栈深。已在单独副本中按 VS Code 的 tasks.json 参数运行默认配置与编译，得到 build/Debug/CarLab.elf。网页用本机浏览器在桌面和手机宽度做过离线交互检查。

|LAB|Flash / B|RAM / B|
|---|---|---|
|1|12948|1928|
|2|15908|2416|
|3|16420|2416|
|4|17172|2416|
|5|17348|2416|
|6|17336|2416|
|7|17792|2424|
|8|17920|2424|
|9|19364|2432|
|10|19880|2440|
|11|20008|2432|
|12|20700|2440|

## 电脑逻辑测试

用本机 MSVC C11 跑过 47 条检查和一组模拟串口会话。第一组覆盖命令、驱动方向、脉宽、回绕、距离、转角和避障状态转换。第二组用模拟 HAL 检查超时、停车优先、串口错误处理和模式切换。它们不能验证真实串口硬件、中断延迟、供电或引脚接线。

在 Visual Studio 的开发者命令提示符进入解压后的 Tests 目录，用默认参数复测。以下程序只面向电脑，不能加入 STM32 目标。

~~~text
cl /nologo /std:c11 /utf-8 /I../CarLab/App check.c ../CarLab/App/drive.c /Fe:check.exe
check.exe
cl /nologo /std:c11 /utf-8 /DLAB=12 /Ifake /I../CarLab/App session.c ../CarLab/App/drive.c ../CarLab/App/lab.c /Fe:session.exe
session.exe
~~~

上述电脑测试不涉及烧录。第 14 课的 FreeRTOS 任务划分属于设计练习，不计入构建结果。

## 实车验证与发布复测

老实人w 已在实车上验证过 CarCheck 的蓝牙遥控、三挡调速、循迹、避障和 OLED 显示。本次发布复测在电脑上完成，未测量新参数对应的实车转角。实车结论只针对测试所用车辆。更换硬件后请重新检查供电、方向、制动距离、探头黑白极性、OLED 型号和舵机端点。

发布复测使用 Arm GCC 15.3.1，CarCheck 的 Debug 构建占用 Flash 24924 B、RAM 2672 B。CarLab 的 12 个 LAB 构建结果与上表一致。MSVC C11 测试分别输出 `PASS 47 checks` 和 `PASS session`。本次复测未连接开发板。

CarCheck 的 [导航测试](../CarCheck/Tests/navigation.c) 也通过了 234 项断言，覆盖单帧异常、同向恢复、出弯确认、越线纠偏、回波重试和分段右转。[编译和运行说明](../CarCheck/README.md) 见文末的验证范围。
