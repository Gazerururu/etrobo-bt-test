# bt_test

SPIKE-RT (Pybricks) ハブのセンサー値をBluetoothでリアルタイム送信するためのデバッグ用リポジトリです。

- `app.c` : ハブ側で動作する実機用プログラム。Bluetoothシリアルポートをオープンし、周期ハンドラ（`CRE_CYC` + `TNFY_ACTTSK`）により500ms間隔でカラーセンサーの反射光（ポートE）と超音波センサーの距離（ポートF）を読み取り、`REF:反射光,DIST:距離`という、どちらの値かラベル付きの形式で送信します。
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
接続が完了すると、500ms間隔で反射光・距離の値がリアルタイムに一覧表示されます。カラーセンサー・超音波センサーに手をかざすなどして値が変化することを確認してください。

保存機能やフィルタ機能など、Webアプリの詳しい使い方は [application/README.md](application/README.md) を参照してください。