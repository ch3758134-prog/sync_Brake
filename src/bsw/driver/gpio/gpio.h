#ifndef BRAKESYNC_GPIO_H
#define BRAKESYNC_GPIO_H
#include <stdbool.h>
#include <stdint.h>
typedef enum { GPIO_PORT_A, GPIO_PORT_B, GPIO_PORT_C, GPIO_PORT_D, GPIO_PORT_E } Gpio_Port;
typedef enum { GPIO_INPUT, GPIO_OUTPUT } Gpio_Direction;
typedef enum { GPIO_PULL_NONE, GPIO_PULL_UP, GPIO_PULL_DOWN } Gpio_Pull;
typedef enum { GPIO_EDGE_DISABLED, GPIO_EDGE_RISING, GPIO_EDGE_FALLING, GPIO_EDGE_BOTH } Gpio_Edge;
typedef struct { Gpio_Port port; uint8_t pin; Gpio_Direction direction; Gpio_Pull pull; bool initial_high; } Gpio_Config;
/* 配置表由 Board 持有，初始化后保持有效；逻辑通道为表索引。 */
bool Gpio_Init(const Gpio_Config *config, uint8_t count);
bool Gpio_Read(uint8_t channel, bool *high);
bool Gpio_Write(uint8_t channel, bool high);
bool Gpio_Toggle(uint8_t channel);
bool Gpio_ConfigureEdge(uint8_t channel, Gpio_Edge edge);
/* IRQ 中查询并清除指定输入的事件；共享 IRQ 由板级分派。 */
bool Gpio_TakeEdge(uint8_t channel);
#endif
