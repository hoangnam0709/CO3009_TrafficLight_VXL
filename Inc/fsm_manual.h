/*
 * fsm_manual.h
 *
 *  Created on: 6 thg 11, 2026
 *      Author: cuong
 */

#ifndef INC_FSM_MANUAL_H_
#define INC_FSM_MANUAL_H_

/*
 * Mode 5 - Manual (cac trang thai MAN_* nam trong global.h).
 *   BTN2 : chuyen sang trang thai den ke tiep
 *   BTN1 : thoat ve Automatic (status = INIT)
 */
void fsm_manual_run(void);   /* scheduler task, moi 10 ms */

#endif /* INC_FSM_MANUAL_H_ */
