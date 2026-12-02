#ifndef BRAKESYNC_CLOCK_H
#define BRAKESYNC_CLOCK_H
#include <stdbool.h>
#include <stdint.h>
/* 仅支持 FIRC 固定运行配置；分频为实际倍数，非寄存器编码。 */
typedef struct { uint8_t core_div, fast_div, slow_div, flash_wait; } Clock_Config;
typedef struct { uint32_t core_hz, fast_hz, slow_hz; } Clock_Frequencies;
typedef enum { CLOCK_PERIPHERAL_GPIO, CLOCK_PERIPHERAL_PTMR } Clock_Peripheral;
bool Clock_Init(const Clock_Config *config);
bool Clock_Read(Clock_Frequencies *out);
bool Clock_EnablePeripheral(Clock_Peripheral peripheral);
#endif
