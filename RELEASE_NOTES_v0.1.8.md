# HEN Switcher v0.1.8

MarioMasta64 さんの Issue #4 追記への対応と、ファイル管理機能の追加です。ありがとうございます！

## 変更点

- **保存上限を系統ごとに変更**（Issue #4 追記）
  - これまでは「prev バックアップ全体で上限まで」でしたが、HEN の系統ごとに上限まで残すようになりました。例えば上限 3 なら、公式 3・SeanHeuc 3・okaihen 3 がそれぞれ残り、系統同士で枠を取り合いません
  - prev バックアップの系統は `bin/hen/main` のハッシュを保存済みプロファイルと照合して判定します（nupvfs があれば okaihen、判定できないものは「その他」の枠です）
  - 現在の環境と同じコピーと最新の prev が常に対象外なのは従来どおりです。初期値は無制限です
- **ファイル管理（ファイラー）**
  - SD カードの中を一覧して、名前変更・コピー・移動・削除・新規フォルダ作成ができます（A: フォルダを開く、X: 操作、Y: 新規フォルダ、B: 上へ）。フォルダが先・名前順で、サイズ・日時・空き容量が表示されます
  - コピー・移動は保存先フォルダを選ぶ方式です。上書きは必ず確認し、コピー前には空き容量を確認します。大きなファイルは進捗が表示されます
  - 現在の環境（`/kaihen`、`/hbmenu.nro`）とこのツールのフォルダ（`/switch/hen-switcher`）は保護対象です。保護が有効（初期値）な間は削除・移動・名前変更できません。ホームの「ファイル管理の保護」で無効にもできますが、その場合も実行前に毎回、対象パスを出す強い確認が出ます（`config.txt` の `filer_protect=on/off` に保存）
  - `/switch` 配下や prev バックアップなど、他の自作アプリや復旧に関係する場所は常に警告が出ます

切替・ダウンロードの安全仕様は変更ありません。

## ファイル

- `hen-switcher.nro` — 5315970 bytes
- SHA256: `d165adef68579ed7bdecab684a7ddb87b3e612eb43bf224cda42210cfde1cd49`

## English

Follow-up to MarioMasta64's Issue #4, plus a file manager. Thank you!

- **Retention cap is now per HEN family** (#4 follow-up): at cap 3, 3 official + 3 SeanHeuc + 3 okaihen old copies are kept; families no longer eat each other's slots. A prev backup's family is identified by matching its `bin/hen/main` hash against saved profiles (nupvfs present means okaihen; unmatched copies use the "other" bucket). The live-matching copy and the newest prev are still always exempt; default is still unlimited.
- **File manager**: browse the SD card; rename / copy / move / delete / create folder (A open, X operations, Y new folder, B up), folders first then name, with sizes, dates and free space shown. Copy/move pick a destination folder; overwrites always confirm; copy checks free space first and shows progress for large files.
  - The live set (`/kaihen`, `/hbmenu.nro`) and this tool's own folder (`/switch/hen-switcher`) are protected: while protection is ON (default) they cannot be deleted, moved or renamed in the filer. The home-menu "File-manager protection" setting can turn it OFF, but every such operation still shows a strong confirmation naming the path (saved as `filer_protect=on/off` in `config.txt`).
  - `/switch` and kaihen-adjacent paths (prev backups) always warn.

Switch/download safety semantics are unchanged.
