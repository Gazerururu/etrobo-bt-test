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

// 短くビープ音を鳴らすためのマクロ（C4の音を100ms再生）
#define beep() hub_speaker_play_tone(NOTE_C4, 100)

/* センサーポートの定義 */
static const pbio_port_id_t
  touch_sensor_port      = PBIO_PORT_ID_D, // etrobo2026のForceSensorと同じポートに合わせる
  color_sensor_port      = PBIO_PORT_ID_E,
  ultrasonic_sensor_port = PBIO_PORT_ID_F;

static pup_device_t *touch_sensor;      // タッチ（フォース）センサーのデバイスポインタ
static pup_device_t *color_sensor;      // カラーセンサーのデバイスポインタ
static pup_device_t *ultrasonic_sensor; // 超音波センサーのデバイスポインタ
static FILE *fp;                        // Bluetoothシリアルポートを指すFILE*（sensor_send_taskからも使用）

// IMU角速度を積分して得られる姿勢角[度]（x/y/z軸）。
// imu_integrate_taskが書き込み、sensor_send_taskが読み出す（両タスクからloc_cpu/unl_cpuで保護してアクセスする）。
static float imu_angle[3] = {0.0f, 0.0f, 0.0f};

// ET-ROBOと同じ、実機ハブのy軸まわり38.4184度の傾斜補正係数。
static const float HUB_TILT_COS = 0.7834934f;
static const float HUB_TILT_SIN = 0.6214001f;

// センサー送信モード。ハブ中央ボタンが押されるたびに反射光→HSV→RGB→反射光…の順に切り替わる。
typedef enum {
  SENSOR_MODE_REFLECTION = 0, // 反射光
  SENSOR_MODE_HSV,            // HSV
  SENSOR_MODE_RGB,            // RGB
  SENSOR_MODE_NUM              // モード数（切り替えの剰余演算に使用）
} sensor_mode_t;

// imu_integrate_taskが書き込み、sensor_send_taskが読み出す（両タスクからloc_cpu/unl_cpuで保護してアクセスする）。
static sensor_mode_t sensor_mode = SENSOR_MODE_REFLECTION;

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
  touch_sensor = pup_force_sensor_get_device(touch_sensor_port);
  color_sensor = pup_color_sensor_get_device(color_sensor_port);
  ultrasonic_sensor = pup_ultrasonic_sensor_get_device(ultrasonic_sensor_port);
  if (touch_sensor == NULL || color_sensor == NULL || ultrasonic_sensor == NULL) {
    // センサーが接続されていない場合はエラー表示して停止する
    beep();                                       // 失敗を知らせるビープ音
    hub_display_text_scroll("SENSOR NOT FOUND", 100); // LEDに"SENSOR NOT FOUND"をスクロール表示
    dly_tsk(5*1000*1000);                          // 5秒待機（表示を読ませるため）
    hub_system_shutdown();                         // ハブをシャットダウン
  }

  // IMUドライバの初期化
  if (hub_imu_init() != PBIO_SUCCESS) {
    // 初期化に失敗した場合はエラー表示して停止する
    beep();                                      // 失敗を知らせるビープ音
    hub_display_text_scroll("IMU INIT FAILED", 100); // LEDに"IMU INIT FAILED"をスクロール表示
    dly_tsk(5*1000*1000);                         // 5秒待機（表示を読ませるため）
    hub_system_shutdown();                        // ハブをシャットダウン
  }

  // IMUモジュールが使用可能になるまで待機する（静止判定などの準備期間）
  while (!hub_imu_is_ready()) {
    dly_tsk(100*1000); // 100ms間隔でチェック
  }

  // IMU角度積分タスクの周期起動を開始する（10ms周期でimu_integrate_taskが呼ばれる）
  sta_cyc(IMU_INTEGRATE_TASK_CYC);

  // センサー値送信タスクの周期起動を開始する（以降は500ms周期でsensor_send_taskが呼ばれる）
  sta_cyc(SENSOR_SEND_TASK_CYC);

  /* タスク終了 */
  ext_tsk();
}

/**
 * @brief センサー値送信タスク。SENSOR_SEND_TASK_CYCにより500msごとに起動される。
 *        カラーセンサーの値（反射光/HSV/RGBのいずれか、現在のsensor_modeによる）と
 *        超音波センサーの距離、IMUの姿勢角と各軸の加速度をCSV形式でBluetooth経由に送信する。
 * @param unused カーネルから渡される拡張情報（このタスクでは未使用）
 */
void sensor_send_task(intptr_t unused) {
  // imu_integrate_taskが切り替え中のモードを、割り込み禁止区間でコピーして取得する
  sensor_mode_t mode;
  loc_cpu();
  mode = sensor_mode;
  unl_cpu();

  int distance = pup_ultrasonic_sensor_distance(ultrasonic_sensor); // 距離（mm）
  float acceleration[3]; // ハブ座標系におけるx/y/z軸の加速度[mm/s^2]
  hub_imu_get_acceleration(acceleration);

  // imu_integrate_taskが更新中の姿勢角を、割り込み禁止区間で一括コピーして取得する
  float angle[3];
  loc_cpu();
  angle[0] = imu_angle[0];
  angle[1] = imu_angle[1];
  angle[2] = imu_angle[2];
  unl_cpu();

  // 傾いたハブ座標系の角度をロボットの旋回軸へ射影する。
  float corrected_angle_x = angle[0] * HUB_TILT_COS + angle[2] * HUB_TILT_SIN;

  // モードに応じてカラーセンサーの値を切り替えつつ、ラベル付きの文字列をBluetooth経由で送信
  switch (mode) {
    case SENSOR_MODE_HSV: {
      pup_color_hsv_t hsv = pup_color_sensor_hsv(color_sensor, true); // 表面のHSV値
      fprintf(fp, "H:%d, S:%d, V:%d, Distance:%d, AngleX:%.2f, AngleY:%.2f, AngleZ:%.2f, CorrectedAngleX:%.2f, AccelX:%.2f, AccelY:%.2f, AccelZ:%.2f\n",
              hsv.h, hsv.s, hsv.v, distance, angle[0], angle[1], angle[2], corrected_angle_x,
              acceleration[0], acceleration[1], acceleration[2]);
      break;
    }
    case SENSOR_MODE_RGB: {
      pup_color_rgb_t rgb = pup_color_sensor_rgb(color_sensor); // 生のRGB値（各10ビット）
      fprintf(fp, "R:%d, G:%d, B:%d, Distance:%d, AngleX:%.2f, AngleY:%.2f, AngleZ:%.2f, CorrectedAngleX:%.2f, AccelX:%.2f, AccelY:%.2f, AccelZ:%.2f\n",
              rgb.r, rgb.g, rgb.b, distance, angle[0], angle[1], angle[2], corrected_angle_x,
              acceleration[0], acceleration[1], acceleration[2]);
      break;
    }
    case SENSOR_MODE_REFLECTION:
    default: {
      int reflection = pup_color_sensor_reflection(color_sensor); // 反射光（%）
      fprintf(fp, "Reflection:%d, Distance:%d, AngleX:%.2f, AngleY:%.2f, AngleZ:%.2f, CorrectedAngleX:%.2f, AccelX:%.2f, AccelY:%.2f, AccelZ:%.2f\n",
              reflection, distance, angle[0], angle[1], angle[2], corrected_angle_x,
              acceleration[0], acceleration[1], acceleration[2]);
      break;
    }
  }
  fflush(fp); // バッファに溜まったデータを即座に送信する

  /* タスク終了（次回の周期起動まで休止） */
  ext_tsk();
}

/**
 * @brief IMU角度積分タスク。IMU_INTEGRATE_TASK_CYCにより10msごとに起動される。
 *        角速度を読み取り、周期(dt)を掛けてimu_angleに積算することで姿勢角を求める。
 *        センサー値送信タスクよりも高い頻度で動かすことで積分精度を高めている。
 *        タッチセンサーが押されている間はimu_angleを0にリセットする。
 *        また、ハブ中央ボタンが押された瞬間にsensor_modeを切り替える。
 * @param unused カーネルから渡される拡張情報（このタスクでは未使用）
 */
void imu_integrate_task(intptr_t unused) {
  // ハブ中央ボタンの押下エッジ（前回未押下→今回押下）を検出してモードを切り替える。
  // center_button_pressed_prevはこのタスク内でのみ参照する前回値なので保護不要。
  static bool center_button_pressed_prev = false;
  hub_button_t pressed;
  hub_button_is_pressed(&pressed);
  bool center_button_pressed = (pressed & HUB_BUTTON_CENTER) != 0;
  if (center_button_pressed && !center_button_pressed_prev) {
    loc_cpu();
    sensor_mode = (sensor_mode + 1) % SENSOR_MODE_NUM;
    unl_cpu();
  }
  center_button_pressed_prev = center_button_pressed;

  if (pup_force_sensor_touched(touch_sensor)) {
    // タッチセンサーが押されたら積分値をリセットする
    loc_cpu();
    imu_angle[0] = 0.0f;
    imu_angle[1] = 0.0f;
    imu_angle[2] = 0.0f;
    unl_cpu();

    /* タスク終了（次回の周期起動まで休止） */
    ext_tsk();
  }

  float angv[3]; // x/y/z軸の角速度[°/s]
  hub_imu_get_angular_velocity(angv);

  // 角速度[°/s] × 周期[s] を加算し、姿勢角[°]として積算する
  loc_cpu();
  imu_angle[0] += angv[0] * IMU_INTEGRATE_DT_SEC;
  imu_angle[1] += angv[1] * IMU_INTEGRATE_DT_SEC;
  imu_angle[2] += angv[2] * IMU_INTEGRATE_DT_SEC;
  unl_cpu();

  /* タスク終了（次回の周期起動まで休止） */
  ext_tsk();
}
