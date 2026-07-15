# etrobo-sensor-logging

SPIKE-RT (Pybricks) ハブのセンサー値をBluetoothでリアルタイム送信するためのデバッグ用リポジトリです。

- `app.c` : ハブ側で動作する実機用プログラム。Bluetoothシリアルポートをオープンし、周期ハンドラ（`CRE_CYC` + `TNFY_ACTTSK`）により500ms間隔でカラーセンサー（ポートE）・超音波センサーの距離（ポートF）・IMUの姿勢角（x/y/z）を読み取り、ラベル付きの形式で送信します。カラーセンサーの送信値はハブ中央ボタンを押すたびに「反射光→HSV→RGB→反射光…」の順に切り替わり、`Reflection:反射光` / `H:,S:,V:` / `R:,G:,B:` のいずれかと `Distance:距離, AngleX:, AngleY:, AngleZ:` を送信します。またタッチセンサー（ポートD）が押されている間はIMUの姿勢角を0にリセットします。
- `Makefile.inc` / `app.h` / `app.cfg` : SPIKE-RT SDKのワークスペース（`sdk/workspace/`配下）にこのディレクトリを置いてビルドするための設定ファイル。
- `application/` : 送信したデータをブラウザ側で受信・表示・保存するための「Pybricks BLE Monitor」Webアプリ一式。詳細は [application/README.md](application/README.md) を参照してください。

## 使い方（ステップバイステップ）

### 1. SPIKEハブ側の準備
```bash
cd <spike-rtのワークスペースディレクトリ>
make img=bt_test
make upload
```
書き込み後、ハブの電源を入れると `main_task` が自動実行され、センサー値の送信が始まります（PC/スマホ側と未接続の間もハブは待機し続けます）。

### 2. PC側でブラウザアプリを開く
- `application/start.bat` を実行する、または
- `application/index.html` をChrome/Edgeで直接開く

### 3. ハブに接続する
1. 画面の「接続」ボタンをクリック
2. デバイス選択ダイアログでハブを選択
3. ペアリングを許可

### 4. データを確認する
接続が完了すると、500ms間隔でカラーセンサーの値（反射光/HSV/RGB）・距離・姿勢角がリアルタイムに一覧表示されます。カラーセンサー・超音波センサーに手をかざすなどして値が変化することを確認してください。ハブ中央ボタンを押すとカラーセンサーの送信モードが反射光→HSV→RGB→反射光…の順に切り替わります。またタッチセンサーを押している間は姿勢角が0にリセットされます。

保存機能やフィルタ機能など、Webアプリの詳しい使い方は [application/README.md](application/README.md) を参照してください。
