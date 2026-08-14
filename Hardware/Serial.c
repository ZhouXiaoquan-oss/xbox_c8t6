#include "usart.h"
#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include "Serial.h"

/* 接收缓冲区 */
uint8_t Serial_TxPacket[3];
uint8_t Serial_RxPacket[64];
uint8_t Serial_RxFlag;
uint8_t Serial_RxLen = 0;
uint8_t Serial_RxPacketLen = 0;

/* TJC 帧以 0xFF 0xFF 0xFF 结尾，用连续 0xFF 计数来定帧 */
static uint8_t Serial_RxFfCount = 0;

/* 解析结果 */
int Extracted_Values[MAX_EXTRACT_NUM];
uint8_t Extracted_Count = 0;

/* 发送控制 */
volatile uint8_t tx_busy = 0;

/* 中断发送专用：确保 buffer 在发送期间有效 */
#define TX_BUF_SIZE  256
static char tx_printf_buf[TX_BUF_SIZE];

/*------------------------------------------------------------------
 * 阻塞发送 — 仅用于 fputc（printf重定向），主循环不用
 *------------------------------------------------------------------*/
void Serial_SendByte(uint8_t Byte)
{
    HAL_UART_Transmit(&huart1, &Byte, 1, HAL_MAX_DELAY);
}

int fputc(int ch, FILE *f)
{
    Serial_SendByte(ch);
    return ch;
}

/*------------------------------------------------------------------
 * 中断发送 — 主循环数据输出使用
 *  buffer 必须存活到 TxCpltCallback 触发
 *------------------------------------------------------------------*/
void Serial_SendBuffer_IT(uint8_t *buf, uint16_t len)
{
    /* 等待前一次发送完成（实际等待极短，只在竞争时才会进入） */
    while (tx_busy);
    tx_busy = 1;
    HAL_UART_Transmit_IT(&huart1, buf, len);
}

void Serial_SendString(char *String)
{
    uint16_t len = (uint16_t)strlen(String);
    if (len == 0) return;
    Serial_SendBuffer_IT((uint8_t *)String, len);
}

void Serial_Printf(char *format, ...)
{
    /* 等待前一次发送完成，确保不丢数据 */
    while (tx_busy);

    va_list arg;
    va_start(arg, format);
    uint16_t len = (uint16_t)vsnprintf(tx_printf_buf, TX_BUF_SIZE, format, arg);
    va_end(arg);

    if (len > 0)
    {
        tx_busy = 1;
        HAL_UART_Transmit_IT(&huart1, (uint8_t *)tx_printf_buf, len);
    }
}

/*------------------------------------------------------------------
 * 接收相关
 *------------------------------------------------------------------*/
uint8_t Serial_GetRxFlag(void)
{
    if (Serial_RxFlag == 1)
    {
        Serial_RxFlag = 0;
        return 1;
    }
    return 0;
}

void Serial_ParseAndExtract(void)
{
    Extracted_Count = 0;
    uint8_t i = 0;
    uint8_t len = Serial_RxPacketLen;
    Serial_RxPacketLen = 0;

    while (i < len && Extracted_Count < MAX_EXTRACT_NUM)
    {
        if (Serial_RxPacket[i] == ':')
        {
            i++;
            char tempStr[12] = {0};
            uint8_t j = 0;

            while (i < len && Serial_RxPacket[i] != ';' && j < 11)
            {
                if ((Serial_RxPacket[i] >= '0' && Serial_RxPacket[i] <= '9') || Serial_RxPacket[i] == '-')
                {
                    tempStr[j++] = Serial_RxPacket[i];
                }
                i++;
            }

            if (i < len && Serial_RxPacket[i] == ';' && j > 0)
            {
                tempStr[j] = '\0';
                Extracted_Values[Extracted_Count] = atoi(tempStr);
                Extracted_Count++;
                i++;
            }
        }
        else
        {
            i++;
        }
    }
}

void Serial_StartReceive(void)
{
    HAL_UART_Receive_IT(&huart1, (uint8_t *)Serial_RxPacket, 1);
}

/*------------------------------------------------------------------
 * HAL 回调
 *------------------------------------------------------------------*/
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART1)
    {
        uint8_t RxData = Serial_RxPacket[Serial_RxLen];

        if (RxData == 0xFF)
        {
            /* TJC 帧尾：0xFF 0xFF 0xFF */
            Serial_RxFfCount++;
            if (Serial_RxFfCount >= 3)
            {
                if (Serial_RxLen >= 3)
                {
                    /* 去掉 2 个已写入的帧尾 0xFF（第 3 个未写入） */
                    Serial_RxLen -= 2;
                    Serial_RxPacket[Serial_RxLen] = '\0';
                    Serial_RxPacketLen = Serial_RxLen;
                    Serial_RxFlag = 1;
                }
                Serial_RxLen = 0;
                Serial_RxFfCount = 0;
                HAL_UART_Receive_IT(&huart1, (uint8_t *)Serial_RxPacket, 1);
                return;
            }
        }
        else if (RxData == '\n' || RxData == '\r')
        {
            /* 兼容 ASCII 行协议（如串口调试输出） */
            Serial_RxFfCount = 0;
            if (Serial_RxLen > 0)
            {
                Serial_RxPacket[Serial_RxLen] = '\0';
                Serial_RxPacketLen = Serial_RxLen;
                Serial_RxFlag = 1;
                Serial_RxLen = 0;
            }
            HAL_UART_Receive_IT(&huart1, (uint8_t *)Serial_RxPacket, 1);
            return;
        }
        else
        {
            Serial_RxFfCount = 0;
        }

        if (Serial_RxLen < sizeof(Serial_RxPacket) - 1)
        {
            Serial_RxPacket[Serial_RxLen] = RxData;
            Serial_RxLen++;
        }
        else
        {
            /* 缓冲满：丢弃整帧重新接收，避免后续帧错乱 */
            Serial_RxLen = 0;
            Serial_RxFfCount = 0;
        }

        HAL_UART_Receive_IT(&huart1, (uint8_t *)(Serial_RxPacket + Serial_RxLen), 1);
    }
}

void HAL_UART_TxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART1)
    {
        tx_busy = 0;    /* 发送完成，释放发送权 */
    }
}
