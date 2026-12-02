#ifndef BRAKESYNC_EVB_LED_H
#define BRAKESYNC_EVB_LED_H
#include <stdbool.h>
/* Board_Init 成功初始化 GPIO 后使用，true 表示点亮。 */
void EvbLed_Set(bool blue_on, bool green_on, bool red_on);
#endif
