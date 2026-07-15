#include "kernel_cfg.h"     // TOPPERS/ASP3カーネルの自動生成コンフィグ（CRE_TSK等で定義したID等）
#include "app.h"             // このアプリ独自の定義（MAIN_PRIORITY, STACK_SIZE, main_taskの宣言など）

#include <stdio.h>                 // fprintf/fflush などの標準入出力API
#include <spike/hub/display.h>     // hub_display_text_scroll（ハブの5x5 LEDに文字をスクロール表示）
#include <spike/hub/speaker.h>     // hub_speaker_play_tone（ハブのスピーカーでビープ音を鳴らす）
#include <spike/hub/system.h>      // hub_system_shutdown（ハブをシャットダウンする）
#include <spike/pup/colorsensor.h>      // pup_color_sensor_get_device/reflection（カラーセンサーAPI）
#include <spike/pup/ultrasonicsensor.h> // pup_ultrasonic_sensor_get_device/distance（超音波センサーAPI）
#include <serial/serial.h>         // serial_opn_por, SIO_BLUETOOTH_PORTID などシリアルポート操作API
#include <serial/newlib.h>         // serial_open_newlib_file（シリアルポートをFILE*として扱えるようにする）
#include <syssvc/serial.h>         // シリアルサービス関連の定義

// 短くビープ音を鳴らすためのマクロ（C4の音を100ms再生）
#define beep() hub_speaker_play_tone(NOTE_C4, 100)

/* センサーポートの定義 */
static const pbio_port_id_t
  color_sensor_port      = PBIO_PORT_ID_E,
  ultrasonic_sensor_port = PBIO_PORT_ID_F;

static pup_device_t *color_sensor;      // カラーセンサーのデバイスポインタ
static pup_device_t *ultrasonic_sensor; // 超音波センサーのデバイスポインタ
static FILE *fp;                        // Bluetoothシリアルポートを指すFILE*（sensor_send_taskからも使用）

/**
 * @brief メインタスク。起動時にカーネルから一度だけ呼び出される。
 *        Bluetoothシリアルポートとセンサーを準備し、周期ハンドラによるセンサー値送信を開始する。
 * @param unused 起動時にカーネルから渡される拡張情報（このタスクでは未使用）
 */
void main_task(intptr_t unused) {

  // Connect to BT
  // Bluetoothシリアルポート(ポート番号2)をオープンする。
  // これによりPCやスマホ側から接続先デバイスとして見えるようになる。
  pbio_error_t err = serial_opn_por(SIO_BLUETOOTH_PORTID);
  if (err != E_OK) {
    // オープンに失敗した場合（ペアリング/初期化失敗など）はエラー表示して停止する
    beep();                                       // 失敗を知らせるビープ音
    hub_display_text_scroll("PAIRING FAILED", 100); // LEDに"PAIRING FAILED"をスクロール表示
    dly_tsk(5*1000*1000);                          // 5秒待機（表示を読ませるため）
    hub_system_shutdown();                         // ハブをシャットダウン
  }

  // オープンしたBluetoothポートを、fprintf等が使えるFILE*として取得する
  fp = serial_open_newlib_file(SIO_BLUETOOTH_PORTID);
  if (fp == NULL) {
    // FILE*の取得に失敗した場合（不正なポート番号など）もエラー表示して停止する
    beep();                                      // 失敗を知らせるビープ音
    hub_display_text_scroll("INVALID PORTID", 100); // LEDに"INVALID PORTID"をスクロール表示
    dly_tsk(5*1000*1000);                         // 5秒待機（表示を読ませるため）
    hub_system_shutdown();                        // ハブをシャットダウン
  }

  // センサーデバイスの取得
  color_sensor = pup_color_sensor_get_device(color_sensor_port);
  ultrasonic_sensor = pup_ultrasonic_sensor_get_device(ultrasonic_sensor_port);
  if (color_sensor == NULL || ultrasonic_sensor == NULL) {
    // センサーが接続されていない場合はエラー表示して停止する
    beep();                                       // 失敗を知らせるビープ音
    hub_display_text_scroll("SENSOR NOT FOUND", 100); // LEDに"SENSOR NOT FOUND"をスクロール表示
    dly_tsk(5*1000*1000);                          // 5秒待機（表示を読ませるため）
    hub_system_shutdown();                         // ハブをシャットダウン
  }

  // センサー値送信タスクの周期起動を開始する（以降は500ms周期でsensor_send_taskが呼ばれる）
  sta_cyc(SENSOR_SEND_TASK_CYC);

  /* タスク終了 */
  ext_tsk();
}

/**
 * @brief センサー値送信タスク。SENSOR_SEND_TASK_CYCにより500msごとに起動される。
 *        カラーセンサーの反射光と超音波センサーの距離を読み取り、CSV形式でBluetooth経由に送信する。
 * @param unused カーネルから渡される拡張情報（このタスクでは未使用）
 */
void sensor_send_task(intptr_t unused) {
  int reflection = pup_color_sensor_reflection(color_sensor);       // 反射光（%）
  int distance = pup_ultrasonic_sensor_distance(ultrasonic_sensor); // 距離（mm）

  // "REF:反射光,DIST:距離\n" という、どちらの値かラベル付きの文字列をBluetooth経由で送信
  fprintf(fp, "Reflection:%d, Distance:%d\n", reflection, distance);
  fflush(fp); // バッファに溜まったデータを即座に送信する

  /* タスク終了（次回の周期起動まで休止） */
  ext_tsk();
}
