/**
 * @file can.h
 * @brief CAN0 经典 CAN 数据帧收发接口。
 */
#ifndef BSW_DRIVER_CAN_H
#define BSW_DRIVER_CAN_H

#include <stdbool.h>
#include <stdint.h>

typedef enum
{
    CAN_MODE_LOOPBACK,
    CAN_MODE_LISTEN_ONLY,
    CAN_MODE_NORMAL
} Can_Mode;

typedef struct
{
    Can_Mode mode;
    uint32_t bitrate_hz;    /* 125000、250000、500000 或 1000000。 */
    uint32_t rx_id;
    bool rx_extended;
} Can_Config;

typedef struct
{
    uint32_t id;
    bool extended;
    uint8_t length;
    uint8_t data[8];
} Can_Frame;

typedef enum
{
    CAN_RESULT_OK,
    CAN_RESULT_BUSY,
    CAN_RESULT_INVALID,
    CAN_RESULT_NOT_READY,
    CAN_RESULT_DENIED,
    CAN_RESULT_BUS_OFF,
    CAN_RESULT_RX_LOST,
    CAN_RESULT_ERROR
} Can_Result;

/**
 * @brief 初始化 CAN0，一个发送邮箱和一个指定 ID 接收邮箱。
 * @note 主循环调用；板级负责引脚、收发器及实际位时序校验。
 *       NORMAL 仅限隔离测试总线。初始化失败后需复位。
 */
bool Can_Init(const Can_Config *config);

/** @brief 非阻塞提交数据帧；OK 仅表示邮箱已接受，不表示远端收到。 */
Can_Result Can_TrySend(const Can_Frame *frame);

/** @brief 非阻塞获取已完成接收帧；非 OK 不更新输出。 */
Can_Result Can_TryReceive(Can_Frame *frame);

/** @brief 查询发送邮箱状态，不表示应用层确认。 */
Can_Result Can_TxStatus(void);

/** @brief 读取控制器 ESR1 原始状态，供后续诊断；失败不更新。 */
bool Can_ReadErrorStatus(uint32_t *status);

#endif /* BSW_DRIVER_CAN_H */
