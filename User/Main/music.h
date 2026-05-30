#ifndef __MUSIC_H
#define __MUSIC_H

#include "stm32f10x.h"

void Music_Init(void);
void Music_Start(void);
void Music_Stop(void);
void Music_Tick(void);   /* call once per 50ms TIM4 tick */

#endif /* __MUSIC_H */
