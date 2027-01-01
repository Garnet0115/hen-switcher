# hen-switcher

Switch 2（kaiHEN環境）で、kaiHEN / SeanHeuc フォーク / okaihen /
nx2-flow 改変 HEN の
プロファイルをワンボタンで切り替えるツールです。プラグイン管理と、
HEN のダウンロード（プロファイルとして保存）も本体だけでできます。
作者: Muse feat.Garnet

*A profile switcher + plugin manager for kaiHEN / okaihen / nx2-flow
modified HEN on Switch 2 (23.0.1, Civ7 autoloader). Snapshots the live
`/kaihen` set, switches between stored profiles with hash verification
and rename-swap, toggles plugins, and can download HEN builds from
GitHub into stored profiles — never touching the live set.*

> **注意**: v0.1.x はプロトタイプです。切替・復元の仕組みは
> ハッシュ検証とロールバックで守られていますが、実機検証はまだ
> 十分ではありません。必ず現在の動作環境を最初に保存し、PC での
> 復旧手順（下記）を把握したうえで使ってください。自己責任でどうぞ。

## 特徴

- **プロファイル一覧・切替**: 保存済みプロファイルへワンボタン切替。
  切替は「ステージングにコピー→ハッシュ検証→リネーム入れ替え」で
  行い、直前の環境は `/kaihen.prev-日時`（と
  `/hbmenu.prev-日時.nro`）に残ります。
  切替後は再起動して Civ7 の Load Game から入り直すか、
  対応 HEN ならリロード（下記）でそのまま有効化できます
  （切替だけでは今動いている HEN は変わりません）
- **一覧のスクロールと派生の色分け**（v0.1.6）: プロファイルが
  画面に収まらない数でも、十字キー上下（長押しリピートあり）と
  スティック上下でスクロールして選べます。右端にスクロールバー、
  右上に「3/12」のような位置表示が出ます。プラグイン一覧、
  prev バックアップ一覧、プラグイン保存先選択も同じです。
  プロファイルは派生ごとに色分け・グループ化されます
  （公式 kaiHEN=青、okaihen=橙、SeanHeuc フォーク=紫、
  nx2-flow 改変=緑、その他=灰）。行の左端の色バーと右側の
  小さなタグで見分けられ、並びも公式→okaihen→SeanHeuc→
  nx2-flow→その他の順にまとまります。ダウンロード画面と
  保存スロット選択も同じ色分けです。現在の環境と一致する
  プロファイルには従来どおり「現在と同じ」バッジが付き、
  一覧を開いたとき最初からその行が選択されています
- **保存（スナップショット）必須**: 現在の環境がどのプロファイルとも
  一致しない間は、切替も prev 復元も実行できません。大事な環境を
  失わないための仕組みです。プラグインを有効/無効に切り替えた後も
  一致しなくなるので、切替前に再保存してください
- **プラグイン設定**: 現在の `/kaihen/plugins/`（フラット形式
  `*.nso` とフォルダ形式 `<名前>/<名前>.nso` の両方）と
  `plugins-disabled/` を一覧し、A で有効/無効を移動切替。
  変更は次回起動から有効です。不明なプラグインや残ったプラグインは
  起動を止めることがあります（オートローダーが止まる原因に
  なります）。プロファイル一覧で X を押すと、そのプロファイル内の
  プラグインを見るだけ表示できます
- **HEN をダウンロード**: GitHub から取得してプロファイル
  として保存します（現在の `/kaihen` は触りません）。
  ダウンロード先は `*-dl` プロファイルなので、保存スロット
  （`okaihen` / `official` / `nx2flow`）を上書き・退避することは
  決してありません
  - 公式 kaiHEN 20261201.1: ouncebrew/kaihen 日付版の完全セット
    → `official-dl`（この版に固定しています）
  - 公式 kaiHEN 1.0.0: ouncebrew/kaihen 1.0.0 の完全セット
    → `official100-dl`（`official-dl` とは別の選択肢です）
    ※ **注意**: 1.0.0 のリリースノートによると、ほとんどの
    オートローダーは更新が必要で、Civ VII や Minecraft Bedrock
    経由では起動できない可能性があります（公式サポートは
    SmileBASIC 4 のみ）。ダウンロードはプロファイル保存のみ
    ですが、切替は自己責任です。必ず動くプロファイルを
    残したうえで試してください。hpak / OunceShell は含まれません
    （プロファイルは `kaihen/` + `hbmenu.nro` のみ）
  - SeanHeuc kaiHEN フォーク: SeanHeuc/kaihen の完全セット
    → `seanheuc-dl`。本家 main の未リリース変更を取り込んだ
    先行フォークです（プラグインフォルダ形式、R 長押し起動時の
    フリーズ修正、Switch 1 / Switch 2 Edition の R 起動修正など）。
    nx2-flow 改変 HEN プロファイルの土台もこのフォークです。
    ※ OunceShell は含まれません（プロファイルは `kaihen/` +
    `hbmenu.nro` のみ）
  - okaihen: 公式 20261201.1 ベースに okaihen
    （hen/ro/attach/bootstrap）を重ねたセット → `okaihen-dl`
    （土台は 1.0.0 ではなく日付版に固定しています）
    ※ nupvfs 等のプラグインは含まれません。必要なプラグインは
    保存済み環境から手動でコピーしてください
  - nx2-flow 改変 HEN: SeanHeuc/kaihen ベースに nx2-flow の
    改変 hen/ro を重ねたセット → `nx2flow-dl`
    （fork の README が SeanHeuc 版ベースを要求するため）
  - 同名の `*-dl` プロファイルがある場合は、古い方を
    `profiles/<id>.old-日時` に退避してから保存します（削除しません）
- **プラグインをダウンロード**: 個別プラグインを GitHub から取得して、
  選択したプロファイルに入れます（デフォルトは保存済みプロファイル。
  現在の環境へ直接入れることもできますが、その場合は切替前に
  再保存が必要です）。同名プラグインは古い方を退避します。
  対象プロファイルの形式（フラット／フォルダ）に合わせて配置し、
  NSO マジックとハッシュを検証・記録します
  - ftpd: NerdsMcGee/kaihen-ftpd-plugin（FTP サーバー）
  - ouncerpc: WeWaffles/ouncerpc（Discord Rich Presence。
    PC 側 companion が別途必要です）
  - kai-menu-music: WeWaffles/kai-menu-music（メニュー音楽。
    selector と WAV が別途必要です）
  - seedswap-sig: 単体配布なし。SeedSwap が初回 HOME 追加時に
    自身で配置します（手動配置扱い）
  - nupvfs: 単体配布なし。今ある `nupvfs.nso` を保管してください
  - Ultrahand / libinject: okaihen に内蔵。単体配布はありません
- **kaiHEN リロード**（v0.1.7、Issue #3）: ホットリロード対応
  HEN（公式 kaiHEN 1.0.0 以降と、その系統のフォーク）では、
  再起動なしで SD カード上の `/kaihen`（hen/ro）へ入れ替え、
  プラグインも再起動できます。切替完了画面からも選べます。
  対応可否は起動時に HEN へ問い合わせて判定し、非対応
  （日付版 20261201.1 など）では理由を表示して実行しません。
  リロードが終わるとこのアプリは HOME 画面へ閉じます
  （hbmenu には戻りません）。失敗時は今の HEN が動き続けます
- **削除と保存上限**（v0.1.7、Issue #4）: プロファイル一覧と
  prev 一覧で − ボタンから削除できます（確認画面あり）。
  現在の環境と同じプロファイルと、最新の prev バックアップは
  削除できません。ホームの「古いコピーの保存上限」で
  無制限／3／5／10 を切り替えると、prev バックアップと
  退避された旧プロファイル（`<id>.old-日時`）を HEN の系統ごとに
  新しい順で上限まで残し、古いものを自動削除します
  （v0.1.8 で系統ごとに変更。例えば上限 3 なら公式 3、SeanHeuc 3、
  okaihen 3 がそれぞれ残ります。現在の環境と同じコピーと最新の
  prev は常に対象外）。初期値は無制限で、自動削除は一切
  しません。設定は `config.txt` の `snapshot_cap=` に保存されます
- **ファイル管理**（v0.1.8）: SD カードの中を一覧して、
  名前変更・コピー・移動・削除・新規フォルダ作成ができます
  （A: フォルダを開く、X: 操作、Y: 新規フォルダ、B: 上へ）。
  フォルダが先、名前順に並び、サイズと日時、空き容量が
  表示されます。コピー・移動は保存先フォルダを選ぶ方式で、
  上書きは必ず確認し、コピー前には空き容量を確認します。
  現在の環境（`/kaihen`、`/hbmenu.nro`）とこのツールの
  フォルダ（`/switch/hen-switcher`）は保護対象で、保護が
  有効（初期値）な間は削除・移動・名前変更できません。
  ホームの「ファイル管理の保護」で無効にもできますが、その
  場合も実行前に毎回、対象パスを出す強い確認が出ます
  （設定は `config.txt` の `filer_protect=on/off`）。
  `/switch` 配下や prev バックアップなど、他の自作アプリや
  復旧に関係する場所は常に警告が出ます
- **長い行の横スクロール**（v0.1.9）: 一覧で選択中の行の文字が
  行に収まらないとき、約0.8秒待ってから横にスクロールして末尾まで
  見せ、少し止まって戻る、を繰り返します（タイトル行と下の
  説明行の両方）。選択していない行は従来どおり「…」で省略表示
  です。プロファイル名、プラグイン名、ファイル管理の
  ファイル名、ダウンロード項目、prev バックアップ、プラグインの
  ダウンロード／保存先選択、ホームメニューなどが対象です。
  派生の色バー・タグや状態バッジの下に文字が潜り込むことは
  ありません
- **prev バックアップ**: `/kaihen.prev-*` の一覧から直前の環境に
  戻せます（現在の環境は新しい prev として退避されます）
- **言語**: 日本語 / English 切替
  （`/switch/hen-switcher/config.txt` に保存）
- 操作: 十字キー上下（長押しで連続スクロール）かスティック上下で
  選択、A 決定、B 戻る、+ 終了。タッチでも選べます

## 入れ方

1. リリースから `hen-switcher.nro` をダウンロードし、SD カードの
   `/switch/hen-switcher/hen-switcher.nro` にコピーする
2. kaiHEN を起動し、hbmenu から HEN Switcher を開く

## 最初にやること（重要）

1. 起動すると現在の環境（okaihen らしいかどうか）と
   「保存済みかどうか」が表示されます
2. **まず「現在の環境を保存する」で今の環境をスロット
   （例: `okaihen`）に保存してください。** 現在の `/kaihen` +
   `hbmenu.nro` が丸ごと `/switch/hen-switcher/profiles/okaihen/`
   にコピーされ、ファイルごとのハッシュ（FNV-1a 64）が
   `profile.txt` に記録されます
3. 保存が済むまで切替・prev 復元は実行できません（上記「特徴」参照）

## 前提（ネット接続）

ダウンロード機能を使う場合のみネット接続が必要です。
本体を Wi-Fi につなぐ前に、90DNS を設定してください。

- 優先DNS: `163.172.141.219`
- 代替DNS: `207.246.121.77`（アジア・オセアニア向け）
- IPv6 は無効化するか、IPv6 の DNS 両方に `::` を入れて塞ぐ

接続先は github.com / api.github.com と GitHub の CDN だけです。
ダウンロード画面を開いたときだけネットワーク（socket/SSL）を
初期化します。ただし本体をネットに接続すること自体のリスク
（更新・BAN）は残ります。自己責任でどうぞ。

## SD カード上の配置

```
/kaihen/                              現在の環境（オートローダーが読む）
/hbmenu.nro                           現在の hbmenu
/kaihen.prev-YYYYMMDD-HHMMSS/         切替直前の環境（上限設定時のみ古いものから自動削除）
/hbmenu.prev-YYYYMMDD-HHMMSS.nro      切替直前の hbmenu
/switch/hen-switcher/hen-switcher.nro このツール
/switch/hen-switcher/config.txt       言語・保存上限・ファイル管理保護設定
/switch/hen-switcher/hen-switcher.log ログ（失敗したらこれを見てください）
/switch/hen-switcher/profiles/<id>/   プロファイル（kaihen/ + hbmenu.nro + profile.txt）
/kaihen/plugins/                      有効なプラグイン
/kaihen/plugins-disabled/             無効化したプラグイン
```

手動でプロファイルを作る場合は、`profiles/<好きな名前>/` の中に
`kaihen/` フォルダと `hbmenu.nro` を置くだけで一覧に現れます
（`profile.txt` が無ければ起動時にハッシュを計算します）。
必須ファイルは `kaihen/bootstrap.bin`、`kaihen/bin/hen/main`、
`kaihen/bin/ro/main`、`kaihen/bin/game/main` です。

## 安全設計

- 切替・保存・ダウンロードの書き込み先は
  `/switch/hen-switcher/` 配下と、`/kaihen`・`/hbmenu.nro` の
  リネーム入れ替えだけです
- 削除は範囲を厳密に限定します。手動削除（− ボタン、確認あり）は
  `profiles/` 直下のプロファイルと `kaihen.prev-日時` のみで、
  現在の環境と同じプロファイルと最新の prev は拒否します。
  保存上限（初期値: 無制限、系統ごと）による自動削除も、古い
  prev と退避済み旧プロファイルだけが対象です
- ファイル管理は SD カード内（`sdmc:/`）だけを扱います。
  現在の環境とこのツールのフォルダは保護対象で、保護が有効な
  間は削除・移動・名前変更を拒否します。保護を無効にした場合も
  毎回強い確認が出ます。上書きも必ず確認します
- 切替前に空き容量チェックと、ステージングしたセットの
  ハッシュ検証を行い、失敗したら切り替えません
- リネーム途中で失敗したら逆順にロールバックします。
  切替後にもう一度ハッシュ検証します
- ダウンロードはプロファイル保存のみで、現在の環境には
  書きません。zip の危険なパス（絶対パス・`..`）は拒否します
- ダウンロード先は `*-dl` プロファイルに分離され、保存スロットを
  上書きすることはありません

## PC での復旧手順

切替後に起動しなくなったら、SD カードを PC に挿して:

1. `/kaihen` を `/kaihen.bad` などにリネーム（消さない）
2. 直前の `/kaihen.prev-日時` を `/kaihen` にリネーム
3. hbmenu も戻す場合は `/hbmenu.nro` を退避して
   `/hbmenu.prev-日時.nro` を `/hbmenu.nro` にリネーム
4. 本体に戻して再起動し、Civ7 の Load Game から入る

保存済みプロファイルから戻す場合は `profiles/<id>/kaihen` を
`/kaihen` にコピー（またはリネーム）してください。

## 注意

- v0.1.x プロトタイプです。実機未検証の項目が残っています
- okaihen のダウンロード版は公式 20261201.1 ベースとの
  組み合わせで、バージョン相性は未検証です。現在の動作環境は
  必ず先に保存してください
- 公式 kaiHEN 1.0.0（`official100-dl`）は Civ VII
  オートローダーで起動できる保証がありません（上記注意参照）。
  切替前に動くプロファイルと PC 復旧手順を用意してください

## ビルド

devkitPro + ounce-devkit（Switch 2向け）が必要です。

```sh
export DEVKITPRO=/opt/devkitpro
make
```

開発時に使った構成:

- devkitA64 r29.2、switch-tools、switch-zlib（minizip同梱）
- libounce 20261127 / libkaihen 20261201.1（ouncebrew公式パッケージ）

アイコン（`icon.jpg`）はバイナリのためリポジトリには含めていません。
ビルド前に再生成してください（無い場合は libnx のデフォルト
アイコンでビルドされます）:

```sh
python3 tools/make_icon.py
```

フォントは Noto Sans CJK JP（OFL、`tools/licenses/` 参照）を
UI で使うサイズ（26/30/34/38/44/48px）ぴったりで焼き込んだ
生成済みヘッダー（`source/font_noto*.h`）を同梱しています。
文字列とグリフの整合チェック:

```sh
python3 tools/check_strings.py
```

ホスト側テスト（ハッシュ、マニフェスト、安全判定など）:

```sh
cd tests && cc -I../source -o host_test host_test.c && ./host_test
```

## 履歴

v0.1.0 が最初の版です（最新は v0.1.9）。
[CHANGELOG.md](CHANGELOG.md) を参照してください。

## クレジット

- ouncebrew（kaiHEN / libounce / ounce-devkit / kaihen-updater。
  リロードの方式は kaihen-updater を参考にしています）
- MarioMasta64（Issue #3 / #4 の提案）
- Doofenshmirtz-Homebrew-Incorporated（okaihen）
- Olmectron（nx2-flow）、SeanHeuc（kaiHEN fork）
- 同梱フォント: Noto Sans CJK JP
  （SIL Open Font License 1.1、`tools/licenses/` 参照）

## 作者について

日本在住、自称アイデアマンです。
興味と発想力はあるのかと思いますが、プログラミングが全然できないので、そっち方面は頼れる相棒に任せてます。
世界中の先駆者に敬意を。
そしてみんなの意見や、気になるエッジケースはドシドシ連絡ください。

## ライセンス

GPL-3.0-or-later（[LICENSE](LICENSE)）。

## English

hen-switcher switches kaiHEN profiles (official kaiHEN / SeanHeuc
fork / okaihen / nx2-flow modified HEN) on Switch 2 (23.0.1, Civ7 autoloader), manages
plugins, and can download HEN builds from GitHub into stored profiles.
Author: Muse feat.Garnet.

> **Warning:** v0.1.x is a prototype and not yet fully
> hardware-verified. Snapshot your current working set first, and know
> the PC recovery steps below before switching. Use at your own risk.

Install: download `hen-switcher.nro` from the releases, copy it to
`/switch/hen-switcher/` on the SD card, and launch from hbmenu.

First run: snapshot the current set into a slot (e.g. `okaihen`)
before anything else. Switching and prev-restore are refused until the
live `/kaihen` + `hbmenu.nro` exactly match a stored profile manifest
(per-file FNV-1a 64 hashes in `profile.txt`). Toggling a plugin also
breaks the match; snapshot again before switching.

Features:

- One-button profile switch: stage copy -> hash verify -> rename-swap.
  The previous set is kept as `/kaihen.prev-<timestamp>` (+ hbmenu
  backup). The switch alone does not change the running HEN:
  reboot + Civ7 Load Game re-entry, or hot-reload (below) on a
  supporting HEN, applies the new set
- Plugin manager for the live set: both flat `*.nso` and folder
  `<name>/<name>.nso` layouts, toggle via `plugins-disabled/`, applies
  next boot. Unknown/leftover plugins can stall boot. Read-only plugin
  list per profile (X in the profile list)
- In-tool HEN download from GitHub into a stored profile only (live
  set untouched; keep 90DNS as-is — primary `163.172.141.219`,
  secondary `207.246.121.77` for Asia/Oceania, IPv6 blocked):
  official kaiHEN 20261201.1 full set (`official-dl`, pinned to
  the date-based line); official kaiHEN 1.0.0 full set as a
  separate entry (`official100-dl`) — **warning:** its release
  notes say most autoloaders need updates and Civ VII / Minecraft
  Bedrock may not load it (only SmileBASIC 4 is officially
  supported), so switching to it is at your own risk; keep a
  known-good profile. hpak / OunceShell are not included.
  SeanHeuc kaiHEN fork
  full set (`seanheuc-dl`, a fork ahead of upstream — plugin folders,
  R-launch freeze fix, Switch 1 / Switch 2 Edition R-launch fixes;
  also the base of the nx2-flow profile; OunceShell not included);
  okaihen overlaid on the
  official 20261201.1 base (`okaihen-dl`, no nupvfs or other
  plugins included);
  nx2-flow modified hen/ro overlaid on the SeanHeuc base its README
  requires (`nx2flow-dl`). Downloads go to `*-dl` profiles and can
  never overwrite or displace a snapshot slot; an existing `*-dl`
  profile is moved aside to `<id>.old-<timestamp>`, never deleted
- Hot reload (v0.1.7, Issue #3): on a HEN with hot reload
  (official kaiHEN 1.0.0+ and forks based on it), replace the
  running HEN/RO with `/kaihen` on the SD card and restart the
  plugins, without rebooting; also offered right after a switch.
  Support is probed from the running HEN at startup; on an
  unsupported HEN (date-based builds such as 20261201.1) the tool
  explains and does not attempt it. After a reload the app closes
  to the HOME Menu (not hbmenu); on failure the old HEN keeps
  running
- Deletion + retention cap (v0.1.7, Issue #4): Minus in the
  profile / prev lists deletes a stored profile or an old prev
  backup, with confirmation. The profile matching the live set
  and the newest prev backup can never be deleted. The home-menu
  cap (unlimited / 3 / 5 / 10, default unlimited, saved as
  `snapshot_cap=` in `config.txt`) prunes old copies only — prev
  backups and moved-aside profiles, per HEN family since v0.1.8
  (cap 3 keeps 3 official + 3 SeanHeuc + 3 okaihen), oldest
  first — never the live-matching copy or the newest prev
- File manager (v0.1.8): browse the SD card; rename / copy /
  move / delete / create folder (A open, X operations, Y new
  folder, B up), folders first then name, with sizes, dates and
  free space. Copy/move pick a destination folder; overwrites
  always confirm; copy checks free space first. The live set
  (`/kaihen`, `/hbmenu.nro`) and this tool's own folder
  (`/switch/hen-switcher`) are protected: while protection is ON
  (default) they cannot be deleted, moved or renamed in the
  filer. The home-menu "File-manager protection" setting can
  turn it OFF, but then every such operation still shows a
  strong confirmation naming the path (saved as
  `filer_protect=on/off` in `config.txt`). `/switch` and
  kaihen-adjacent paths (prev backups) always warn
- Long-row marquee (v0.1.9): when the selected list row's text
  (title and sub line) is wider than the row, it rests about
  0.8s in ellipsis form, scrolls sideways to reveal the end,
  pauses, scrolls back, and loops while selected. Non-selected
  rows stay ellipsis-truncated. Applies to profile names,
  plugin names, filer filenames, download entries, prev
  backups, plugin download/target rows and the home menu; text
  never slides under family color bars/tags or status badges
- Prev-backup restore, JA/EN toggle persisted in `config.txt`,
  D-pad/stick (hold to keep scrolling) + touch. Lists scroll with a
  scrollbar and a position indicator (e.g. 3/12); profiles are
  color-coded and grouped by HEN family (official blue, okaihen
  orange, SeanHeuc purple, nx2-flow green, other gray), with the
  profile matching the live set badged and pre-selected.
  Log at `/switch/hen-switcher/hen-switcher.log`

Safety: switch/snapshot/download writes are limited to
`/switch/hen-switcher/` plus the rename-swap of `/kaihen` and
`/hbmenu.nro`. Profile/prev deletion is scoped to
`profiles/<id>` and `kaihen.prev-<timestamp>` (+ its hbmenu file),
with the live-matching profile and newest prev always refused.
The file manager stays inside `sdmc:/`; the live set and the
tool's own folder are protected (toggleable, default ON, strong
confirmation when OFF), and overwrites always confirm. Free-space check and hash
verification run before switching; rename failures roll back in
reverse order; the swapped set is verified again afterwards.
Dangerous zip paths (absolute, `..`) are rejected.

PC recovery: rename `/kaihen` aside, rename the newest
`/kaihen.prev-*` back to `/kaihen` (same for hbmenu), reboot, re-enter
via Civ7 Load Game. Or copy `profiles/<id>/kaihen` to `/kaihen`.

Build: devkitPro + ounce-devkit, `export DEVKITPRO=/opt/devkitpro &&
make`. `icon.jpg` is a binary and not in git; regenerate it with
`python3 tools/make_icon.py` before building (otherwise the libnx
default icon is used). Host tests:
`cd tests && cc -I../source -o host_test host_test.c && ./host_test`.

License: GPL-3.0-or-later. Bundled font: Noto Sans CJK JP (OFL 1.1,
see `tools/licenses/`).

## About the author

I live in Japan and call myself an ideas man. I think I have curiosity and imagination, but I can't program at all, so I leave that side to my reliable partner. Respect to the pioneers around the world. And please, send me your opinions and any edge cases you notice — the more, the better.
