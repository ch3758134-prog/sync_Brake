# BMA510 + LCD EVB V2 首轮实测

负责人已完成新接线，蓝牙暂不接。LCD J18-9 CS、10 A0、11 RESET、12 SCL、13 SDA、14 R、15 G、16 B；J19-9 VCC、8 GND。BMA510 J17-1 SCL、2 SDA、7 VDD、10 GND；INT1 暂不接，INT2/CSB 未用保持 VDD（转接板已有处理不重复接）。J2 2-3，J8 EEPROM SCL/SDA 如已隔离须确认传感器侧上拉仍存在。上电前确认 3.3V、真实极性、上拉及电流裕量。禁止连接功率输出。

## 启动及输出

UART1 115200 8N1，启动打印 EVB V2、LCD 参数、BMA510 I2C1 和初始化结果。成功即自动每约200ms输出最新有效 XYZ raw 与 mg，N 为自上次报告以来观察到的有效读取数（非传感器样本计数）。100Hz 是传感器设置值；2ms 为轮询最小间隔，LCD、同步 I2C 与 UART 日志均有开销，尚未实测最坏执行时间，不能承诺采样无遗漏。原 LCD 11 命令不变。板载蓝灯主循环约1Hz闪烁；绿灯表示 LCD 软件传输未报错且有新鲜有效加速度数据；红灯表示实际台架 LCD 或传感器故障。模拟 f 不触发红灯。故障时不发布旧样本，LCD 独立继续运行；硬故障排查后复位，不盲目自动重试。蓝牙、EEPROM 写入、制动输出均未启用。

错误 result 枚举：0 OK，1 NO_DATA，2 INVALID_ARGUMENT，3 NOT_READY，4 BUS_ERROR，5 WRONG_ID，6 HEALTH_ERROR，7 CONFIG_ERROR，8 INVALID_DATA，9 TIMEOUT。
bus：0 OK，1 INVALID，2 NOT_READY，3 BUSY，4 NACK，5 TIMEOUT，6 ARBITRATION_LOST，7 ERROR。bus 是最近事务结果；非总线类错误的 bus 可能为0。

## 验收

1. 匹配 V2 固件烧录、校验、复位；确认 LCD 正常显示，蓝灯闪烁。
2. 提供完整启动串口日志。若失败，记录 stage/result/bus，检查 SCL/SDA 静态高电平、INT2 电平和传感器供电；不要随意调地址或实例。
3. 静置观察 raw 和 mg；任意方向静止三轴合成约1g，轴向平放应有一轴约±1000mg，其他轴接近0（未校准）。
4. 逐次缓慢翻转，观察正负方向和各轴响应；不定义产品纵向轴、不将读数当作制动需求。
5. 同时发送 LCD n/e/t/h，确认串口仍有采样输出、页面仍刷新。
6. 记录实际每200ms的 N、异常、LED状态；下一轮做连续性/六面静态/异常与恢复专项。

此版为板级接入与首次实测候选，未宣称实板通过。GCC 为本次构建入口；Keil 工程源码清单尚未同步，不改其烧录调试配置。

## 首轮故障定位补充

实板启动 LCD TX OK、蓝灯闪烁、红灯常亮、绿灯灭；BMA510 INIT ERROR result=04 bus=06（仲裁丢失）。负责人测量 J17-7、1、2 相对 J17-10 均约3.3V。静态高电平不等于动态时序或接线已验证；J8状态、模块端供电/INT2及上拉仍待核实。此提交只增加失败时的阶段、最近访问寄存器、读写方向及 I2C 事务阶段诊断，不改变引脚、时序、重试策略或传感器参数。stage: 00 NONE,01 STARTUP,02 SELECT,03 RESET,04 RESELECT,05 HEALTH,06 INT2,07 CONFIG,08 FIRST_SAMPLE,09 READY,10 SAMPLE。phase: 0 NONE,1 BUS_IDLE,2 WRITE,3 READ,4 COMPLETE。op R 表示寄存器读（含写地址阶段），W 表示寄存器写。phase 表示最近已接纳事务所在阶段，不是逐字节波形；非总线故障时可能显示上次成功事务。无自动重试。根因未确认。

## GPIO I2C 对照验证

负责人实测 VDD/SCL/SDA 静态均约3.3V，要求先测试 GPIO 模拟 I2C。Board_I2cConfig.software_mode=true，仅将同一 PTD1/PTD0 设为 GPIO；SCL/SDA 输出锁存为0，通过方向切换模拟开漏，释放高电平由外部上拉提供。使用固定保守的最小5us半周期延时、实际 SCL 高电平检查、START/重复START/STOP、ACK/NACK、共享期限和仲裁检查，禁止主动推高或盲目恢复脉冲。实际 SCL 频率未测，不称100kHz。原硬件 I2C1 路径保留，设置 software_mode=false 可回退。BMA510 寄存器、ODR、量程、地址、LCD、LED、其他引脚不变。启动明确输出 GPIO I2C，错误保留 stage/reg/op/phase。正常时仍输出 XYZ。若模拟通过，仅说明该路径与当前硬件可通信，需继续分析硬件 I2C 时序；若失败，结合阶段、J8、模块端电压及波形排查。当前仅台架验证，不连接实际制动输出。

## GPIO 空闲检查失败的定位

1a499ee 实板：GPIO I2C INIT ERROR，未执行任何 BMA510 寄存器访问。VDD/SCL/SDA 之前测得约3.3V，但 MCU 实际采样未记录。原厂 Rev.A 表与芯片 Rev.2.0 表31 共同确认 J17-1/2 对应 PTD1/0，GPIO ALT1。此次不更改引脚、地址或设备参数；增加释放后的至少2ms稳定等待及输入/输出/复用回读。仅在空闲电平异常且方向及复用正确时，临时启用内部弱上拉取样，然后恢复无内部上拉；失败仍退出，禁止弱上拉代替外部总线上拉。日志 init=01 参数、02 时钟、03 SCL、04 SDA、05 空闲检查、06 就绪。mux 为SCL/SDA，in/oe/out为输入使能/输出使能/输出锁存掩码，level为初始/稳定后输入掩码，weak/restore为弱上拉/恢复后输入掩码；位0=SCL、位1=SDA，03为均高，FF为未测。正常应 mux=01/01 in=03 oe=00 out=00 level=03/03。弱上拉对照不等于上拉阻值、上升时间或线路连接实测。根因仍待回读和硬件证据确认，LCD及LED策略不变。

## GPIO 首次实测通过与硬件 I2C1 复验

962f286 实板：接入模块时 SDA 曾被 MCU 读低，拔掉模块后 SCL/SDA 均高且地址阶段 NACK，重新插接后 GPIO I2C 初始化、CHIP_ID=0xC0、健康检查和 XYZ 连续读取成功，LCD TX OK。负责人判断为接线接触问题，确切故障点未单独确认。截图静态样本 raw=(75,1372,16053)，mg=(4,83,979)；原200ms报告 N=6～7。此结果为 GPIO 路径首次通信验证，不代表硬件 I2C 或100Hz完整采样通过。

本次 Board_I2cConfig.software_mode=false，恢复原 I2C1 100kHz SDK 驱动，同孔位 GPIO 模拟路径及全部诊断保留，不自动切换。传感器100Hz、±2g、2ms轮询最小间隔、100ms新鲜度阈值、健康检查、LCD、LED、接线均不变。串口报告改为1000ms窗口，减轻同步日志对采样的影响；输出原 XYZ raw/mg/N 及 [ACC TIME] dt=实际窗口毫秒、Hz=有效读取次数/实际窗口时间（四舍五入整数）、readMax=窗口内 Bma510_ReadRaw 调用最大耗时（含无新数据的轮询）、gapMax=相邻有效读取完成时间的最大间隔（包含跨窗口间隔，首次样本不计）。时间统计为1ms分辨率；字段超出显示范围饱和，gapMax=0可表示尚无可比较样本。计数不是传感器逐样本计数，无FIFO；不保证无漏样，不是产品实时性验收。前一窗口输出耗时及LCD、健康检查等开销计入下一实际窗口和跨窗口读取间隔。首轮硬件复验目标为初始化成功、静止与翻转数据合理、有效读取率接近100Hz、观察最大间隔及LCD交互影响。硬件通信仍待实测，实际制动输出保持禁止。
