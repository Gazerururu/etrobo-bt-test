#ifdef __cplusplus
extern "C" {
#endif


#include <kernel.h>

/* タスク優先度 */
#define MAIN_PRIORITY          5 /* メインタスク */
#define SENSOR_SEND_PRIORITY   6 /* センサー値送信タスク */
#define IMU_INTEGRATE_PRIORITY 4 /* IMU角度積分タスク（高周期のため他より高優先度） */

/* タスク周期の定義 */
#define SENSOR_SEND_PERIOD   (500 * 1000) /* センサー値送信タスク:500msec周期 */
#define IMU_INTEGRATE_PERIOD (10  * 1000) /* IMU角度積分タスク:10msec周期 */

/* IMU角度積分タスクの周期を秒単位に換算したもの（積分計算用） */
#define IMU_INTEGRATE_DT_SEC ((float)IMU_INTEGRATE_PERIOD / 1000000.0f)

#ifndef STACK_SIZE
#define STACK_SIZE      (4096)
#endif /* STACK_SIZE */

#ifndef TOPPERS_MACRO_ONLY

extern void main_task(intptr_t exinf);
extern void sensor_send_task(intptr_t exinf);
extern void imu_integrate_task(intptr_t exinf);

#endif /* TOPPERS_MACRO_ONLY */

#ifdef __cplusplus
}
#endif
