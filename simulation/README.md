# BrakeSync SIM V0.1 — SIL / PIL

基线 7a20610。专用 PIL 构建只初始化时钟、UART1、pTMR时基，不初始化LCD、BMA510、按键、DFlash、ADC、PWM、功率或BLE。默认产品构建不改变 main，模拟入口不能从产品串口命令打开。必须物理隔离功率负载。切回原产品固件才能恢复LCD/按键运行；混合真实HMI和模拟输入是后续阶段，不以本轮代替。

## 使用（Windows）

从 firmware 仓库根目录执行：
- `cmake --preset gcc-debug -B build/gcc-pil -DBRAKESYNC_PIL=ON`
- `cmake --build build/gcc-pil --clean-first`
- 只烧录 build/gcc-pil/output/BrakeSync_PIL.hex，原产品配置不变，禁止全片擦除及擦DFlash。
- 关闭串口终端，使用现有USB_UART COM13（以实际端口为准）115200 8N1。
- Python 环境需已有 tkinter；PIL 唯一第三方依赖 pyserial（若未安装，`python -m pip install pyserial`，不安装新编译器）。
- `python simulation/gui.py`；选择端口、工况、算法、重量档/等级、车辆质量，Run simulation。7秒虚拟时间，实际耗时由USB串口决定。
- CLI：`python simulation/lab.py --port COM13 --scenario normal --mode 0 --csv build/simulation/normal.csv`
- SIL Linux CI：`python3 simulation/test_lab.py`；本地有原生cc才执行 `python simulation/lab.py --build-host build/simulation/sim_host`，再用 --host 替代 --port。
- 原产品恢复：`cmake --preset gcc-debug -DBRAKESYNC_PIL=OFF -DBRAKESYNC_LCD_HARDWARE_SPI=ON`，clean build并烧录原 BrakeSync_Base.hex，保留DFlash。

## 合同（固定小端、10ms虚拟步长、CRC16-CCITT-FALSE）
请求32字节：A5 5A、version=1、op(0 reset/1 step)、seq u32、tick u32、XYZ i16 mg、supply/output/current u16 mV/mV/mA、flags u8、weight/level/mode u8、reserved u16=0、CRC u16。flags bit0 raw brake、1 acceleration present、2 brake quality、3 electrical quality、4 saturation、5 omit sample (仅bit1清除时使用，不注入显式fault)。reset seq/tick=0，step严格递增序号及10ms，重量/等级/算法会话内不变。mode0直接纵向比力，mode1冻结基线相对量。安装固定+X，非方向识别。响应40字节：5A A5、version、status(0 step/1 reset/2 reject)、seq/tick、filtered XYZ、projection、relative i16 mg、minimum/proportional/target/request/faults u16、quality/phase/relative_valid/mode u8、execution_ms u16、CRC。拒绝必须RESET。PIL 200ms无接收重置；单帧握手不做自动重发，遇错误停止并重新开始。固定帧缓冲、非阻塞字节轮询；不证明100Hz硬实时接收。exec_ms为1ms粒度算法耗时，SIL为0。

故障位：1协议、2加速度不可用、4Brake质量、8电气质量、16合成电压范围、32合成电流超限、64事件相对量不可用。电压9..16V、30A及输出电压差500mV只为合成测试阈值，不是产品规格。清零和等待释放是隔离候选，不是量产故障处置。相对量不是车辆真实减速度。直接法不声称识别停车或倒车。无独立车速/坡度输入给控制器。真实算法用Acceleration、BrakeInput、MotionObserver、EventRelative与新增Proportional候选；不把不可信比力伪装成旧BrakeSession的可信减速度。起始参与/增益/动态限制为合成参数。

## 模型
刚性共同车速，牵引车驾驶员制动力由工况给定，拖挂制动力由上一周期请求改变；真实加速度、坡度、拖钩力仅用于虚拟传感器及评价，不作为控制器额外输入。PWM映射仅Python中 request/10000；虚拟负载1.5Ω、50ms电流时常、150ms运输延迟、150ms力时常、600N/A、0.7附着限制均为明确假设（非竞品或目标硬件实测）。无车轮滑移、停车保持、倒车、独立牵引连接运动、热模型、真实开短路或动态标定；静止后物理结果不具验证意义。闭环用于检验相互作用和评价方法，不能判定实际同步制动性能。开环固定比力用于验证算法。工况normal/light/strong/grade/fault/voltage/coast，CSV记录每步真实C输出和模型量；没有伪造C输出。参数依据及适用限制见 docs/i3-motion-control-study.md、docs/research/brake-control/README.md。

## 现场验收
1. CI通过、独立PIL构建及镜像检查，保留原固件与DFlash；烧录验证，复位。
2. GUI normal/direct/closed，700帧无协议错误，制动期间有非零请求，释放后逻辑请求0；检查CSV。
3. coast全程0；fault与voltage故障期间请求0，未释放不恢复；grade比较direct和relative，不将差值当实车结论。
4. normal/open选择300mg；改变等级1、5、10重新运行；对比曲线与请求。闭环对照normal/light/strong。核对exec_ms和通信失败，不以单次成功证明硬实时。
5. 恢复默认产品固件，验证原LCD/按键/自动保存/BMA510。PIL未涉及物理输出，禁止接制动器。

## 下一阶段
实际HMI混合PIL、独立实时接收压力测试、完整故障合同、参数扫描/理想参考对照、虚拟安装方向/噪声/量化、电气负载异常与停车倒车策略；须逐项验证。此版本不是完整产品算法或完整HIL。

## 批量比较和记录

`python simulation/lab.py --port COM13 --suite build/simulation/suite` 依次完成7个场景×3个模式（不施加虚拟拖挂制动力基线、直接法、相对法），各场景700步，输出summary.csv与逐步CSV/JSON。基线仍运行C算法，仅在Python模型中将执行量置0，用于对比物理响应。批量模式固定默认质量/速度，--weight/--level有效。JSON记录源码checkout、指标和模型版本；CLI记录参数，串口协议不能认证烧录SHA，仍以烧录记录为准。roundtrip_ms含USB/PC延迟，不等于MCU算法耗时；exec_ms为目标1ms粒度统计。比较峰值压缩/拉伸、制动中平均绝对拖钩力、请求起始延迟、故障帧和闭环实际输入变化；没有量产阈值，不凭合成模型判定优劣或实车合格。CI对全部60档级组合检查固定输入下等级单调性、闭环与无拖挂制动基线差异及协议异常。
