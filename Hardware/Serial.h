#ifndef __SERIAL_H
#define __SERIAL_H

#include "usart.h"
#include <stdio.h>

// 定义最大提取数量为 5
#define MAX_EXTRACT_NUM 5

extern uint8_t Serial_TxPacket[];
extern uint8_t Serial_RxPacket[];
extern uint8_t Serial_RxFlag;
extern uint8_t Serial_RxLen;
extern uint8_t Serial_RxPacketLen;

// 声明存储提取结果的数组和计数
extern int Extracted_Values[MAX_EXTRACT_NUM];
extern uint8_t Extracted_Count;

// 串口发送忙标志 — 中断发送时由 TxCpltCallback 清零
extern volatile uint8_t tx_busy;

void Serial_SendByte(uint8_t Byte);
void Serial_SendString(char *String);
void Serial_Printf(char *format, ...);
uint8_t Serial_GetRxFlag(void);
void Serial_ParseAndExtract(void);
void Serial_StartReceive(void);
void Serial_SendBuffer_IT(uint8_t *buf, uint16_t len);

#endif
