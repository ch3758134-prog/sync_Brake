/**
 * @file osif_adapter.c
 * @brief SDK OSIF 的裸机适配，复用 Timebase，不重复配置 SysTick。
 * @note 公开函数签名必须与 SDK osif.h 一致。仅主循环允许阻塞等待；
 *       ISR 可投递信号量。单执行上下文的 mutex 不提供线程互斥。
 */

#include "osif.h"

#include <stddef.h>

#include "interrupt.h"
#include "timebase.h"

/** @brief 等待操作要求时间基准已启动且当前允许中断响应。 */
static bool CanWait(void)
{
    return Timebase_IsReady() && Interrupt_CanWait();
}

/** @brief 返回统一毫秒计数；使用约束同 Timebase_NowMs。 */
uint32_t OSIF_GetMilliseconds(void)
{
    return Timebase_NowMs();
}

/** @brief 等待指定毫秒数；仅在 Timebase 就绪的主循环上下文调用。 */
void OSIF_TimeDelay(const uint32_t delay)
{
    if (delay == 0U)
    {
        return;
    }

    /* SDK void 接口不能返回错误；误用时停驻，不伪造已完成的延时。 */
    if (!CanWait())
    {
        for (;;)
        {
            /* 当前为非功率验证版本；正式运行监督机制尚未建立。 */
        }
    }

    const uint32_t start_ms = Timebase_NowMs();

    while (!Timebase_Elapsed(start_ms, delay))
    {
        /* 依赖已配置的 pTMR 时间基准持续推进，不是空循环校准延时。 */
    }
}

/** @brief 裸机单执行上下文 mutex 获取，不在 ISR 中使用。 */
status_t OSIF_MutexLock(const mutex_t *const mutex, const uint32_t timeout)
{
    /* 保持原 SDK 裸机 mutex 空操作契约，timeout 不参与互斥。 */
    (void)timeout;

    return ((mutex != NULL) && Interrupt_CanWait()) ? STATUS_SUCCESS : STATUS_ERROR;
}

/** @brief 裸机单执行上下文 mutex 释放。 */
status_t OSIF_MutexUnlock(const mutex_t *const mutex)
{
    return ((mutex != NULL) && Interrupt_CanWait()) ? STATUS_SUCCESS : STATUS_ERROR;
}

/** @brief 初始化 SDK 裸机 mutex 占位对象。 */
status_t OSIF_MutexCreate(mutex_t *const mutex)
{
    if (mutex == NULL)
    {
        return STATUS_ERROR;
    }

    *mutex = 0U;

    return STATUS_SUCCESS;
}

/** @brief 销毁 mutex 占位对象；裸机实现没有资源需要释放。 */
status_t OSIF_MutexDestroy(const mutex_t *const mutex)
{
    return (mutex != NULL) ? STATUS_SUCCESS : STATUS_ERROR;
}

/**
 * @brief 获取信号量；timeout=0 为非阻塞，OSIF_WAIT_FOREVER 为无限等待。
 * @note 有限等待以毫秒为单位；非零等待仅允许在可阻塞上下文执行。
 */
status_t OSIF_SemaWait(semaphore_t *const semaphore, const uint32_t timeout)
{
    if ((semaphore == NULL) || ((timeout != 0U) && !CanWait()))
    {
        return STATUS_ERROR;
    }

    const uint32_t start_ms = Timebase_NowMs();

    for (;;)
    {
        const uint32_t interrupt_state = Interrupt_Lock();

        /* 检查与减计数在同一个临界区内，避免与 ISR 投递竞争。 */
        if (*semaphore != 0U)
        {
            --(*semaphore);
            Interrupt_Unlock(interrupt_state);

            return STATUS_SUCCESS;
        }

        Interrupt_Unlock(interrupt_state);

        if ((timeout == 0U) ||
            ((timeout != OSIF_WAIT_FOREVER) && Timebase_Elapsed(start_ms, timeout)))
        {
            return STATUS_TIMEOUT;
        }
    }
}

/** @brief 主循环或 ISR 投递信号量；满计数返回错误，不允许溢出。 */
status_t OSIF_SemaPost(semaphore_t *const semaphore)
{
    if (semaphore == NULL)
    {
        return STATUS_ERROR;
    }

    const uint32_t interrupt_state = Interrupt_Lock();
    const bool can_increment = *semaphore < UINT8_MAX;

    if (can_increment)
    {
        ++(*semaphore);
    }

    Interrupt_Unlock(interrupt_state);

    return can_increment ? STATUS_SUCCESS : STATUS_ERROR;
}

/** @brief 初始化信号量；调用方负责保证对象尚未被其他上下文访问。 */
status_t OSIF_SemaCreate(semaphore_t *const semaphore, const uint8_t value)
{
    if (semaphore == NULL)
    {
        return STATUS_ERROR;
    }

    *semaphore = value;

    return STATUS_SUCCESS;
}

/** @brief 销毁裸机信号量；调用方须确保没有等待者或 ISR 再访问对象。 */
status_t OSIF_SemaDestroy(const semaphore_t *const semaphore)
{
    return (semaphore != NULL) ? STATUS_SUCCESS : STATUS_ERROR;
}
