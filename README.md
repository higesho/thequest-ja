# ザ・クエスト 日本語化プロジェクト

ザ・クエスト（The Quest）を日本語で遊べるようにする、非公式のファンメイド日本語化プロジェクトです。
Steam で販売されている本編と、拡張 Islands of Ice and Fire に対応しています。
開発元・販売元とは関係ありません。

- サイト（作品の紹介・入れ方）: https://higesho.github.io/thequest-ja/
- ダウンロード: [リリース](https://github.com/higesho/thequest-ja/releases)

## 作品一覧

| 作品 | 状態 | ダウンロード |
|---|---|---|
| ザ・クエスト（The Quest） | 公開中 | [TheQuest_JP.zip](https://github.com/higesho/thequest-ja/releases/tag/thequest-v1.1) |

入れ方と外し方は、サイトをご覧ください。
パッチは、ゲームのファイルを書き換えません。配布物には原作のプログラムやデータは入っていません。

## ソース

`src/` は、日本語化 DLL（`winmm.dll`）のソースです。Visual Studio 2022 の `build.bat` でビルドします。
DLL はゲームの中の位置を固定値で持たず、起動時に `sigs.h` のパターンで探します。`sigs.h` は `tools/mksig.py` が作ります。
`tools/` は、字形・データ・zip を作る道具です。訳文はリリースの zip にだけ入っています。

## ご意見・誤訳の報告

誤訳や不自然な訳に気づいたら、Issues で教えてください。

## クレジット・権利

- The Quest の権利は原作の権利者にあります。ゲームの画像・文章の権利は原作の権利者にあります。
- 文字の表示には、BIZ UDMincho（SIL Open Font License 1.1）から作った字形を使っています。
- DLL に [MinHook](https://github.com/TsudaKageyu/minhook)（BSD 2-Clause）を使っています。
