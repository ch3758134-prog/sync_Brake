/**
 * @file spi2.h
 * @brief SPI2 主机 8 位 Mode0 同步发送接口；仅主循环独占使用。
 */
#ifndef BSW_DRIVER_SPI2_H
#define BSW_DRIVER_SPI2_H

#include "gpio.h"

typedef struct
{
    Gpio_Port port;
    uint8_t sck;
    uint8_t sout;
    uint8_t mux;
    uint32_t clock_hz;
    uint32_t baud_hz;
} Spi2_Config;

/** @brief 时钟、GPIO、Timebase 已初始化；失败不发布可用状态。 */
bool Spi2_Init(const Spi2_Config *config);

/** @brief 发送 1～132 字节并等待总线空闲；传输失败后须复位恢复。 */
bool Spi2_Write(const uint8_t *data, uint16_t length);

#endif /* BSW_DRIVER_SPI2_H */
