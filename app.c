#include "kernel_cfg.h"     // TOPPERS/ASP3カーネルの自動生成コンフィグ（CRE_TSK等で定義したID等）
#include "app.h"             // このアプリ独自の定義（MAIN_PRIORITY, STACK_SIZE, main_taskの宣言など）

#include <stdio.h>                 // fprintf/fflush などの標準入出力API
#include <spike/hub/display.h>     // hub_display_text_scroll（ハブの5x5 LEDに文字をスクロール表示）
#include <spike/hub/speaker.h>     // hub_speaker_play_tone（ハブのスピーカーでビープ音を鳴らす）
#include <spike/hub/system.h>      // hub_system_shutdown（ハブをシャットダウンする）
#include <serial/serial.h>         // serial_opn_por, SIO_BLUETOOTH_PORTID などシリアルポート操作API
#include <serial/newlib.h>         // serial_open_newlib_file（シリアルポートをFILE*として扱えるようにする）
#include <syssvc/serial.h>         // シリアルサービス関連の定義

// 短くビープ音を鳴らすためのマクロ（C4の音を100ms再生）
#define beep() hub_speaker_play_tone(NOTE_C4, 100)

/**
 * @brief メインタスク。起動時にカーネルから一度だけ呼び出される。
 *        Bluetoothシリアルポートを開き、1秒ごとにカウンタ値をCSV形式で送信し続ける。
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
  FILE *fp = serial_open_newlib_file(SIO_BLUETOOTH_PORTID);
  if (fp == NULL) {
    // FILE*の取得に失敗した場合（不正なポート番号など）もエラー表示して停止する
    beep();                                      // 失敗を知らせるビープ音
    hub_display_text_scroll("INVALID PORTID", 100); // LEDに"INVALID PORTID"をスクロール表示
    dly_tsk(5*1000*1000);                         // 5秒待機（表示を読ませるため）
    hub_system_shutdown();                        // ハブをシャットダウン
  }

  int counter = 0;   // 送信するカウンタの初期値
  while (1) {         // 無限ループでデータを送信し続ける
    // "counter,counter*2,counter*3\n" というCSV形式の文字列をBluetooth経由で送信
    fprintf(fp, "%d,%d,%d\n", counter, counter * 2, counter * 3);
    fflush(fp);        // バッファに溜まったデータを即座に送信する（明示的にフラッシュしないと送られない場合があるため）
    counter++;         // 次回送信用にカウンタを1増やす
    dly_tsk(1000 * 1000);  // 1秒間隔（マイクロ秒単位で1,000,000 = 1秒スリープ）
  }

  // 上のwhile(1)は無限ループのため実際には到達しないが、
  // タスク関数としての体裁上、終了処理を記述している
  hub_system_shutdown();

  /* タスク終了 */
  ext_tsk();
}
