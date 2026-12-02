#ifndef BRAKESYNC_RESET_H
#define BRAKESYNC_RESET_H
#include <stdint.h>
/* 只读取原始复位标志；不主动清除证据。 */
uint32_t Reset_ReadCause(void);
#endif
