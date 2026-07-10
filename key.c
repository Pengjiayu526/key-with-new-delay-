/**
  ******************************************************************************
  * @file    key.c
  * @brief   独立按键驱动 — PB21 上拉输入 + GPIO 中断 + ISR 消抖
  *
  *          架构：
  *            GPIO 下降沿 → GROUP1_IRQHandler → delay_ms(20ms) → 再次读电平
  *              ├── 仍为低 → key_event = 1（确认按下）
  *              └── 已变高 → 抖动，忽略
  *
  *          主循环只需轮询 key_event，不再需要 Key_Scan()。
  *          适配 MSPM0G350X + TI DriverLib
  ******************************************************************************
  */

#include "key.h"
#include "delay.h"

volatile uint8_t key_event = 0;

//=============================================================================
//  Key_Read — 读瞬时电平
//  返回：0 = 按下（低电平）, 1 = 松开（高电平）
//=============================================================================
uint8_t Key_Read(void)
{
    return (DL_GPIO_readPins(Key_PORT, Key_key_PIN) != 0) ? 1 : 0;
}

//=============================================================================
//  GROUP1_IRQHandler — GPIO 组 1 中断服务函数（覆盖启动文件的弱定义）
//  通过 DL_GPIO_getPendingInterrupt 识别具体是哪个引脚触发
//=============================================================================
void GROUP1_IRQHandler(void)
{
    switch (DL_GPIO_getPendingInterrupt(Key_PORT))
    {
    case Key_key_IIDX:                     // PB21 触发
        delay_ms(20);                      // 消抖等待：20ms
        if (Key_Read() == 0)               // 再次确认：仍为按下（低电平）
        {
            key_event = 1;                 // 通知主循环
        }
        DL_GPIO_clearInterruptStatus(Key_PORT, Key_key_PIN);
        break;

    default:
        break;
    }
}
