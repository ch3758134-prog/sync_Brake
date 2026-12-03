/**
 * @file flash.h
 * @brief Data Flash 限区访问，不允许擦写程序 Flash 或 NVR。
 */
#ifndef BSW_DRIVER_FLASH_H
#define BSW_DRIVER_FLASH_H

#include <stdbool.h>
#include <stdint.h>

typedef struct
{
    uint32_t base_address;
    uint32_t size_bytes;
    bool allow_write;
} Flash_Config;

typedef enum
{
    FLASH_RESULT_OK,
    FLASH_RESULT_INVALID,
    FLASH_RESULT_NOT_READY,
    FLASH_RESULT_BUSY,
    FLASH_RESULT_DENIED,
    FLASH_RESULT_NOT_ERASED,
    FLASH_RESULT_ERROR
} Flash_Result;

/**
 * @brief 初始化独占 Data Flash 区域，地址和大小必须按 512 字节扇区对齐。
 * @note 区域由板级/存储设计明确分配；不与 FEE 或其他所有者重叠。
 *       主循环调用，初始化不擦写；allow_write 为显式擦写许可。
 */
bool Flash_Init(const Flash_Config *config);

/** @brief 在配置区域内按字节读取，offset 相对区域起始地址。 */
Flash_Result Flash_Read(uint32_t offset, uint8_t *data, uint32_t size);

/**
 * @brief 擦除单个 512 字节扇区，offset 必须对齐。
 * @note 同步阻塞且 SDK 可能无限等待，期间中断可能暂停；仅维护/隔离功率验证。
 */
Flash_Result Flash_EraseSector(uint32_t offset);

/**
 * @brief 写入单扇区内已擦除的 4 字节对齐数据，words 为 SRAM 中有效缓冲。
 * @note 同步阻塞；失败可能已部分写入。无原子提交、磨损均衡或掉电保护。
 */
Flash_Result Flash_Program(uint32_t offset, const uint32_t *words, uint32_t word_count);

#endif /* BSW_DRIVER_FLASH_H */
