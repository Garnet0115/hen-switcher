# hen-switcher

**English** | [日本語](#日本語) | [中文](README.zh.md) | [한국어](README.ko.md) | [Español](README.es.md)

A tool for switching between kaiHEN / SeanHeuc fork / okaihen /
nx2-flow modified HEN profiles with one button on Switch 2 (kaiHEN
environment). Plugin management and downloading HEN builds (saved as
profiles) can also be done entirely in the tool itself.
Author: Muse feat.Garnet

*A profile switcher + plugin manager for kaiHEN / okaihen / nx2-flow
modified HEN on Switch 2 (23.0.1, Civ7 autoloader). Snapshots the live
`/kaihen` set, switches between stored profiles with hash verification
and rename-swap, toggles plugins, and can download HEN builds from
GitHub into stored profiles — never touching the live set.*

> **Warning**: v0.1.x is a prototype. Switching and restoring are
> protected by hash verification and rollback, but hardware testing is
> still not sufficient. Always snapshot your current working
> environment first, and make sure you understand the PC recovery steps
> (below) before using it. Use at your own risk.

## Features

- **Profile list and switching**: Switch to a saved profile with one
  button. Switching works as "copy to staging → hash verification →
  rename-swap", and the previous environment is kept as
  `/kaihen.prev-<timestamp>` (along with
  `/hbmenu.prev-<timestamp>.nro`).
  After switching, reboot and re-enter via Civ7 Load Game, or, on a
  supporting HEN, activate it as-is with a reload (see below)
  (switching alone does not change the HEN currently running)
- **List scrolling and family color-coding** (v0.1.6): Even when there
  are more profiles than fit on screen, you can scroll and select with
  D-pad up/down (with hold-to-repeat) and stick up/down. A scrollbar
  appears on the right edge and a position indicator such as "3/12" at
  the top right. The same applies to the plugin list, the prev backup
  list, and the plugin save-destination selection.
  Profiles are color-coded and grouped by family
  (official kaiHEN = blue, okaihen = orange, SeanHeuc fork = purple,
  nx2-flow modified = green, other = gray). They can be told apart by
  the color bar at the left edge of each row and the small tag on the
  right, and they are ordered official → okaihen → SeanHeuc →
  nx2-flow → other. The download screen and save-slot selection use
  the same color-coding. The profile matching the current environment
  has the usual "same as current" badge, and that row is already
  selected when the list opens
- **Snapshot required**: While the current environment does not match
  any profile, neither switching nor prev restore can be performed.
  This is a safeguard against losing an important environment.
  Toggling a plugin enabled/disabled also breaks the match, so
  snapshot again before switching
- **Plugin settings**: Lists the current `/kaihen/plugins/` (both the
  flat form `*.nso` and the folder form `<name>/<name>.nso`) and
  `plugins-disabled/`, and A toggles enabled/disabled by moving them.
  Changes take effect from the next boot. Unknown plugins or leftover
  plugins can stop booting (they can be the cause of the autoloader
  stalling). Pressing X in the profile list shows the plugins inside
  that profile in a view-only display
- **Download HEN**: Fetches from GitHub and saves as a profile
  (the current `/kaihen` is not touched).
  Downloads go to `*-dl` profiles, so they never overwrite or displace
  the snapshot slots (`okaihen` / `official` / `nx2flow`)
  - Official kaiHEN 20261201.1: the complete set of the
    ouncebrew/kaihen date-based release → `official-dl`
    (pinned to this version)
  - Official kaiHEN 1.0.0: the complete set of ouncebrew/kaihen 1.0.0
    → `official100-dl` (a separate option from `official-dl`)
    * **Warning**: According to the 1.0.0 release notes, most
    autoloaders need updates, and it may not boot via Civ VII or
    Minecraft Bedrock (only SmileBASIC 4 is officially supported).
    Downloading only saves a profile, but switching is at your own
    risk. Always keep a known-good profile before trying it.
    hpak / OunceShell are not included
    (a profile is only `kaihen/` + `hbmenu.nro`)
  - SeanHeuc kaiHEN fork: the complete set from SeanHeuc/kaihen
    → `seanheuc-dl`. This is a leading fork that incorporates
    unreleased changes from upstream main (plugin folder form, a
    freeze fix when launching with R held, R-launch fixes for
    Switch 1 / Switch 2 Edition, etc.).
    It is also the base of the nx2-flow modified HEN profile.
    * OunceShell is not included (a profile is only `kaihen/` +
    `hbmenu.nro`)
  - okaihen: a set with okaihen (hen/ro/attach/bootstrap) overlaid on
    the official 20261201.1 base → `okaihen-dl`
    (the base is pinned to the date-based release, not 1.0.0)
    * Plugins such as nupvfs are not included. Copy any plugins you
    need manually from a saved environment
  - nx2-flow modified HEN: a set with nx2-flow's modified hen/ro
    overlaid on the SeanHeuc/kaihen base → `nx2flow-dl`
    (because the fork's README requires the SeanHeuc-based version)
  - If a `*-dl` profile with the same name already exists, the old one
    is moved aside to `profiles/<id>.old-<timestamp>` before saving
    (it is not deleted)
- **Download plugins**: Fetches individual plugins from GitHub and puts
  them into the selected profile (the default is a saved profile.
  They can also be put directly into the current environment, but in
  that case a new snapshot is required before switching). A plugin
  with the same name has the old one moved aside.
  Plugins are placed according to the target profile's form
  (flat / folder), and the NSO magic and hash are verified and recorded
  - ftpd: NerdsMcGee/kaihen-ftpd-plugin (FTP server)
  - ouncerpc: WeWaffles/ouncerpc (Discord Rich Presence.
    A PC-side companion is required separately)
  - kai-menu-music: WeWaffles/kai-menu-music (menu music.
    A selector and WAV files are required separately)
  - seedswap-sig: no standalone distribution. SeedSwap places it
    itself when first adding to HOME (treated as manual placement)
  - nupvfs: no standalone distribution. Keep your existing
    `nupvfs.nso` safe
  - Ultrahand / libinject: built into okaihen. No standalone
    distribution
- **kaiHEN reload** (v0.1.7, Issue #3): On a HEN with hot-reload
  support (official kaiHEN 1.0.0 and later, and forks of that line),
  you can swap to `/kaihen` (hen/ro) on the SD card and restart the
  plugins without rebooting. It can also be chosen from the
  switch-complete screen.
  Support is determined by querying the HEN at startup, and on an
  unsupported HEN (such as the date-based 20261201.1) the reason is
  shown and it is not attempted.
  When the reload finishes, this app closes to the HOME Menu
  (it does not return to hbmenu). On failure, the current HEN keeps
  running
- **Deletion and retention cap** (v0.1.7, Issue #4): In the profile
  list and the prev list, the − button deletes (with a confirmation
  screen).
  The profile matching the current environment and the newest prev
  backup cannot be deleted. Switching the home menu's "retention cap
  for old copies" between unlimited / 3 / 5 / 10 keeps prev backups
  and moved-aside old profiles (`<id>.old-<timestamp>`) up to the cap
  per HEN family, newest first, and automatically deletes older ones
  (changed to per-family in v0.1.8. For example, with a cap of 3,
  3 official, 3 SeanHeuc, and 3 okaihen are each kept. The copy
  matching the current environment and the newest prev are always
  excluded). The default is unlimited, and nothing is automatically
  deleted. The setting is saved as `snapshot_cap=` in `config.txt`
- **File manager** (v0.1.8): Browse the SD card and rename, copy,
  move, delete, and create new folders
  (A: open folder, X: operations, Y: new folder, B: up).
  Folders come first, then name order, and sizes, dates, and free
  space are shown. Copy/move use a destination-folder picker,
  overwrites always ask for confirmation, and free space is checked
  before copying.
  The current environment (`/kaihen`, `/hbmenu.nro`) and this tool's
  folder (`/switch/hen-switcher`) are protected, and while protection
  is enabled (the default) they cannot be deleted, moved, or renamed.
  It can be disabled from the home menu's "File-manager protection",
  but even then a strong confirmation showing the target path appears
  every time before the operation
  (the setting is `filer_protect=on/off` in `config.txt`).
  Places related to other homebrew apps or recovery, such as under
  `/switch` and prev backups, always show a warning
- **Long-row horizontal scrolling** (v0.1.9): When the text of the
  selected row in a list does not fit in the row, after waiting about
  0.8 seconds it scrolls sideways to show the end, pauses briefly,
  returns, and repeats (for both the title line and the description
  line below). Non-selected rows are shown truncated with "…" as
  before. This applies to profile names, plugin names, file names in
  the file manager, download entries, prev backups, plugin
  download/save-destination selection, the home menu, and so on.
  Text never slides under the family color bars/tags or status badges
- **Prev backups**: Return to the previous environment from the
  `/kaihen.prev-*` list (the current environment is moved aside as a
  new prev)
- **Language**: Japanese / English switching
  (saved in `/switch/hen-switcher/config.txt`)
- Controls: D-pad up/down (hold for continuous scrolling) or stick
  up/down to select, A to confirm, B to go back, + to exit. Touch
  selection is also supported

## Installation

1. Download `hen-switcher.nro` from the releases and copy it to
   `/switch/hen-switcher/hen-switcher.nro` on the SD card
2. Boot kaiHEN and open HEN Switcher from hbmenu

## First thing to do (important)

1. On startup, the current environment (whether it looks like okaihen)
   and "whether it has been saved" are shown
2. **First, use "Save current environment" to save the current
   environment to a slot (e.g. `okaihen`).** The current `/kaihen` +
   `hbmenu.nro` are copied wholesale to
   `/switch/hen-switcher/profiles/okaihen/`, and per-file hashes
   (FNV-1a 64) are recorded in `profile.txt`
3. Until saving is done, switching and prev restore cannot be
   performed (see "Features" above)

## Prerequisite (network connection)

A network connection is required only when using the download
features.
Before connecting the console to Wi-Fi, set up 90DNS.

- Primary DNS: `163.172.141.219`
- Secondary DNS: `207.246.121.77` (for Asia/Oceania)
- Disable IPv6, or block it by putting `::` in both IPv6 DNS fields

The only connection destinations are github.com / api.github.com and
GitHub's CDN.
Network (socket/SSL) is initialized only when the download screen is
opened. However, the risk of connecting the console to the network
itself (updates / bans) remains. Use at your own risk.

## Layout on the SD card

```
/kaihen/                              current environment (read by the autoloader)
/hbmenu.nro                           current hbmenu
/kaihen.prev-YYYYMMDD-HHMMSS/         environment just before switching (older ones auto-deleted only when a cap is set)
/hbmenu.prev-YYYYMMDD-HHMMSS.nro      hbmenu just before switching
/switch/hen-switcher/hen-switcher.nro this tool
/switch/hen-switcher/config.txt       language / retention cap / file-manager protection settings
/switch/hen-switcher/hen-switcher.log log (check this if something fails)
/switch/hen-switcher/profiles/<id>/   profile (kaihen/ + hbmenu.nro + profile.txt)
/kaihen/plugins/                      enabled plugins
/kaihen/plugins-disabled/             disabled plugins
```

To create a profile manually, simply place a `kaihen/` folder and
`hbmenu.nro` inside `profiles/<any name>/` and it will appear in the
list (if there is no `profile.txt`, hashes are computed at startup).
The required files are `kaihen/bootstrap.bin`, `kaihen/bin/hen/main`,
`kaihen/bin/ro/main`, and `kaihen/bin/game/main`.

## Safety design

- The write destinations for switching, saving, and downloading are
  only under `/switch/hen-switcher/`, plus the rename-swap of
  `/kaihen` and `/hbmenu.nro`
- Deletion is strictly limited in scope. Manual deletion
  (− button, with confirmation) covers only profiles directly under
  `profiles/` and `kaihen.prev-<timestamp>`, and refuses the profile
  matching the current environment and the newest prev.
  Automatic deletion by the retention cap (default: unlimited,
  per family) also targets only old prev backups and moved-aside old
  profiles
- The file manager handles only inside the SD card (`sdmc:/`).
  The current environment and this tool's folder are protected, and
  while protection is enabled, deletion, moving, and renaming are
  refused. Even if protection is disabled, a strong confirmation
  appears every time. Overwrites also always ask for confirmation
- Before switching, a free-space check and hash verification of the
  staged set are performed, and if they fail, no switch happens
- If a failure occurs partway through renaming, it rolls back in
  reverse order.
  After switching, hashes are verified once more
- Downloads only save profiles and never write to the current
  environment. Dangerous zip paths (absolute paths, `..`) are rejected
- Download destinations are separated into `*-dl` profiles and never
  overwrite snapshot slots

## PC recovery steps

If it no longer boots after switching, insert the SD card into a PC
and:

1. Rename `/kaihen` to something like `/kaihen.bad` (do not delete it)
2. Rename the most recent `/kaihen.prev-<timestamp>` to `/kaihen`
3. If also restoring hbmenu, move `/hbmenu.nro` aside and rename
   `/hbmenu.prev-<timestamp>.nro` to `/hbmenu.nro`
4. Put it back in the console, reboot, and enter via Civ7 Load Game

To restore from a saved profile, copy (or rename)
`profiles/<id>/kaihen` to `/kaihen`.

## Notes

- This is a v0.1.x prototype. Some items remain unverified on hardware
- The downloadable okaihen is combined with the official 20261201.1
  base, and version compatibility is unverified. Always save your
  current working environment first
- Official kaiHEN 1.0.0 (`official100-dl`) is not guaranteed to boot
  with the Civ VII autoloader (see the warning above).
  Before switching, prepare a known-good profile and the PC recovery
  steps

## Build

devkitPro + ounce-devkit (for Switch 2) are required.

```sh
export DEVKITPRO=/opt/devkitpro
make
```

Configuration used during development:

- devkitA64 r29.2, switch-tools, switch-zlib (with minizip bundled)
- libounce 20261127 / libkaihen 20261201.1 (official ouncebrew packages)

The icon (`icon.jpg`) is a binary and is not included in the
repository.
Regenerate it before building (if it is missing, the build uses the
libnx default icon):

```sh
python3 tools/make_icon.py
```

The font is Noto Sans CJK JP (OFL, see `tools/licenses/`), baked at
exactly the sizes used in the UI (26/30/34/38/44/48px) as pre-generated
headers (`source/font_noto*.h`) included in the repository.
String/glyph consistency check:

```sh
python3 tools/check_strings.py
```

Host-side tests (hashes, manifests, safety checks, etc.):

```sh
cd tests && cc -I../source -o host_test host_test.c && ./host_test
```

## History

v0.1.0 was the first version (the latest is v0.1.9).
See [CHANGELOG.md](CHANGELOG.md).

## Credits

- ouncebrew (kaiHEN / libounce / ounce-devkit / kaihen-updater.
  The reload method is modeled on kaihen-updater)
- MarioMasta64 (proposals in Issue #3 / #4)
- Doofenshmirtz-Homebrew-Incorporated (okaihen)
- Olmectron (nx2-flow), SeanHeuc (kaiHEN fork)
- Bundled font: Noto Sans CJK JP
  (SIL Open Font License 1.1, see `tools/licenses/`)

## About the author

I live in Japan and call myself an ideas man. I think I have curiosity and imagination, but I can't program at all, so I leave that side to my reliable partner. Respect to the pioneers around the world. And please, send me your opinions and any edge cases you notice — the more, the better.

## License

GPL-3.0-or-later ([LICENSE](LICENSE)).

## 日本語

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

### 特徴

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

### 入れ方

1. リリースから `hen-switcher.nro` をダウンロードし、SD カードの
   `/switch/hen-switcher/hen-switcher.nro` にコピーする
2. kaiHEN を起動し、hbmenu から HEN Switcher を開く

### 最初にやること（重要）

1. 起動すると現在の環境（okaihen らしいかどうか）と
   「保存済みかどうか」が表示されます
2. **まず「現在の環境を保存する」で今の環境をスロット
   （例: `okaihen`）に保存してください。** 現在の `/kaihen` +
   `hbmenu.nro` が丸ごと `/switch/hen-switcher/profiles/okaihen/`
   にコピーされ、ファイルごとのハッシュ（FNV-1a 64）が
   `profile.txt` に記録されます
3. 保存が済むまで切替・prev 復元は実行できません（上記「特徴」参照）

### 前提（ネット接続）

ダウンロード機能を使う場合のみネット接続が必要です。
本体を Wi-Fi につなぐ前に、90DNS を設定してください。

- 優先DNS: `163.172.141.219`
- 代替DNS: `207.246.121.77`（アジア・オセアニア向け）
- IPv6 は無効化するか、IPv6 の DNS 両方に `::` を入れて塞ぐ

接続先は github.com / api.github.com と GitHub の CDN だけです。
ダウンロード画面を開いたときだけネットワーク（socket/SSL）を
初期化します。ただし本体をネットに接続すること自体のリスク
（更新・BAN）は残ります。自己責任でどうぞ。

### SD カード上の配置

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

### 安全設計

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

### PC での復旧手順

切替後に起動しなくなったら、SD カードを PC に挿して:

1. `/kaihen` を `/kaihen.bad` などにリネーム（消さない）
2. 直前の `/kaihen.prev-日時` を `/kaihen` にリネーム
3. hbmenu も戻す場合は `/hbmenu.nro` を退避して
   `/hbmenu.prev-日時.nro` を `/hbmenu.nro` にリネーム
4. 本体に戻して再起動し、Civ7 の Load Game から入る

保存済みプロファイルから戻す場合は `profiles/<id>/kaihen` を
`/kaihen` にコピー（またはリネーム）してください。

### 注意

- v0.1.x プロトタイプです。実機未検証の項目が残っています
- okaihen のダウンロード版は公式 20261201.1 ベースとの
  組み合わせで、バージョン相性は未検証です。現在の動作環境は
  必ず先に保存してください
- 公式 kaiHEN 1.0.0（`official100-dl`）は Civ VII
  オートローダーで起動できる保証がありません（上記注意参照）。
  切替前に動くプロファイルと PC 復旧手順を用意してください

### ビルド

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

### 履歴

v0.1.0 が最初の版です（最新は v0.1.9）。
[CHANGELOG.md](CHANGELOG.md) を参照してください。

### クレジット

- ouncebrew（kaiHEN / libounce / ounce-devkit / kaihen-updater。
  リロードの方式は kaihen-updater を参考にしています）
- MarioMasta64（Issue #3 / #4 の提案）
- Doofenshmirtz-Homebrew-Incorporated（okaihen）
- Olmectron（nx2-flow）、SeanHeuc（kaiHEN fork）
- 同梱フォント: Noto Sans CJK JP
  （SIL Open Font License 1.1、`tools/licenses/` 参照）

### 作者について

日本在住、自称アイデアマンです。興味と発想力はあるのかと思いますが、プログラミングが全然できないので、そっち方面は頼れる相棒に任せてます。世界中の先駆者に敬意を。そしてみんなの意見や、気になるエッジケースはドシドシ連絡ください。

### ライセンス

GPL-3.0-or-later（[LICENSE](LICENSE)）。
