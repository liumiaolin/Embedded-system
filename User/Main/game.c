#include "game.h"
#include "lcd.h"
#include "delay.h"
#include "hw_config.h"
#include "music.h"
#include <string.h>
#include <stdio.h>

/* Generate a square wave on BEEP (PC0) at freq_hz for duration_ms. */
void Beep_Tone(uint16_t freq_hz, uint16_t duration_ms)
{
    uint32_t half_period_us;
    uint32_t cycles;
    uint32_t i;
    if (freq_hz == 0) return;
    half_period_us = 1000000UL / (2 * freq_hz);
    cycles = (uint32_t)freq_hz * duration_ms / 1000;
    for (i = 0; i < cycles; i++) {
        BEEP(1);
        Delay_us(half_period_us);
        BEEP(0);
        Delay_us(half_period_us);
    }
}

GameCtx g_game;

/* --- simple LFSR pseudo-random --- */
static uint32_t s_rand = 12345;
static uint16_t rand16(void)
{
    s_rand ^= s_rand << 13;
    s_rand ^= s_rand >> 17;
    s_rand ^= s_rand << 5;
    return (uint16_t)(s_rand & 0xFFFF);
}

/* gem colors: 5 types */
static const uint16_t GEM_COLORS[5] = {RED, GREEN, BLUE, YELLOW, MAGENTA};

/* --- erase helpers (fill rect with background color) ---
   LCD_Fill internally sets the window to (sx,sy)-(ex-1,ey-1) but writes
   (ex-sx+1)*(ey-sy+1) pixels, so the rightmost column and bottom row of
   the requested area are not actually cleared. Pass x+w / y+h to compensate
   so the full w x h region is erased and falling objects leave no trail. */
static void erase_rect(int16_t x, int16_t y, uint8_t w, uint8_t h)
{
    if (x < 0) x = 0;
    if (y < PLAY_TOP) y = PLAY_TOP;
    LCD_Fill(x, y, x + w, y + h, BLACK);
}

/* --- draw basket --- */
static void draw_basket(int16_t x, u16 color)
{
    /* outer rectangle */
    LCD_Fill(x, BASKET_Y, x + BASKET_W - 1, BASKET_Y + BASKET_H - 1, color);
    /* dark "opening" at top */
    LCD_Fill(x + 4, BASKET_Y, x + BASKET_W - 5, BASKET_Y + 3, BLACK);
}

/* --- draw gem (filled diamond) --- */
static void draw_gem(int16_t x, int16_t y, u16 color)
{
    int r = GEM_SIZE / 2;
    /* draw as filled circle approximation using horizontal lines */
    gui_circle(x + r, y + r, color, r, 1);
}

/* --- draw bomb --- */
static void draw_bomb(int16_t x, int16_t y)
{
    int r = BOMB_SIZE / 2;
    gui_circle(x + r, y + r, 0x4208 /* dark gray */, r, 1);
    /* fuse: small line above */
    LCD_Fill(x + r - 1, y, x + r + 1, y + 2, YELLOW);
}

/* --- combo overlay in top bar --- */
static void draw_combo(void)
{
    char buf[16];
    /* clear combo area (right portion of top bar) */
    LCD_Fill(SCREEN_W * 2 / 3, 0, SCREEN_W - 1, PLAY_TOP - 1, BLUE);
    if (g_game.combo >= 2) {
        sprintf(buf, "combo %u!", g_game.combo);
        Show_Str(SCREEN_W * 2 / 3, 2, YELLOW, BLUE, (u8*)buf, 16, 0);
    }
}

/* --- score / lives bar --- */
static void draw_hud(void)
{
    char buf[32];
    /* top bar */
    LCD_Fill(0, 0, SCREEN_W - 1, PLAY_TOP - 1, BLUE);
    sprintf(buf, "Score:%lu  Lv:%u", g_game.score, g_game.level);
    Show_Str(2, 2, WHITE, BLUE, (u8*)buf, 16, 0);

    /* bottom bar */
    LCD_Fill(0, PLAY_BOTTOM, SCREEN_W - 1, SCREEN_H - 1, BLUE);
    sprintf(buf, "Lives:");
    Show_Str(2, PLAY_BOTTOM + 2, WHITE, BLUE, (u8*)buf, 16, 0);
    {
        uint8_t i;
        for (i = 0; i < MAX_LIVES; i++) {
            u16 c = (i < g_game.lives) ? RED : 0x4208;
            gui_circle(60 + i * 20, PLAY_BOTTOM + 6, c, 6, 1);
        }
    }
    draw_combo();
}

/* ---------- public API ---------- */

void Game_Init(void)
{
    memset(&g_game, 0, sizeof(g_game));
    g_game.basket_x       = BASKET_INIT_COL * BASKET_COL_W;
    g_game.lives          = MAX_LIVES;
    g_game.level          = 1;
    g_game.gem_spawn_timer  = GEM_SPAWN_TICKS;
    g_game.bomb_spawn_timer = BOMB_SPAWN_TICKS;
    g_game.state          = STATE_PLAYING;
    s_rand               += g_game.tick;  /* vary seed */

    LCD_Clear(BLACK);
    draw_hud();
    draw_basket(g_game.basket_x, CYAN);
    Music_Start();
}

void Game_MoveLeft(void)
{
    if (g_game.state != STATE_PLAYING) return;
    erase_rect(g_game.basket_x, BASKET_Y, BASKET_W, BASKET_H);
    if (g_game.basket_x > 0)
        g_game.basket_x -= BASKET_STEP;
    draw_basket(g_game.basket_x, CYAN);
}

void Game_MoveRight(void)
{
    if (g_game.state != STATE_PLAYING) return;
    erase_rect(g_game.basket_x, BASKET_Y, BASKET_W, BASKET_H);
    if (g_game.basket_x < (BASKET_COLS - 1) * BASKET_COL_W)
        g_game.basket_x += BASKET_STEP;
    draw_basket(g_game.basket_x, CYAN);
}

void Game_Update(void)
{
    uint8_t i;
    uint8_t hud_dirty = 0;

    if (g_game.state != STATE_PLAYING) return;

    g_game.tick++;

    /* --- spawn gem --- */
    g_game.gem_spawn_timer--;
    if (g_game.gem_spawn_timer == 0) {
        g_game.gem_spawn_timer = GEM_SPAWN_TICKS - (g_game.level > 10 ? 50 : g_game.level * 5);
        if (g_game.gem_spawn_timer < 20) g_game.gem_spawn_timer = 20;
        for (i = 0; i < MAX_GEMS; i++) {
            if (!g_game.gems[i].active) {
                g_game.gems[i].x      = rand16() % (SCREEN_W - GEM_SIZE);
                g_game.gems[i].y      = PLAY_TOP;
                g_game.gems[i].color  = GEM_COLORS[rand16() % 5];
                g_game.gems[i].active = 1;
                break;
            }
        }
    }

    /* --- spawn bomb --- */
    g_game.bomb_spawn_timer--;
    if (g_game.bomb_spawn_timer == 0) {
        g_game.bomb_spawn_timer = BOMB_SPAWN_TICKS;
        for (i = 0; i < MAX_BOMBS; i++) {
            if (!g_game.bombs[i].active) {
                g_game.bombs[i].x      = rand16() % (SCREEN_W - BOMB_SIZE);
                g_game.bombs[i].y      = PLAY_TOP;
                g_game.bombs[i].active = 1;
                break;
            }
        }
    }

    /* --- move gems --- */
    for (i = 0; i < MAX_GEMS; i++) {
        if (!g_game.gems[i].active) continue;
        erase_rect(g_game.gems[i].x - 1, g_game.gems[i].y - 1, GEM_SIZE + 2, GEM_SIZE + 2);
        g_game.gems[i].y += GEM_FALL_STEP;

        /* caught? */
        if (g_game.gems[i].y + GEM_SIZE >= BASKET_Y &&
            g_game.gems[i].y <= BASKET_Y + BASKET_H &&
            g_game.gems[i].x + GEM_SIZE > g_game.basket_x &&
            g_game.gems[i].x < g_game.basket_x + BASKET_W) {
            g_game.gems[i].active = 0;
            g_game.score += 10 * g_game.level;
            g_game.combo++;
            if (g_game.combo > g_game.max_combo)
                g_game.max_combo = g_game.combo;
            hud_dirty = 1;
            /* flash basket */
            draw_basket(g_game.basket_x, YELLOW);
            Beep_Tone(1000, 80);
            Delay_ms(60);
            draw_basket(g_game.basket_x, CYAN);
        } else if (g_game.gems[i].y >= PLAY_BOTTOM) {
            /* missed */
            g_game.gems[i].active = 0;
            g_game.lives--;
            g_game.combo = 0;
            hud_dirty = 1;
            Beep_Tone(300, 100);
        } else {
            draw_gem(g_game.gems[i].x, g_game.gems[i].y, g_game.gems[i].color);
        }
    }

    /* --- move bombs --- */
    for (i = 0; i < MAX_BOMBS; i++) {
        if (!g_game.bombs[i].active) continue;
        erase_rect(g_game.bombs[i].x - 1, g_game.bombs[i].y - 1, BOMB_SIZE + 2, BOMB_SIZE + 2);
        g_game.bombs[i].y += BOMB_FALL_STEP;

        /* hit basket? */
        if (g_game.bombs[i].y + BOMB_SIZE >= BASKET_Y &&
            g_game.bombs[i].y <= BASKET_Y + BASKET_H &&
            g_game.bombs[i].x + BOMB_SIZE > g_game.basket_x &&
            g_game.bombs[i].x < g_game.basket_x + BASKET_W) {
            g_game.bombs[i].active = 0;
            g_game.lives--;
            g_game.combo = 0;
            hud_dirty = 1;
            /* flash basket red */
            draw_basket(g_game.basket_x, RED);
            Beep_Tone(200, 150);
            Delay_ms(100);
            draw_basket(g_game.basket_x, CYAN);
        } else if (g_game.bombs[i].y >= PLAY_BOTTOM) {
            g_game.bombs[i].active = 0;
        } else {
            draw_bomb(g_game.bombs[i].x, g_game.bombs[i].y);
        }
    }

    /* --- level up every 100 points --- */
    {
        uint8_t new_level = (uint8_t)(g_game.score / 100) + 1;
        if (new_level > g_game.level) {
            g_game.level = new_level;
            hud_dirty = 1;
        }
    }

    if (hud_dirty) draw_hud();

    /* --- check game over --- */
    if (g_game.lives == 0) {
        g_game.state = STATE_GAMEOVER;
        Music_Stop();
        Beep_Tone(600, 150);
        Delay_ms(50);
        Beep_Tone(400, 150);
        Delay_ms(50);
        Beep_Tone(200, 300);
        Game_DrawGameOver();
    }
}

void Game_DrawAll(void)
{
    uint8_t i;
    LCD_Fill(0, PLAY_TOP, SCREEN_W - 1, PLAY_BOTTOM - 1, BLACK);
    draw_hud();
    draw_basket(g_game.basket_x, CYAN);
    for (i = 0; i < MAX_GEMS; i++)
        if (g_game.gems[i].active)
            draw_gem(g_game.gems[i].x, g_game.gems[i].y, g_game.gems[i].color);
    for (i = 0; i < MAX_BOMBS; i++)
        if (g_game.bombs[i].active)
            draw_bomb(g_game.bombs[i].x, g_game.bombs[i].y);
}

void Game_DrawTitle(void)
{
    LCD_Clear(BLACK);
    LCD_Fill(0, 0, SCREEN_W - 1, SCREEN_H - 1, BLACK);

    Gui_StrCenter(0, 60,  YELLOW, BLACK, (u8*)"  Catching Gems  ", 24, 0);
    Gui_StrCenter(0, 100, CYAN,   BLACK, (u8*)"  \xbd\xd3\xb1\xa6\xca\xaf\xd3\xce\xcf\xb7  ", 16, 0);
    Gui_StrCenter(0, 140, WHITE,  BLACK, (u8*)"KEY1: Move Left",    16, 0);
    Gui_StrCenter(0, 160, WHITE,  BLACK, (u8*)"KEY2: Move Right",   16, 0);
    Gui_StrCenter(0, 180, GREEN,  BLACK, (u8*)"KEY3: Start/Restart",16, 0);
    Gui_StrCenter(0, 220, RED,    BLACK, (u8*)"Catch gems +10pts",  16, 0);
    Gui_StrCenter(0, 240, RED,    BLACK, (u8*)"Avoid bombs!",       16, 0);
    Gui_StrCenter(0, 280, YELLOW, BLACK, (u8*)"Press KEY3 to Start",16, 0);
}

void Game_DrawGameOver(void)
{
    char buf[32];
    LCD_Fill(30, 100, SCREEN_W - 30, 240, BLUE);
    LCD_DrawRectangle(30, 100, SCREEN_W - 30, 240);
    Gui_StrCenter(0, 115, RED,    BLUE, (u8*)"  GAME OVER  ",    24, 0);
    sprintf(buf, "Score: %lu", g_game.score);
    Gui_StrCenter(0, 155, WHITE,  BLUE, (u8*)buf,                16, 0);
    sprintf(buf, "Level: %u",  g_game.level);
    Gui_StrCenter(0, 175, WHITE,  BLUE, (u8*)buf,                16, 0);
    sprintf(buf, "Max Combo: %u", g_game.max_combo);
    Gui_StrCenter(0, 195, CYAN,   BLUE, (u8*)buf,                16, 0);
    Gui_StrCenter(0, 215, YELLOW, BLUE, (u8*)"KEY3: Restart",    16, 0);
}

void Game_DrawPaused(void)
{
    LCD_Fill(30, 110, SCREEN_W - 30, 210, BLUE);
    LCD_DrawRectangle(30, 110, SCREEN_W - 30, 210);
    Gui_StrCenter(0, 125, YELLOW, BLUE, (u8*)"  PAUSED  ",       24, 0);
    Gui_StrCenter(0, 168, WHITE,  BLUE, (u8*)"KEY3: Continue",   16, 0);
}
