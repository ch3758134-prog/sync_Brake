# EVB Q64 Rev.A 全模块联调资源规划

基线 firmware@6a76707。依据 RM-YTM32B1LE0-Q64-EVB-REVA V1.0 印刷页1–5、9–12，YTM32B1LE0x Rev.2.0 表31 页30–32、仓库 BoardCfg 与 SDK 1.5.0。仅评估板联调分配，不代表量产板。新增模块不拆除已验证 LCD 接线。

## 固定与预留

| 用途 | 外设 / MCU | 实际孔位 | 状态 |
|---|---|---|---|
| LCD SCK | SPI2 PTC16 ALT4 | J18-12 上排左6 | 已验证 |
| LCD SDA | SPI2 PTC15 ALT4 | J18-13 下排左7 | 已验证 |
| LCD RESET | PTE10 | J17-4 第2排右 | 保持 |
| LCD CS | PTE5 | J17-5 第3排左 | 保持 |
| LCD A0 | PTE4 | J17-6 第3排右 | 保持 |
| LCD R/G/B | PTE3/PTD16/PTD15 | J17-13/14/15 第7排左/右、第8排左 | 保持 |
| LCD GPIO SPI 回退 | PTB7/PTB6 | J17-11/12 第6排左/右 | 保留，不另分配 |
| BMA510 SCL | I2C1 PTD1 ALT5 | J17-1 第1排左 | 首轮候选 |
| BMA510 SDA | I2C1 PTD0 ALT5 | J17-2 第1排右 | 首轮候选 |
| BMA510 INT1 | PTE9 GPIO | J17-16 第8排右 | 预留，不接 |
| WLT8016 RX | MCU UART2 TX PTA13 ALT5 | J20-7 上排左5 | 预留 |
| WLT8016 TX | MCU UART2 RX PTA12 ALT5 | J20-8 下排左5 | 预留 |
| USB UART | UART1 PTC9/PTC8 ALT2 | 板载 USB；J19-3/4 保留 | 保持 |
| LIN | UART0 PTA3/PTA2 ALT6，PTD2 | J10；J19-15/16/14 保留 | 保留 |
| CAN | CAN0 PTC7/PTC6 ALT5，PTE6 | J6；J20-3/4/5 保留 | 保留 |
| 按键 SW1/SW2 | PTE0/PTE1 | J13；J20-12/11 保留 | 保留 |
| LED | PTD7/6/5 | J14；J18-6/7/8 保留 | 保持 |
| EEPROM | PTD1/PTD0/PTE11 | J8；J17-1/2/3 | 同物理I2C总线 |
| 模拟输入 | PTA1/PTA0 | J15/J16；J20-1/2 | 保留 |
| SWD/RESET | PTA4/PTC4/PTA5 ALT7 | P1；J20-16/14/15 | 保留 |
| PWM/ADC/保护候选资源 | PTB12/13 (eTMR0 CH0/1), PTD4 (eTMR0 FLT3), PTA6/7 (ADC0 SE2/3) | J19-11/10/12/6/5 | 仅保留，不接功率，不确定最终引脚 |

## I2C 资料矛盾

Rev.A §9 将 PTD1/PTD0 ALT5 标为 I2C0；芯片 Rev.2.0 表31 p.30 明确为 I2C1_SCL/SDA。SDK LE0 头文件确认两实例及 I2C1 中断存在。当前 Board_I2cConfig.instance=0 尚未实测，下一次 BMA510 接入改为 instance=1 并验证 SCL、ACK、ID。此文档提交不改变固件源码。板载 AT24C02C 可在地址不同且上拉/电平合适的情况下共享物理总线；确认 J8 跳线、EEPROM 地址、总线静态高电平及等效上拉；不执行 EEPROM 写入，不为验证移除 LCD。BMA510 0x18 (7 bit)，首轮 100kHz。原厂 Figure 45：未用 INT2/CSB 连接 VDD，不能拉低；转接板已有处理则无需外接，未确认电路不得盲接。Figure 1 的 INT2_CONF 步骤须结合实际接线、默认无中断映射处理。INT1 首轮不接，预留 J17-16。

## 电源和线束

J2 2-3 选 3.3V，USB供电时 J1 2-3。VDD_MCU J17-7 (第4排左) 或 J19-9 (第4排右)；VSS J17-10 (第5排右) 或 J19-8 (第5排左)。LCD 当前使用哪一对未回报，不搬移现有线。传感器使用另一对空闲电源孔或同一 3.3V/GND 分配端子；蓝牙未来也经分配端子共地。VREFH/VDDA 不作外围电源。不假定 EVB 供电足以同时承载 RGB、MCU、传感器和 BLE；先确认模块电压、电流、限流和供电裕量，必要时采用经硬件确认的独立稳压供电及共地。蓝牙具体 VCC、串口默认参数、模块引脚及固件未确认，预留信号不等于授权上电。不要改已有 LCD 接线。

## 集成约束

板级统一拥有外设、引脚、时钟和中断分配。BMA510 与 LCD 同时运行，USB UART1 保持诊断；BLE 后续通过 UART2 加入。I2C 总线故障及日志阻塞不得拖停 LCD 或未来制动任务；需测量实际最坏服务时间并根据实际吞吐设计 UART 缓冲。当前不接制动功率、不启用实际输出。最终产品引脚、PWM、ADC、安全链路需依据硬件设计另行确认。
