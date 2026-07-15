#ifdef __cplusplus
extern "C" {
#endif


#include <kernel.h>

/* タスク優先度 */
#define MAIN_PRIORITY        5 /* メインタスク */
#define SENSOR_SEND_PRIORITY 6 /* センサー値送信タスク */

/* タスク周期の定義 */
#define SENSOR_SEND_PERIOD  (500 * 1000) /* センサー値送信タスク:500msec周期 */

#ifndef STACK_SIZE
#define STACK_SIZE      (4096)
#endif /* STACK_SIZE */

#ifndef TOPPERS_MACRO_ONLY

extern void main_task(intptr_t exinf);
extern void sensor_send_task(intptr_t exinf);

#endif /* TOPPERS_MACRO_ONLY */

#ifdef __cplusplus
}
#endif
