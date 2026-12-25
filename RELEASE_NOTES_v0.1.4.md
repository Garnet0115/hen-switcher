## HEN Switcher v0.1.4

kaiHEN / SeanHeuc フォーク / okaihen / nx2-flow 改変 HEN の
プロファイル切替＋プラグイン管理ツールです（Switch 2 23.0.1 +
Civ7 オートローダー環境向け）。
作者: Muse feat.Garnet

> **注意**: v0.1.x はプロトタイプで、実機検証はまだ十分では
> ありません。必ず現在の動作環境を最初に保存し、README の
> PC 復旧手順を把握したうえで使ってください。

### v0.1.4 の変更

- HEN ダウンロード先に **SeanHeuc kaiHEN フォーク**
  （SeanHeuc/kaihen）を追加しました（Issue #1 での要望、
  thanks MarioMasta64）。完全セットを `seanheuc-dl`
  プロファイルとして保存します（現在の `/kaihen` は
  触りません）。本家 main の未リリース変更を取り込んだ
  先行フォークで、プラグインフォルダ形式、R 長押し起動時の
  フリーズ修正、Switch 1 / Switch 2 Edition の R 起動修正
  などが入っています。nx2-flow 改変 HEN プロファイルの
  土台もこのフォークです
  - OunceShell は含まれません（プロファイルは `kaihen/` +
    `hbmenu.nro` のみです）
- 必須ファイル判定が `kaihen/bin/bootstrap.bin` 配置
  （SeanHeuc 20261219.1 以降）も受け付けるようになりました。
  従来の `kaihen/bootstrap.bin` 配置もそのまま有効です

### できること

- 現在の環境の保存（スナップショット、ファイルごとのハッシュ記録）。
  保存済みプロファイルと一致しない間は切替・復元を拒否
- ワンボタン切替（ステージング→ハッシュ検証→リネーム入れ替え、
  直前の環境は `/kaihen.prev-日時` に保持、削除なし）
- プラグインの有効/無効切替（フラット／フォルダ両形式）と
  個別ダウンロード
- HEN のダウンロード（公式 kaiHEN / SeanHeuc フォーク /
  okaihen / nx2-flow 改変 HEN を `*-dl` プロファイルとして
  保存。現在の `/kaihen` は触りません。90DNS 設定のまま
  接続してください）
- prev バックアップからの復元、日本語 / English 切替

入れ方: `hen-switcher.nro` を SD カードの
`/switch/hen-switcher/hen-switcher.nro` にコピーして
hbmenu から起動してください。gh-updater のプリセットからも
更新できます。

添付: `hen-switcher.nro`（固定名）
SHA256: `b8c39b2963b1f5ed38e99e0217c56c571b1810be148e23e70e40bbcf2c410aac`
