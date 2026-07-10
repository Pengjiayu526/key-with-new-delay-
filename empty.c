/*
 * Copyright (c) 2021, Texas Instruments Incorporated
 * All rights reserved.
 *
 * 按键测试程序 — GPIO 中断驱动 + OLED 显示
 *
 * 架构变化：
 *   旧：主循环 delay_ms(10) → Key_Scan() → 消抖状态机（强依赖主循环节拍）
 *   新：GPIO 硬件中断 → ISR 消抖 → key_event 标志（主循环只消费，无时序依赖）
 */

#include "ti_msp_dl_config.h"
#include "oled.h"
#include "key.h"
#include "delay.h"

int main(void)
{
    uint8_t press_count = 0;
    uint8_t periodic_tick = 0;

    SYSCFG_DL_init();
    OLED_Init();

    // ---- 使能按键 GPIO 中断 ----
    NVIC_EnableIRQ(Key_INT_IRQN);

    // ---- 绘制静态 UI ----
    OLED_Clear();
    OLED_ShowString(0, 0,  (u8 *)"KEY Test", 16);
    OLED_DrawLine(0, 18, 127, 18);
    OLED_ShowString(0, 24, (u8 *)"Count:", 16);
    OLED_ShowString(0, 44, (u8 *)"State:", 16);
    OLED_ShowNum(60, 24, 0, 3, 16);
    OLED_ShowString(60, 44, (u8 *)"RELEASED", 16);
    OLED_Refresh();

    while (1)
    {
        // ===== 消费按键事件（ISR 消抖确认后置位） =====
        if (key_event)
        {
            key_event = 0;
            press_count++;
            OLED_ShowNum(60, 24, press_count, 3, 16);
            OLED_Refresh();
        }

        // ===== 实时状态文字（只写 GRAM，靠周期刷新带出） =====
        {
            static uint8_t last_raw = 1;
            uint8_t raw = Key_Read();

            if (raw != last_raw)
            {
                OLED_ShowString(60, 44, (u8 *)"        ", 16);
                if (raw == 0)
                    OLED_ShowString(60, 44, (u8 *)"PRESSED", 16);
                else
                    OLED_ShowString(60, 44, (u8 *)"RELEASED", 16);
                last_raw = raw;
            }
        }

        // ===== 周期刷新状态文字（每 200ms） =====
        periodic_tick++;
        if (periodic_tick >= 20)   // 20 × 10ms = 200ms
        {
            OLED_Refresh();
            periodic_tick = 0;
        }

        delay_ms(10);  // 主循环节拍，仅控制显示刷新率，不影响按键检测
    }
}
