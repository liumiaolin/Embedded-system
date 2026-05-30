/*
 * Catching Gems - �ӱ�ʯ��Ϸ
 * ƽ̨: NUAA WEEEDK CM3-107 (STM32F103)
 * ��Ļ: 3.2" TFT 240x320
 * KEY1(PD11): ����  KEY2(PD12): ����  KEY3(PC13): ��ʼ/����
 * TIM4 ��ʱ������ 50ms ��Ϸ tick
 */
#include <stdio.h>
#include "hw_config.h"
#include "stm32f10x.h"
#include "lcd.h"
#include "delay.h"
#include "game.h"
#include "music.h"

#define U1Baud 115200

/* KEY debounce: require N consecutive reads */
#define KEY_DEBOUNCE 3

static uint8_t key1_cnt = 0, key2_cnt = 0, key3_cnt = 0;

extern volatile uint8_t uart_cmd_left;
extern volatile uint8_t uart_cmd_right;

static void scan_keys(void)
{
    /* KEY1 PD11 left */
    if (GPIO_ReadInputDataBit(GPIOD, GPIO_Pin_11) == 0) {
        if (key1_cnt < KEY_DEBOUNCE) key1_cnt++;
        if (key1_cnt == KEY_DEBOUNCE) {
            Game_MoveLeft();
            key1_cnt = KEY_DEBOUNCE + 1;  /* prevent repeat until release */
        }
    } else {
        key1_cnt = 0;
    }

    /* KEY2 PD12 right */
    if (GPIO_ReadInputDataBit(GPIOD, GPIO_Pin_12) == 0) {
        if (key2_cnt < KEY_DEBOUNCE) key2_cnt++;
        if (key2_cnt == KEY_DEBOUNCE) {
            Game_MoveRight();
            key2_cnt = KEY_DEBOUNCE + 1;
        }
    } else {
        key2_cnt = 0;
    }

    /* KEY3 PC13 start/restart/pause */
    if (GPIO_ReadInputDataBit(GPIOC, GPIO_Pin_13) == 0) {
        if (key3_cnt < KEY_DEBOUNCE) key3_cnt++;
        if (key3_cnt == KEY_DEBOUNCE) {
            if (g_game.state == STATE_PLAYING) {
                g_game.state = STATE_PAUSED;
                Music_Stop();
                Game_DrawPaused();
            } else if (g_game.state == STATE_PAUSED) {
                g_game.state = STATE_PLAYING;
                Music_Start();
                Game_DrawAll();
            } else if (g_game.state == STATE_TITLE || g_game.state == STATE_GAMEOVER) {
                Game_Init();
            }
            key3_cnt = KEY_DEBOUNCE + 1;
        }
    } else {
        key3_cnt = 0;
    }

    /* UART commands from PC keyboard: A = left, D = right */
    if (uart_cmd_left) {
        uart_cmd_left = 0;
        Game_MoveLeft();
    }
    if (uart_cmd_right) {
        uart_cmd_right = 0;
        Game_MoveRight();
    }
}

int main(void)
{
    SystemInit();
    GPIO_Configuration();
    Delay_Init();
    LCD_Init();
    USART_Configuration(U1Baud);
    NVIC_Configuration();
    TIMER_Configuration();
    Music_Init();

    LED1(1); LED2(1); LED3(1); LED4(1);

    g_game.state = STATE_TITLE;
    Game_DrawTitle();

    while (1) {
        /* wait for TIM4 tick flag (set every 50ms in ISR) */
        if (g_game.game_tick_flag) {
            g_game.game_tick_flag = 0;
            scan_keys();
            if (g_game.state == STATE_PLAYING) {
                Game_Update();
                Music_Tick();
            }
        }
    }
}

int fputc(int ch, FILE *f)
{
    USART_SendData(USART1, (uint8_t)ch);
    while (USART_GetFlagStatus(USART1, USART_FLAG_TC) == RESET);
    return ch;
}
