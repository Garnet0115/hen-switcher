# Changelog

## v0.1.1 — 2026-12-16

- ダウンロードした HEN の保存先を `*-dl` プロファイル
  （`official-dl` / `okaihen-dl` / `nx2flow-dl`）に分離。
  保存スロット（`okaihen` / `official` / `nx2flow`）を
  上書き・退避することは決してなくなった
  （v0.1.0 ではダウンロードが同名スロットを
  `<id>.old-日時` に退避して置き換えていた）
- ダウンロード版 okaihen には引き続き nupvfs 等のプラグインは
  含まれない

## v0.1.0 — 2026-12-16

最初の版（プロトタイプ）。

- プロファイル保存（スナップショット）: 現在の `/kaihen` +
  `hbmenu.nro` を `/switch/hen-switcher/profiles/<id>/` にコピーし、
  ファイルごとのハッシュ（FNV-1a 64）を `profile.txt` に記録
- ワンボタン切替: ステージングにコピー→ハッシュ検証→
  リネーム入れ替え。直前の環境は `/kaihen.prev-日時` に残し、
  削除は一切しない。現在の環境がどのプロファイルとも一致しない
  間は切替・prev 復元を拒否
- プラグイン管理: フラット形式 `*.nso` とフォルダ形式
  `<名前>/<名前>.nso` の両方に対応し、`plugins-disabled/` への
  移動で有効/無効を切替。プロファイル内プラグインの
  見るだけ表示（Xボタン）
- HEN ダウンロード: 公式 kaiHEN（完全セット）、okaihen
  （公式ベースに重ねたセット、nupvfs 不含）、nx2-flow 改変 HEN
  （SeanHeuc ベースに改変 hen/ro を重ねたセット）を GitHub から
  取得してプロファイルとして保存。現在の `/kaihen` には書かない
- prev バックアップからの復元、再起動ボタン
- 日本語 / English 切替（`config.txt` に保存）、
  十字キー＋タッチ操作、ログ出力
  （`/switch/hen-switcher/hen-switcher.log`）
