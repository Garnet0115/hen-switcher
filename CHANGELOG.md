# Changelog

## v0.1.5 — 2026-12-30

- 公式 kaiHEN 1.0.0 のダウンロード失敗を修正（Issue #2）。
  1.0.0 でアセット名が `kaiHEN-<タグ>.zip` から
  `kaihen_1_0_0.zip` に変わり、完全一致で探す従来の判定では
  拾えなくなっていました
- 公式 kaiHEN を2つの選択肢に分離しました。日付版
  20261201.1（`official-dl`、この版に固定）と 1.0.0
  （`official100-dl`、別プロファイルとして保存）。
  1.0.0 が既存の `official-dl` を置き換えることはありません
- **注意**: 1.0.0 のリリースノートによると、ほとんどの
  オートローダーは更新が必要で、Civ VII 経由では起動できない
  可能性があります（公式サポートは SmileBASIC 4 のみ）。
  ダウンロード画面と README に警告を表示します。切替は
  自己責任で、動くプロファイルを残してください
- okaihen ダウンロード版の土台も公式 20261201.1 に固定
  しました（1.0.0 を土台にしません）

## v0.1.4 — 2026-12-25

- HEN ダウンロード先に SeanHeuc kaiHEN フォーク
  （SeanHeuc/kaihen）を追加（Issue #1 の要望）。完全セットを
  `seanheuc-dl` プロファイルとして保存します。本家先行フォーク
  （プラグインフォルダ形式、R 長押し起動時のフリーズ修正、
  Switch 1 / Switch 2 Edition の R 起動修正など）で、
  nx2-flow 改変 HEN プロファイルの土台でもあります。
  OunceShell は含みません（プロファイルは `kaihen/` +
  `hbmenu.nro` のみ）
- 必須ファイル判定が `kaihen/bin/bootstrap.bin` 配置
  （SeanHeuc 20261219.1 以降）も受け付けるようになりました。
  従来の `kaihen/bootstrap.bin` 配置もそのまま有効です

## v0.1.3 — 2026-12-25

- 起動時の黒画面対策（Issue #1）。最初の画面を描く前に
  `/kaihen` 全体を走査・ハッシュ計算するため、大きな
  `/kaihen/contents/` 等がある環境では分単位で真っ黒に
  見えることがあった。走査の前に「スキャン中… / Scanning...」
  を表示するよう変更（起動時・切替やダウンロード後の再走査・
  スナップショット保存時のハッシュ計算の前）。走査範囲や
  スナップショット・切替の意味論は変更なし
- ログに `rescan: start` / `rescan: done` を追加

## v0.1.2 — 2026-12-18

- 日本語フォントの漢字を大幅に拡張（JIS 第一水準 2965 字まで収録）。
  v0.1.1 では収録漢字が少なく「同じ」「大切」「電源」「改変」等が
  ひらがな表記になっていたのを、自然な漢字表記に戻した。
  `tools/check_strings.py` は strings.h だけでなく main.c 等の
  文字列リテラルも検査するよう強化
- プラグイン個別ダウンロードを追加。ftpd
  （NerdsMcGee/kaihen-ftpd-plugin）、ouncerpc（WeWaffles/ouncerpc）、
  kai-menu-music（WeWaffles/kai-menu-music）を GitHub から取得し、
  選択したプロファイル（デフォルト）または現在の環境へ配置。
  フラット／フォルダ形式は対象に合わせて判定し、NSO マジック検証と
  ハッシュ記録、同名プラグインの退避を行う。プロファイルへ入れた
  場合は profile.txt のマニフェストも更新する。現在の環境へ
  入れた場合は切替前の再保存を案内する
- seedswap-sig（SeedSwap が自身で配置、単体配布なし）、nupvfs
  （単体配布なし）、Ultrahand / libinject（okaihen 内蔵）は
  カタログに理由付きで表示のみ
- .nro サイズは漢字拡張のため約 5.3 MB になった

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
