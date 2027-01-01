# HEN Switcher v0.1.9

長い行の横スクロール（マーキー）だけの小さな更新です。

## 変更点

- **選択中の行が横スクロールします**
  - 一覧で選択中の行の文字が長くて行に収まらないとき、約0.8秒「…」省略表示で待ってから、横にスクロールして末尾まで見せます。末尾で約0.6秒止まってから戻り、選択している間繰り返します
  - タイトル行と、その下の説明行の両方が対象です
  - 選択していない行は従来どおり「…」省略表示のままです。選択を動かすと待ち時間からやり直しになります
  - 対象: プロファイル名、プラグイン名、ファイル管理のファイル名（保存先フォルダ選択含む）、HEN／プラグインのダウンロード項目、プラグイン保存先選択、prev バックアップ、ホームメニューなど、選択できる一覧行全般
  - 文字は派生の色バー・タグや状態バッジの手前で切り取られるので、バッジの下に潜り込むことはありません

切替・ダウンロード・ファイル管理の安全仕様は変更ありません。

## ファイル

- `hen-switcher.nro` — 5320066 bytes
- SHA256: `537137a294fb570b7a49a41ce5e827870fbf78d6f4be0e164d3ff981d893d7e0`

## English

A small update: horizontal marquee for long list rows only.

- **The selected row scrolls sideways**: when the selected list row's text (title and sub line) is wider than the row, it rests about 0.8s in ellipsis form, scrolls to reveal the end, pauses about 0.6s, scrolls back, and loops while selected. Moving the selection restarts the delay.
- Non-selected rows stay ellipsis-truncated, as before.
- Applies to profile names, plugin names, filer filenames (including the destination picker), HEN/plugin download entries, the plugin target picker, prev backups, the home menu, and other selectable rows.
- Text is clipped before the family color bar/tag and status badge, so it never slides underneath them.

Switch/download/filer safety semantics are unchanged.
