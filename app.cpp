#include "kernel_cfg.h"     // TOPPERS/ASP3カーネルの自動生成コンフィグ（CRE_TSK等で定義したID等）
#include "app.h"             // このアプリ独自の定義（MAIN_PRIORITY, STACK_SIZE, main_taskの宣言など）

#include <stdio.h>                 // fprintf/fflush などの標準入出力API
#include <spike/hub/display.h>     // hub_display_text_scroll（ハブの5x5 LEDに文字をスクロール表示）
#include <spike/hub/speaker.h>     // hub_speaker_play_tone（ハブのスピーカーでビープ音を鳴らす）
#include <spike/hub/system.h>      // hub_system_shutdown（ハブをシャットダウンする）
#include <spike/pup/colorsensor.h>      // pup_color_sensor_get_device/reflection（カラーセンサーAPI）
#include <spike/pup/ultrasonicsensor.h> // pup_ultrasonic_sensor_get_device/distance（超音波センサーAPI）
#include <spike/pup/forcesensor.h>      // pup_force_sensor_get_device/touched（フォース（タッチ）センサーAPI）
#include <spike/hub/imu.h>         // hub_imu_init/get_angular_velocity（ハブ内蔵IMU API）
#include <spike/hub/button.h>      // hub_button_is_pressed（ハブ内蔵ボタンAPI）
#include <serial/serial.h>         // serial_opn_por, SIO_BLUETOOTH_PORTID などシリアルポート操作API
#include <serial/newlib.h>         // serial_open_newlib_file（シリアルポートをFILE*として扱えるようにする）
#include <syssvc/serial.h>         // シリアルサービス関連の定義

#include "Tracer.h"

// 短くビープ音を鳴らすためのマクロ（C4の音を100ms再生）
#define beep() hub_speaker_play_tone(NOTE_C4, 100)

/* センサーポートの定義 */
static const pbio_port_id_t
  touch_sensor_port      = PBIO_PORT_ID_D, // etrobo2026のForceSensorと同じポートに合わせる
  color_sensor_port      = PBIO_PORT_ID_E;

pup_device_t *touch_sensor;      // タッチ（フォース）センサーのデバイスポインタ
pup_device_t *color_sensor;      // カラーセンサーのデバイスポインタ
FILE *fp;                        // Bluetoothシリアルポートを指すFILE*（sensor_send_taskからも使用）

/**
 * @brief メインタスク。起動時にカーネルから一度だけ呼び出される。
 *        Bluetoothシリアルポートとセンサーを準備し、周期ハンドラによるセンサー値送信を開始する。
 * @param unused 起動時にカーネルから渡される拡張情報（このタスクでは未使用）
 */
void main_task(intptr_t unused) {
  pbio_error_t err = static_cast<pbio_error_t>(serial_opn_por(SIO_BLUETOOTH_PORTID));
  if (err != E_OK) {
    beep();
    hub_display_text_scroll("PAIRING FAILED", 100);
    dly_tsk(5*1000*1000);
    hub_system_shutdown();
  }

  fp = serial_open_newlib_file(SIO_BLUETOOTH_PORTID);
  if (fp == NULL) {
    beep();
    hub_display_text_scroll("INVALID PORTID", 100);
    dly_tsk(5*1000*1000);
    hub_system_shutdown();
  }

  color_sensor = pup_color_sensor_get_device(color_sensor_port);
  if (color_sensor == NULL) {
    beep();
    hub_display_text_scroll("SENSOR NOT FOUND", 100);
    dly_tsk(5*1000*1000);
    hub_system_shutdown();
  }

  touch_sensor = pup_force_sensor_get_device(touch_sensor_port);
  if (color_sensor == NULL || touch_sensor == NULL) {
    beep();
    hub_display_text_scroll("SENSOR NOT FOUND", 100);
    dly_tsk(5*1000*1000);
    hub_system_shutdown();
  }

  fprintf(fp, "controlValue,pwm,leftPower,rightPower,reflectValue,target\n");
  fflush(fp);

  sta_cyc(TRACER_TASK_CYC);

  ext_tsk();
}
