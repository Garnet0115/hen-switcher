## HEN Switcher v0.1.1

kaiHEN / okaihen / nx2-flow 改変 HEN のプロファイル切替＋
プラグイン管理ツールです（Switch 2 23.0.1 + Civ7 オートローダー環境向け）。
作者: Muse feat.Garnet

> **注意**: v0.1.x はプロトタイプで、実機検証はまだ十分では
> ありません。必ず現在の動作環境を最初に保存し、README の
> PC 復旧手順を把握したうえで使ってください。

### v0.1.1 の変更

- ダウンロードした HEN は `official-dl` / `okaihen-dl` /
  `nx2flow-dl` という `*-dl` プロファイルとして保存されるように
  なりました。保存スロット（`okaihen` / `official` / `nx2flow`）を
  上書き・退避することは決してありません
- ダウンロード版 okaihen には引き続き nupvfs 等のプラグインは
  含まれていません。必要なプラグインは保存済み環境から
  手動でコピーしてください

### できること

- 現在の環境の保存（スナップショット、ファイルごとのハッシュ記録）。
  保存済みプロファイルと一致しない間は切替・復元を拒否
- ワンボタン切替（ステージング→ハッシュ検証→リネーム入れ替え、
  直前の環境は `/kaihen.prev-日時` に保持、削除なし）
- プラグインの有効/無効切替（フラット／フォルダ両形式）
- HEN のダウンロード（公式 kaiHEN / okaihen / nx2-flow 改変 HEN を
  `*-dl` プロファイルとして保存。現在の `/kaihen` は触りません。
  90DNS 設定のまま接続してください）
- prev バックアップからの復元、日本語 / English 切替

入れ方: `hen-switcher.nro` を SD カードの
`/switch/hen-switcher/hen-switcher.nro` にコピーして
hbmenu から起動してください。

添付: `hen-switcher.nro`（固定名）
SHA256: `377b8de24709d37bd806e15903155b9e03bd6256b29d814e07289e73ebf584f4`
