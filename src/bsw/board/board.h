#ifndef BRAKESYNC_BOARD_H
#define BRAKESYNC_BOARD_H
#include <stdbool.h>
#include <stdint.h>
typedef enum { BOARD_INIT_OK, BOARD_INIT_CLOCK_ERROR, BOARD_INIT_GPIO_ERROR, BOARD_INIT_TIMER_ERROR, BOARD_INIT_IRQ_ERROR } Board_InitResult;
Board_InitResult Board_Init(void);
bool Board_LedsReady(void);
uint32_t Board_Key1EdgeCount(void);
bool Board_ReadKey1(bool *pressed);
bool Board_ReadKey2(bool *pressed);
#endif
