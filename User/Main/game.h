#ifndef __GAME_H
#define __GAME_H

#include "stm32f10x.h"

/* Screen layout (portrait 240x320)
   y=0..19   : top bar (score/level)
   y=20..299 : play area
   y=300..319: bottom bar (lives)
*/
#define SCREEN_W        240
#define SCREEN_H        320
#define PLAY_TOP        20
#define PLAY_BOTTOM     300

/* Basket — screen divided into 6 columns of 40px each */
#define BASKET_W        40
#define BASKET_H        12
#define BASKET_Y        (PLAY_BOTTOM - BASKET_H - 2)
#define BASKET_STEP     40          /* one full column per move */
#define BASKET_COLS     6
#define BASKET_COL_W    (SCREEN_W / BASKET_COLS)   /* 40 */
#define BASKET_INIT_COL 2           /* 0-based: column 3 = index 2 */

/* Gems */
#define GEM_SIZE        12
#define MAX_GEMS        6
#define GEM_FALL_STEP   4    /* pixels per tick */

/* Bombs */
#define MAX_BOMBS       3
#define BOMB_SIZE       12
#define BOMB_FALL_STEP  3

/* Timing */
#define TICK_MS         50   /* TIM4 fires every TICK_MS ms; game updates here */
#define GEM_SPAWN_TICKS 100  /* new gem every N ticks (~5 s at level 1) */
#define BOMB_SPAWN_TICKS 300 /* new bomb every N ticks (~15 s at level 1) */

/* Lives */
#define MAX_LIVES       3

/* Game states */
typedef enum {
    STATE_TITLE = 0,
    STATE_PLAYING,
    STATE_PAUSED,
    STATE_GAMEOVER,
    STATE_WIN
} GameState;

typedef struct {
    int16_t x;
    int16_t y;
    u8      active;
    u16     color;
} Gem;

typedef struct {
    int16_t x;
    int16_t y;
    u8      active;
} Bomb;

typedef struct {
    int16_t basket_x;   /* left edge of basket */
    Gem     gems[MAX_GEMS];
    Bomb    bombs[MAX_BOMBS];
    uint32_t score;
    uint8_t  lives;
    uint8_t  level;
    uint32_t tick;
    uint32_t gem_spawn_timer;
    uint32_t bomb_spawn_timer;
    GameState state;
    uint8_t  game_tick_flag;  /* set by TIM4 ISR, cleared by main loop */
    uint8_t  combo;           /* consecutive gems caught without miss/bomb */
    uint8_t  max_combo;       /* highest combo reached this game */
} GameCtx;

extern GameCtx g_game;

void Game_Init(void);
void Game_Update(void);
void Game_MoveLeft(void);
void Game_MoveRight(void);
void Game_DrawAll(void);
void Game_DrawTitle(void);
void Game_DrawGameOver(void);
void Game_DrawPaused(void);

/* freq_hz: tone frequency; duration_ms: total length */
void Beep_Tone(uint16_t freq_hz, uint16_t duration_ms);

#endif /* __GAME_H */
