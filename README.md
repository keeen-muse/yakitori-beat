# 居酒屋リズム (yakitori-beat)

M5Stack **StickS3** で遊ぶ、**ボタン1つのリズムゲーム**です。
いそがしい居酒屋の大将といっしょに、やきとりを返し、ビールを注ぎ、太鼓をたたいて、最後はみんなで乾杯！

![ゲームの画面](docs/screens.png)

*画面は絵の確認用ツールで描いたもので、文字の形は実機と少し違います。*

## 入っているゲーム
| | 遊び方 |
|---|---|
| やきとり | 「チ・チ・チ」の次の拍で串を返す。「ハイ・ハイ」のときは2回続けて |
| ビール | 押して注ぎ、ちょうどの所で離す |
| 太鼓 | 大将のリズムを聞いて、同じリズムを返す |
| かんぱい | 手拍子を3つ聞いて、4拍目でカチン！ |
| リミックス | お祭りの曲で4つ全部。練習なしの本番 |

## 操作
- **A（正面のボタン）**：遊ぶのは全部これ1つ。メニューでは決定
- **B（横のボタン）**：メニューで次へ。長押しで戻る

電源を入れると、最初に「リズム合わせ」があります。聞こえる拍に合わせてAを8回押すと、押すタイミングのクセに合わせて判定を調整します。

## 遊ぶための入れ方
必要なもの：M5Stack StickS3、データ通信のできるUSB-Cケーブル、PC

> **注意**：いま入っているアプリと、本体に保存されている設定や記録は消えます。
> 元に戻すときは、M5Stack公式のM5BurnerでStickS3用のファームウェアを入れ直してください。

1. [Releases](../../releases) から `yakitori-beat-0.12.2-factory.bin` をダウンロードします。
2. StickS3をUSBでつなぎ、横の電源（リセット）ボタンを**約2秒長押し**します。中の**緑のLEDが点滅したら離します**。
3. [Python](https://www.python.org/) を入れたPCで、次を実行します。`COM4` は自分のポート名に替えてください（Macなどでは `/dev/cu.usbmodem…`）。

   ```
   pip install esptool
   esptool --chip esp32s3 --port COM4 --baud 921600 write-flash 0x0 yakitori-beat-0.12.2-factory.bin
   ```
4. 終わって画面が暗いままなら、横のボタンを**短く1回**押します。

次の版からは `-app.bin` を `0x20000` に書き込むと、ベスト点を残したまま更新できます。`0x0` には書き込まないでください。

## 自分でビルドする
[PlatformIO](https://platformio.org/) で `pio run`。曲・絵・文字を変えるときは [Node.js](https://nodejs.org/) も使います。

- 曲・効果音・譜面：`node tools/make_song.mjs`（1つの楽譜から全部を書き出すので、曲と譜面がずれません）
- 文字：新しい字を使ったら `node tools/make_fonts.mjs`
- 絵の確認：`node tools/preview.mjs > out.html`
- 判定の幅と点数：`src/game/Judge.h`

このゲームは、Wi-FiやBluetoothの通信を使いません。

## ライセンスとクレジット
MIT License（[LICENSE](LICENSE)）。[StickDriver](https://github.com/dontseyit/StickDriver)（MIT, Copyright (c) 2026 Seyit Zor）を土台にしています。
使っている部品のライセンスは [THIRD_PARTY_LICENSES.md](THIRD_PARTY_LICENSES.md) にあります。

M5Stack社とは関係のない、個人の作品です。
