/**
 * @file product_bench.h
 * @brief 独立 LCD 产品累计联调入口；真实数据和合成场景严格隔离。
 */
#ifndef VALIDATION_PRODUCT_BENCH_H
#define VALIDATION_PRODUCT_BENCH_H

#include "acceleration.h"
#include "lcd_ui.h"
#include "parameter_store.h"

/** @brief 启动 RAM 参数、空白模拟存储及未接入制动输入。 */
bool ProductBench_Init(void);

/** @brief 启动期绑定持久化后端并加载；失败显式报故障，不回退RAM冒充持久化。 */
void ProductBench_UseStorage(const ParameterStore_Backend *backend);

/** @brief 静置后显式开始诊断基线采集。 */
void ProductBench_Calibrate(void);

/** @brief 仅合成曲线族检查及当前配置虚拟请求计算。 */
void ProductBench_TestCurves(void);

/** @brief 以真实加速度及设备健康更新候选状态，每10ms检查一次。
 * @return true 表示本次已执行真实路径周期检查。
 * @note 未确认安装、无真实制动输入和标定曲线，真实路径不发布非零请求。
 */
bool ProductBench_Run(const Acceleration_State *acceleration, bool sensor_fault, bool lcd_ready, uint32_t now_ms);

/** @brief 从统一参数及真实状态构建 HMI 快照；台架不会显示制动就绪。 */
LcdUi_Model ProductBench_Model(void);

/** @brief 接受隔离功率台架的参数请求；不用于产品运行期配置许可。 */
bool ProductBench_Apply(const LcdUi_Request *request, uint32_t now_ms);

/** @brief 到期的自动提交任务；不表示具备车辆维护许可。 */
bool ProductBench_StorageDue(uint32_t now_ms);

/** @brief 自动提交维护任务；真实产品须提供独立的安全擦写许可。 */
void ProductBench_RunStorage(uint32_t now_ms, bool maintenance_allowed);

/** @brief 选择诊断投影轴；不确认实际车辆安装坐标。 */
void ProductBench_SelectAxis(uint8_t axis, int8_t sign);

/** @brief 独立合成制动场景单次验证，不更改真实输入、参数、状态或输出。 */
void ProductBench_TestScenario(void);

/** @brief 启动板内合成序列，使用当前档级快照。 */
void ProductBench_StartCandidate(bool fault, uint32_t now_ms);
void ProductBench_CancelCandidate(void);

/** @brief 输出真实路径状态、RAM 参数及诊断投影；明确缺失信号。 */
void ProductBench_Report(void);

#endif /* VALIDATION_PRODUCT_BENCH_H */
