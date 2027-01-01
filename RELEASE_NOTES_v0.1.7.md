# HEN Switcher v0.1.7

MarioMasta64 さんの Issue #3 / #4 への対応です。ありがとうございます！

## 変更点

- **kaiHEN リロード**（Issue #3）
  - ホットリロード対応 HEN（公式 kaiHEN 1.0.0 以降と、その系統のフォーク）では、再起動なしで SD カード上の `/kaihen`（hen/ro）へ入れ替え、プラグインも再起動できます
  - ホームメニューと、切替完了画面の両方から実行できます。切替直後にリロードすれば新しい環境がすぐ有効になります
  - 対応可否は起動時に HEN へ問い合わせて判定します。非対応 HEN（日付版 20261201.1 など）では、対応バージョンを明示して実行しません（再起動して Civ7 の Load Game から入り直してください）
  - 実行中は HOME ボタンがブロックされ、B で取消を試みられます。リロード後は hbmenu に戻れないため、このアプリは HOME 画面へ閉じます。失敗した場合は今の HEN がそのまま動き続けます
  - 方式は ouncebrew/kaihen-updater を参考にしています
- **スナップショット削除**（Issue #4）
  - プロファイル一覧と prev 一覧で − ボタンから削除できます（id・派生・サイズ・作成日を出す確認画面あり）
  - 現在の環境と同じプロファイルと、最新の prev バックアップは削除できません
  - 削除範囲は `profiles/<id>` と `kaihen.prev-日時`（+ hbmenu）に厳密に限定しています
- **古いコピーの保存上限**（Issue #4）
  - ホームメニューで無制限／3／5／10 を切り替え（初期値: 無制限、`config.txt` の `snapshot_cap=` に保存）
  - prev バックアップと退避された旧プロファイルを種類ごとに新しい順で上限まで残し、古いものを自動削除します。現在の環境と同じコピーと最新の prev は常に対象外です
  - 上限変更で今すぐ削除される場合は、件数を出して確認します

切替・ダウンロードの安全仕様は変更ありません。

## ファイル

- `hen-switcher.nro` — 5291394 bytes
- SHA256: `ac5a0d0ab7a8fba9be1b7cd4aa9d1a3aafba65d6e29beed601dc82c226b0279b`

## English

Implements MarioMasta64's Issues #3 and #4 — thank you!

- **Reload kaiHEN** (#3): on a HEN with hot reload (official kaiHEN 1.0.0+ and forks based on it), replace the running HEN/RO with `/kaihen` on the SD card and restart the plugins, without rebooting. Available from the home menu and right after a switch. Support is probed from the running HEN at startup; on an unsupported HEN (date-based builds such as 20261201.1) the tool explains which versions are supported and does not attempt it. HOME is blocked during the reload, B tries to cancel, and afterwards the app closes to the HOME Menu (it cannot return to hbmenu). On failure the old HEN keeps running. Based on ouncebrew/kaihen-updater.
- **Delete snapshots** (#4): Minus in the profile / prev lists deletes a stored profile or an old prev backup, with a confirmation showing id, family, size and date. The profile matching the live set and the newest prev backup can never be deleted. Deletion is strictly scoped to `profiles/<id>` and `kaihen.prev-<timestamp>`.
- **Retention cap** (#4): home-menu setting, unlimited / 3 / 5 / 10 (default unlimited, `snapshot_cap=` in `config.txt`). Prunes old copies only — prev backups and moved-aside profiles, per kind, oldest first — never the live-matching copy or the newest prev. Lowering the cap asks first, naming how many copies would be deleted.

Switch/download safety semantics are unchanged.
