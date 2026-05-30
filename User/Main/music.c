#include "music.h"
#include "hw_config.h"

/*
 * Auld Lang Syne (友谊地久天长)
 * Key: 1 = bE (Eb major)   Time: 4/4   Tempo: q = 85 BPM
 *
 * Eb major scale frequencies (Hz):
 *   low  5. = Bb3 = 233   low  6. = C4  = 262
 *   1  = Eb4 = 311   2  = F4  = 349   3  = G4  = 392
 *   4  = Ab4 = 415   5  = Bb4 = 466   6  = C5  = 523
 *   7  = D5  = 587   1. = Eb5 = 622
 *
 * Tick = 50 ms.  q=85 BPM => quarter = 706 ms => ~14 ticks
 *   Q  = quarter  = 14 ticks
 *   DQ = dotted-Q = 21 ticks
 *   E  = eighth   =  7 ticks
 *   H  = half     = 28 ticks
 *   DH = dotted-H = 42 ticks
 *   W  = whole    = 56 ticks
 *
 * Score (two-note slur "32" written as two separate eighths):
 *
 * Pickup:  0 0 0 5.
 *
 * A section:
 * |  1.  1  1  3  |  2.  1  2  32 |  1.  1  3  5  |  6 - -  6  |
 * |  5.  3  3  1  |  2.  1  2  32 |  1.  66  5.   |  1 - -  6  |
 *
 * B section:
 * |  5.  3  3  1  |  2.  1  2   6 |  5.  3  3  5  |  6 - - 1.  |
 * |  5.  3  3  1  |  2.  1  2   3 |  1.  66  5.   |  1 - - -  ||
 */

typedef struct {
    uint16_t freq;
    uint8_t  ticks;
} Note;

#define Q   14
#define DQ  21
#define E    7
#define H   28
#define DH  42
#define W   56

#define _0    0
#define _Bb3  233   /* low  5. */
#define _C4   262   /* low  6. */
#define _Eb4  311   /* 1        */
#define _F4   349   /* 2        */
#define _G4   392   /* 3        */
#define _Ab4  415   /* 4        */
#define _Bb4  466   /* 5        */
#define _C5   523   /* 6        */
#define _D5   587   /* 7        */
#define _Eb5  622   /* high 1.  */

static const Note s_song[] = {
    /* pickup: Bb3 (the leading "0 0 0" rests are skipped so playback
       starts on the first audible note) */
    {_Bb3, Q},

    /* A section ------------------------------------------------ */
    /* bar 1:  1.  1  1  3  */
    {_Eb4, DQ}, {_Eb4, E}, {_Eb4, Q}, {_G4, Q},
    /* bar 2:  2.  1  2  32 */
    {_F4,  DQ}, {_Eb4, E}, {_F4,  Q}, {_G4, E}, {_F4, E},
    /* bar 3:  1.  1  3  5  */
    {_Eb4, DQ}, {_Eb4, E}, {_G4,  Q}, {_Bb4, Q},
    /* bar 4:  6 - -  6     */
    {_C5,  DH}, {_C5,  Q},

    /* bar 5:  5.  3  3  1  */
    {_Bb4, DQ}, {_G4,  E}, {_G4,  Q}, {_Eb4, Q},
    /* bar 6:  2.  1  2  32 */
    {_F4,  DQ}, {_Eb4, E}, {_F4,  Q}, {_G4, E}, {_F4, E},
    /* bar 7:  1.  66  5.   */
    {_Eb4, DQ}, {_C5,  E}, {_C5,  E}, {_Bb3, E},
    /* bar 8:  1 - -  6     */
    {_Eb4, DH}, {_C5,  Q},

    /* B section ------------------------------------------------ */
    /* bar 9:  5.  3  3  1  */
    {_Bb4, DQ}, {_G4,  E}, {_G4,  Q}, {_Eb4, Q},
    /* bar 10: 2.  1  2  6  */
    {_F4,  DQ}, {_Eb4, E}, {_F4,  Q}, {_C5,  Q},
    /* bar 11: 5.  3  3  5  */
    {_Bb4, DQ}, {_G4,  E}, {_G4,  Q}, {_Bb4, Q},
    /* bar 12: 6 - - 1.     */
    {_C5,  DH}, {_Eb5, Q},

    /* bar 13: 5.  3  3  1  */
    {_Bb4, DQ}, {_G4,  E}, {_G4,  Q}, {_Eb4, Q},
    /* bar 14: 2.  1  2  3  */
    {_F4,  DQ}, {_Eb4, E}, {_F4,  Q}, {_G4,  Q},
    /* bar 15: 1.  66  5.   */
    {_Eb4, DQ}, {_C5,  E}, {_C5,  E}, {_Bb3, E},
    /* bar 16: 1 - - -      */
    {_Eb4, W},

    /* trailing silence before loop */
    {_0, H},
};

#define SONG_LEN  (sizeof(s_song) / sizeof(s_song[0]))

static uint16_t s_note_idx = 0;
static uint8_t  s_tick_cnt = 0;
static uint8_t  s_playing  = 0;

void Music_Init(void)
{
    DAC_Configuration();
    DMA_Music_Configuration();
    s_note_idx = 0;
    s_tick_cnt = 0;
    s_playing  = 0;
}

void Music_Start(void)
{
    s_note_idx = 0;
    s_tick_cnt = 0;
    s_playing  = 1;
    TIM3_SetFreq(s_song[0].freq);
}

void Music_Stop(void)
{
    s_playing = 0;
    TIM3_Stop();
}

/* Called once every 50ms from the main loop (after TIM4 tick). */
void Music_Tick(void)
{
    if (!s_playing) return;

    s_tick_cnt++;
    if (s_tick_cnt >= s_song[s_note_idx].ticks) {
        s_tick_cnt = 0;
        s_note_idx++;
        if (s_note_idx >= SONG_LEN)
            s_note_idx = 0;
        TIM3_SetFreq(s_song[s_note_idx].freq);
    }
}
