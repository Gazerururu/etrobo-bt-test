#ifdef __cplusplus
extern "C" {
#endif

#include <kernel.h>
#include <spike/pup/colorsensor.h>
#include <stdio.h>

/* タスク優先度 */
#define MAIN_PRIORITY          5 /* メインタスク */
#define TRACER_PRIORITY        5 /* ライントレース制御＋50ms送信タスク（新規） */

/* タスク周期の定義 */
#define TRACER_PERIOD (50 * 1000) /* ライントレース制御周期。ET-ROBOのCONTROL_PERIODに合わせる */

#ifndef STACK_SIZE
#define STACK_SIZE      (4096)
#endif /* STACK_SIZE */

#ifndef TOPPERS_MACRO_ONLY

extern void main_task(intptr_t exinf);
extern void tracer_task(intptr_t exinf);

extern pup_device_t *color_sensor;
extern pup_device_t *touch_sensor;
extern FILE *fp;

#endif /* TOPPERS_MACRO_ONLY */

#ifdef __cplusplus
}
#endif
