# 资料来源与第三方许可

**整理与发布 · 老实人w**　｜　[项目首页](README.md) · [版权与使用声明](LICENSE.md)

## 教学参考和配图

本课程参考《STM32F1智能小车资料（PCB版）v1.3》中的课件、模块手册、原理图和标准外设库示例。具体参考文件列在 [讲义](CarLab/课程讲义.md) 各课末尾。第 14 课对照了其中的 `User/main.c` 和 `User/mycontrol.c`。完整原始资料包、PPT、PDF、安装程序和标准库工程未在此重新分发。

[小车实验室.html](小车实验室.html) 共 20 处配图，包含 19 张不同的原图。第 12 和第 20 课使用同一张图。下表按图片内容的 SHA-256 与配套 PPT 中的媒体文件逐一核对，再按幻灯片顺序标注页码。同图出现多次时列出其中一处。配图版权归各自权利人，随课件展示不授予单独使用图片的许可。

| 课次 | 配图 | 来源文件 | 幻灯片页码 | PPT 内媒体文件 |
| --- | --- | --- | ---: | --- |
| 01 | 配套资料中的循迹小车 | 9.四路循迹模块.pptx | 1 | `image1.png` |
| 02 | 原资料的扩展板接口图 | 1.STM32智能小车课程介绍.pptx | 3 | `image4.png` |
| 03 | 扩展板与各模块的连接关系 | 1.STM32智能小车课程介绍.pptx | 3 | `image3.png` |
| 04 | 驱动两侧电机的 TB6612 模块 | 6.TB6612驱动直流电机.pptx | 1 | `image2.png` |
| 05 | 手机经 JDY-31 串口透传到主控 | 8.JDY-31蓝牙模块控制小车移动.pptx | 2 | `image3.png` |
| 06 | TB6612 的方向和 PWM 端子 | 6.TB6612驱动直流电机.pptx | 2 | `image4.png` |
| 07 | 车头转动超声波探头的 SG90 舵机 | 10.SG90舵机角度控制.pptx | 1 | `image2.png` |
| 08 | HC-SR04 的 Trig、Echo 与两个换能器 | 11.HC-SR04超声波测距.pptx | 1 | `image2.png` |
| 09 | 四路红外循迹模块和输出引脚 | 9.四路循迹模块.pptx | 3 | `image8.png` |
| 10 | 原资料中两只中间探头检测到黑线 | 9.四路循迹模块.pptx | 5 | `image11.png` |
| 11 | 原厂示例屏幕 | 7.OLED液晶显示屏显示.pptx | 1 | `image2.png` |
| 12 | 车头的 HC-SR04 由舵机带动 | 11.HC-SR04超声波测距.pptx | 1 | `image1.png` |
| 13 | JDY-31 通过 TXD、RXD 与单片机通信 | 8.JDY-31蓝牙模块控制小车移动.pptx | 1 | `image2.png` |
| 14 | 原 PPT 中的双路电机驱动参考表 | 6.TB6612驱动直流电机.pptx | 6 | `image10.png` |
| 15 | 配套资料中的 ST-Link 下载器 | 3.代码下载.pptx | 1 | `image3.png` |
| 16 | 用黑线和白底校准底盘探头 | 5.功能实现.pptx | 5 | `image12.png` |
| 17 | 原资料中循迹探头的安装高度示意 | 9.四路循迹模块.pptx | 4 | `image9.png` |
| 18 | 从左到右读 X2、X1、X3、X4 | 9.四路循迹模块.pptx | 5 | `image10.png` |
| 19 | 过弯时同时看内侧和外侧探头 | 9.四路循迹模块.pptx | 8 | `image22.png` |
| 20 | 上方舵机转动探头 | 11.HC-SR04超声波测距.pptx | 1 | `image1.png` |

## 固件与工具生成文件

CarCheck 与 CarLab 的 `.ioc` 配置记录了 STM32CubeMX 6.17.0 和 STM32Cube FW_F1 V1.8.7。下表按 [ST 的组件许可清单](https://github.com/STMicroelectronics/STM32CubeF1/blob/master/LICENSE.md) 和各工程随附文件列出。原始文件头和许可文件均保留。

| 组件 | 权利人及许可 | CarCheck | CarLab |
| --- | --- | --- | --- |
| STM32F1 HAL | STMicroelectronics · [BSD-3-Clause 全文](licenses/STM32F1-HAL-BSD-3-Clause.txt) | [HAL 声明](CarCheck/Drivers/STM32F1xx_HAL_Driver/LICENSE.txt) | [HAL 声明](CarLab/Drivers/STM32F1xx_HAL_Driver/LICENSE.txt) |
| CMSIS 内核支持 | Arm Limited · Apache-2.0 | [许可全文](CarCheck/Drivers/CMSIS/LICENSE.txt) | [许可全文](CarLab/Drivers/CMSIS/LICENSE.txt) |
| CMSIS Device STM32F1 | Arm Limited、STMicroelectronics · Apache-2.0 | [器件支持声明](CarCheck/Drivers/CMSIS/Device/ST/STM32F1xx/LICENSE.txt) | [器件支持声明](CarLab/Drivers/CMSIS/Device/ST/STM32F1xx/LICENSE.txt) |

`Core/`、启动文件、链接脚本、工程模板及课件内引用的相关代码包含厂商提供或工具生成的部分。对应部分以原文件头、所附声明和适用的厂商条款为准。项目的个人学习授权不替代第三方许可。STM32、Arm 等名称和商标归各自权利人所有。本项目由个人整理发布，未声称获得厂商背书。

如需补充署名、更正来源或反馈权利问题，请在 [项目 Issues](https://github.com/laoshirenw/STM32-CarStudy/issues) 中提供文件路径或课次。
