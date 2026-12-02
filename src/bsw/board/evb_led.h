/**
 * @file evb_led.h
 * @brief EVB Q64 Rev.A 三色 LED 状态显示接口。
 */
#ifndef BRAKESYNC_EVB_LED_H
#define BRAKESYNC_EVB_LED_H

#include <stdbool.h>

/**
 * @brief 设置三个用户 LED 的逻辑亮灭状态（true 表示点亮）。
 * @param[in] blue_on LED4 蓝灯状态。
 * @param[in] green_on LED5 绿灯状态。
 * @param[in] red_on LED6 红灯状态。
 * @return true 表示三路 GPIO 写入均成功；false 表示至少一路失败。
 * @note Board GPIO 初始化成功后调用；结果不是实际灯光反馈。
 */
bool EvbLed_Set(bool blue_on, bool green_on, bool red_on);

#endif /* BRAKESYNC_EVB_LED_H */
