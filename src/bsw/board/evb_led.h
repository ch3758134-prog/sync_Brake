#ifndef BRAKESYNC_EVB_LED_H
#define BRAKESYNC_EVB_LED_H

#include <stdbool.h>

/* 仅适用于 YTM32B1LE0 EVB Q64 Rev.A 的三个用户 LED。 */
bool EvbLed_Init(void);

/* 初始化成功后由主循环调用，true 表示点亮。 */
void EvbLed_Set(bool blue_on, bool green_on, bool red_on);

#endif
