#ifndef INC_SOFTWARE_TIMER_H_
#define INC_SOFTWARE_TIMER_H_

#define MAX_TIMERS  10
#define TIMER_TICK  10 // Chu ky ngat TIM2 la 10ms

/*
 * Quy uoc cac kenh Timer dung chung:
 * Timer 0: Dem thoi gian chuyen pha den (Red / Green / Amber)
 * Timer 1: Dem nhip 1 giay (1000ms) de giam road1_countdown, road2_countdown
 * Timer 2: Du phong
 */
extern int timer_flag[MAX_TIMERS];
extern int timer_counter[MAX_TIMERS];

void timerTick(void);   /* goi trong ngat TIM2 (moi 10 ms) */
void setTimer(int index, int duration_ms);
void clearTimer(int index);
void timerRun(void);    /* task scheduler: tru di so tick thuc da troi qua */

#endif /* INC_SOFTWARE_TIMER_H_ */
