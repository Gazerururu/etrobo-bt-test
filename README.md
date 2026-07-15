# bt_test

SPIKE-RT (Pybricks) ハブとBluetoothでシリアル通信するための検証用リポジトリです。

- `app.c` : ハブ側で動作する実機用プログラム。Bluetoothシリアルポートをオープンし、1秒間隔でカウンタ値（`counter,counter*2,counter*3`）をCSV形式で送信するだけの最小構成のデバッグアプリです。
- `Makefile.inc` / `app.h` / `app.cfg` : SPIKE-RT SDKのワークスペース（`sdk/workspace/`配下）にこのディレクトリを置いてビルドするための設定ファイル。
- 以下の「Pybricks BLE Monitor」は、送信したデータをブラウザ側で受信・表示・保存するためのWebアプリの説明です（本リポジトリには `index.html` などの実体は含まれていません。別途用意する場合の参考資料として残しています）。

## 実機での動かし方

```bash
cd <spike-rtのワークスペースディレクトリ>
make img=bt_test
make upload
```

書き込み後、ハブが起動すると `main_task` が自動実行され、Bluetoothシリアル経由でデータを送信し続けます。受信側は下記「Pybricks BLE Monitor」またはNordic UART Service対応の任意のBLEターミナルを使用してください。