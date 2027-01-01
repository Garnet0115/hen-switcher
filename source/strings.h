// strings.h - UI string table (Japanese / English).
// T(STR_xxx) resolves through g_lang (0 = Japanese, 1 = English;
// defined in main.c before this header is included).
// Japanese text uses only glyphs baked into the bundled font atlas
// (see font_data.h charset); tools/check_strings.py verifies this.

#ifndef HEN_SWITCHER_STRINGS_H
#define HEN_SWITCHER_STRINGS_H

enum StrId {
    STR_TITLE,
    STR_SUBTITLE,
    STR_MENU_PROFILES,
    STR_MENU_PLUGINS,
    STR_MENU_DOWNLOAD,
    STR_MENU_PREV,
    STR_MENU_LANG,
    STR_CURRENT,
    STR_GUESS_OKAIHEN_FOLDER,
    STR_GUESS_OKAIHEN_FLAT,
    STR_GUESS_UNKNOWN,
    STR_GUESS_NONE,
    STR_SNAPSHOT_OK,
    STR_SNAPSHOT_MISSING,
    STR_SNAPSHOT_NOW,
    STR_HINT_HOME,
    STR_HINT_LIST,
    STR_HINT_BACK,
    STR_SELECT,
    STR_BACK,
    STR_CANCEL,
    STR_CONFIRM,
    STR_YES_SWITCH,
    STR_PROFILES_TITLE,
    STR_NO_PROFILES,
    STR_PROFILE_SWITCHABLE,
    STR_PROFILE_INCOMPLETE,
    STR_MATCHES_CURRENT,
    STR_SWITCH_CONFIRM_TITLE,
    STR_SWITCH_CONFIRM_BODY,
    STR_SWITCH_REFUSED_NOSNAP,
    STR_SWITCH_REFUSED_INCOMPLETE,
    STR_SNAPSHOT_PICK_TITLE,
    STR_SNAPSHOT_PICK_BODY,
    STR_SNAPSHOT_EXISTS,
    STR_SNAPSHOT_DONE,
    STR_WORKING,
    STR_SCANNING,
    STR_SWITCH_DONE_TITLE,
    STR_SWITCH_DONE_BODY,
    STR_REBOOT_NOW,
    STR_EXIT_LATER,
    STR_PLUGINS_TITLE,
    STR_PLUGINS_WARN,
    STR_NO_PLUGINS,
    STR_PLUGIN_ON,
    STR_PLUGIN_OFF,
    STR_PLUGIN_OTHER,
    STR_PLUGIN_TOGGLED,
    STR_PROFILE_PLUGINS_TITLE,
    STR_DOWNLOAD_TITLE,
    STR_DOWNLOAD_NOTE,
    STR_DOWNLOAD_CHECKING,
    STR_DOWNLOAD_LATEST,
    STR_DOWNLOAD_VERSION,
    STR_DOWNLOAD_CONFIRM_BODY,
    STR_DOWNLOADING,
    STR_DOWNLOAD_DONE,
    STR_DOWNLOAD_FAILED,
    STR_SRC_OFFICIAL,
    STR_SRC_OFFICIAL100,
    STR_SRC_SEANHEUC,
    STR_SRC_OKAIHEN,
    STR_SRC_NX2FLOW,
    STR_SRC_OFFICIAL_DESC,
    STR_SRC_OFFICIAL100_DESC,
    STR_SRC_SEANHEUC_DESC,
    STR_SRC_OKAIHEN_DESC,
    STR_SRC_NX2FLOW_DESC,
    STR_PREV_TITLE,
    STR_NO_PREV,
    STR_PREV_RESTORE_CONFIRM,
    STR_ERROR_TITLE,
    STR_OK,
    STR_FILES,
    STR_SIZE_MB,
    STR_CREATED,
    STR_BASE,
    STR_SOURCE,
    STR_MENU_PLUGIN_DL,
    STR_PLUGIN_DL_TITLE,
    STR_PLUGIN_DL_NOTE,
    STR_PLUGIN_MANUAL,
    STR_PLUGIN_UNAVAILABLE,
    STR_PLUGIN_TARGET_TITLE,
    STR_PLUGIN_TARGET_LIVE,
    STR_PLUGIN_DL_CONFIRM_BODY,
    STR_PLUGIN_DL_DONE,
    STR_PLUGIN_DL_LIVE_DONE,
    STR_PLUGIN_DESC_FTPD,
    STR_PLUGIN_DESC_OUNCERPC,
    STR_PLUGIN_DESC_MENUMUSIC,
    STR_PLUGIN_DESC_SEEDSWAP_SIG,
    STR_PLUGIN_DESC_NUPVFS,
    STR_PLUGIN_DESC_ULTRAHAND,
    STR_FAMILY_OFFICIAL,
    STR_FAMILY_OKAIHEN,
    STR_FAMILY_SEANHEUC,
    STR_FAMILY_NX2FLOW,
    STR_FAMILY_OTHER,
    STR_MENU_RELOAD,
    STR_MENU_CAP,
    STR_CAP_UNLIMITED,
    STR_RELOAD_TITLE,
    STR_RELOAD_BODY,
    STR_RELOAD_UNSUPPORTED,
    STR_RELOAD_NO_SESSION,
    STR_RELOAD_CONFIRM_BODY,
    STR_RELOAD_NOW,
    STR_RELOAD_WORKING,
    STR_RELOAD_DONE,
    STR_RELOAD_FAILED,
    STR_RELOAD_PROTOCOL,
    STR_DELETE,
    STR_DELETE_CONFIRM_TITLE,
    STR_DELETE_CONFIRM_BODY,
    STR_DELETE_REFUSED_LIVE,
    STR_DELETE_REFUSED_NEWEST_PREV,
    STR_DELETE_DONE,
    STR_CAP_TITLE,
    STR_CAP_BODY,
    STR_CAP_CONFIRM_BODY,
    STR_MENU_FILER,
    STR_FILER_TITLE,
    STR_FILER_HINT,
    STR_FILER_EMPTY,
    STR_FILER_FOLDER,
    STR_FILER_OPS_TITLE,
    STR_FILER_RENAME,
    STR_FILER_COPY,
    STR_FILER_MOVE,
    STR_FILER_DELETE,
    STR_FILER_NEW_FOLDER,
    STR_FILER_PICK_DEST,
    STR_FILER_PASTE_HERE,
    STR_FILER_PROTECTED,
    STR_FILER_WARN,
    STR_FILER_OVERWRITE,
    STR_FILER_EXISTS,
    STR_FILER_DONE,
    STR_FILER_FAILED,
    STR_FILER_NAME_PROMPT,
    STR_FILER_FOLDER_PROMPT,
    STR_FILER_FREE,
    STR_FILER_ITEMS,
    STR_FILER_PROTECT,
    STR_FILER_PROTECT_ON,
    STR_FILER_PROTECT_OFF,
    STR_FILER_PROTECT_BODY,
    STR_FILER_PROTECTED_OFF_CONFIRM,
    STR_COUNT
};

static const char* const STRINGS_JA[STR_COUNT] = {
    [STR_TITLE] = "HEN 切替",
    [STR_SUBTITLE] = "kaiHEN / okaihen プロファイル切替とプラグイン設定",
    [STR_MENU_PROFILES] = "プロファイル一覧・切替",
    [STR_MENU_PLUGINS] = "プラグイン設定（現在の環境）",
    [STR_MENU_DOWNLOAD] = "HEN をダウンロード",
    [STR_MENU_PREV] = "直前の環境に戻す（prev バックアップ）",
    [STR_MENU_LANG] = "言語 / Language",
    [STR_CURRENT] = "現在の環境",
    [STR_GUESS_OKAIHEN_FOLDER] = "okaihen らしい（フォルダ形式プラグイン）",
    [STR_GUESS_OKAIHEN_FLAT] = "okaihen らしい（nupvfs あり）",
    [STR_GUESS_UNKNOWN] = "公式 kaiHEN かHEN（改変版） か不明",
    [STR_GUESS_NONE] = "/kaihen が見つかりません",
    [STR_SNAPSHOT_OK] = "現在の環境は保存済みプロファイルと同じです",
    [STR_SNAPSHOT_MISSING] = "現在の環境は未保存です。切替の前に保存が必要です",
    [STR_SNAPSHOT_NOW] = "現在の環境を保存する",
    [STR_HINT_HOME] = "上下: 選択  A: 決定  +: 終了",
    [STR_HINT_LIST] = "上下/スティック: 選択  A: 決定  B: 戻る",
    [STR_HINT_BACK] = "B: 戻る",
    [STR_SELECT] = "決定",
    [STR_BACK] = "戻る",
    [STR_CANCEL] = "取消",
    [STR_CONFIRM] = "確認",
    [STR_YES_SWITCH] = "切替を実行",
    [STR_PROFILES_TITLE] = "プロファイル",
    [STR_NO_PROFILES] = "保存済みプロファイルがありません。\nまず現在の環境を保存してください。",
    [STR_PROFILE_SWITCHABLE] = "切替可能",
    [STR_PROFILE_INCOMPLETE] = "不足ファイルあり（切替不可）",
    [STR_MATCHES_CURRENT] = "現在と同じ",
    [STR_SWITCH_CONFIRM_TITLE] = "このプロファイルに切り替えますか？",
    [STR_SWITCH_CONFIRM_BODY] =
        "現在の /kaihen は kaihen.prev-日時 に退避されます（削除されません）。\n"
        "切替は次回起動から有効です。今動いている HEN は変わりません。\n"
        "切替後は再起動して Civ7 の Load Game から入り直してください。",
    [STR_SWITCH_REFUSED_NOSNAP] =
        "現在の環境がどのプロファイルとも同じではありません。\n"
        "大切な環境を失わないため、先に現在の環境を保存してください。",
    [STR_SWITCH_REFUSED_INCOMPLETE] =
        "このプロファイルには必須ファイルが不足しています。\n切替はできません。",
    [STR_SNAPSHOT_PICK_TITLE] = "保存先スロット",
    [STR_SNAPSHOT_PICK_BODY] =
        "現在の /kaihen と hbmenu.nro をまるごと保存します。\n"
        "同じ名前のスロットがある場合は古い方を退避してから上書きします（削除しません）。",
    [STR_SNAPSHOT_EXISTS] = "既存あり（退避して上書き）",
    [STR_SNAPSHOT_DONE] = "保存が完了しました。",
    [STR_WORKING] = "実行中… 電源を切らないでください",
    [STR_SCANNING] = "スキャン中…",
    [STR_SWITCH_DONE_TITLE] = "切替が完了しました",
    [STR_SWITCH_DONE_BODY] =
        "SD カード上のファイルが入れ替わりました。\n"
        "今動いている HEN はまだ前のままです。\n"
        "再起動して Civ7 の Load Game から入り直すと新しい環境になります。\n"
        "直前の環境は kaihen.prev-日時 フォルダに残っています。",
    [STR_REBOOT_NOW] = "今すぐ再起動",
    [STR_EXIT_LATER] = "終了する（後で手動再起動）",
    [STR_PLUGINS_TITLE] = "プラグイン（現在の /kaihen）",
    [STR_PLUGINS_WARN] =
        "A で有効/無効を切替。変更は次回起動から有効です。\n"
        "不明なプラグインや残ったプラグインは起動を止めることがあります。\n"
        "無効にすると現在の環境が保存済みと同じでなくなり、切替前に再保存が必要です。",
    [STR_NO_PLUGINS] = "プラグインがありません。",
    [STR_PLUGIN_ON] = "有効",
    [STR_PLUGIN_OFF] = "無効",
    [STR_PLUGIN_OTHER] = "不明形式（操作不可）",
    [STR_PLUGIN_TOGGLED] = "プラグインを移しました。次回起動から有効です。",
    [STR_PROFILE_PLUGINS_TITLE] = "プロファイル内のプラグイン（見るだけ）",
    [STR_DOWNLOAD_TITLE] = "HEN ダウンロード",
    [STR_DOWNLOAD_NOTE] =
        "GitHub から取得してプロファイルとして保存します（現在の /kaihen は触りません）。\n"
        "保存先は *-dl プロファイルで、保存スロットは上書きしません。\n"
        "オンライン接続が必要です。90DNS 設定のまま接続してください。",
    [STR_DOWNLOAD_CHECKING] = "最新版を確認中…",
    [STR_DOWNLOAD_LATEST] = "最新版",
    [STR_DOWNLOAD_VERSION] = "版",
    [STR_DOWNLOAD_CONFIRM_BODY] =
        "ダウンロードしてプロファイルとして保存します。\n"
        "現在の環境は変わりません。切替はプロファイル一覧から別に行います。",
    [STR_DOWNLOADING] = "ダウンロード中…",
    [STR_DOWNLOAD_DONE] = "プロファイルとして保存しました。切替は一覧から行ってください。",
    [STR_DOWNLOAD_FAILED] = "ダウンロードに失敗しました。ログを確認してください。",
    [STR_SRC_OFFICIAL] = "公式 kaiHEN 20261201.1（ダウンロード）",
    [STR_SRC_OFFICIAL100] = "公式 kaiHEN 1.0.0（ダウンロード）",
    [STR_SRC_SEANHEUC] = "SeanHeuc kaiHEN フォーク（ダウンロード）",
    [STR_SRC_OKAIHEN] = "okaihen（ダウンロード）",
    [STR_SRC_NX2FLOW] = "nx2-flow HEN 改変版（ダウンロード）",
    [STR_SRC_OFFICIAL_DESC] =
        "ouncebrew/kaihen 日付版の完全セット（20261201.1 に固定）",
    [STR_SRC_OFFICIAL100_DESC] =
        "注意: Civ VII オートローダーでは起動できない可能性（公式サポートは SmileBASIC 4 のみ）。切替は自己責任、動くプロファイルを残して",
    [STR_SRC_SEANHEUC_DESC] =
        "SeanHeuc/kaihen の完全セット（本家先行フォーク、OunceShell は含みません）",
    [STR_SRC_OKAIHEN_DESC] =
        "公式 20261201.1 ベースに okaihen を重ねたセット（nupvfs は入っていません）",
    [STR_SRC_NX2FLOW_DESC] =
        "SeanHeuc 版ベースに nx2-flow 改変 hen/ro を重ねたセット",
    [STR_PREV_TITLE] = "prev バックアップ",
    [STR_NO_PREV] = "prev バックアップがありません。",
    [STR_PREV_RESTORE_CONFIRM] =
        "この prev バックアップに戻しますか？\n"
        "現在の環境は新しい prev バックアップとして退避されます。",
    [STR_ERROR_TITLE] = "エラー",
    [STR_OK] = "OK",
    [STR_FILES] = "ファイル",
    [STR_SIZE_MB] = "MB",
    [STR_CREATED] = "作成",
    [STR_BASE] = "ベース",
    [STR_SOURCE] = "入手元",
    [STR_MENU_PLUGIN_DL] = "プラグインをダウンロード",
    [STR_PLUGIN_DL_TITLE] = "プラグイン ダウンロード",
    [STR_PLUGIN_DL_NOTE] =
        "GitHub から取得して、選択したプロファイルに入れます（現在の環境は触りません）。\n"
        "現在の環境へ直接入れることもできますが、その場合は切替前に再保存が必要です。\n"
        "オンライン接続が必要です。90DNS 設定のまま接続してください。",
    [STR_PLUGIN_MANUAL] = "手動配置",
    [STR_PLUGIN_UNAVAILABLE] = "入手不可",
    [STR_PLUGIN_TARGET_TITLE] = "保存先を選択",
    [STR_PLUGIN_TARGET_LIVE] = "現在の環境（/kaihen）に直接入れる",
    [STR_PLUGIN_DL_CONFIRM_BODY] =
        "ダウンロードして保存先プロファイルに入れます。\n"
        "同名プラグインがある場合は古い方を退避します（削除しません）。\n"
        "反映は、そのプロファイルで起動したときからです。",
    [STR_PLUGIN_DL_DONE] = "プロファイルに入れました。切替後に再起動すると有効です。",
    [STR_PLUGIN_DL_LIVE_DONE] =
        "現在の環境に入れました。次回起動から有効です。\n"
        "現在の環境は保存済みプロファイルと同じではなくなりました。\n"
        "切替の前に、現在の環境を保存し直してください。",
    [STR_PLUGIN_DESC_FTPD] = "FTP サーバープラグイン（NerdsMcGee/kaihen-ftpd-plugin）",
    [STR_PLUGIN_DESC_OUNCERPC] = "Discord Rich Presence（WeWaffles/ouncerpc、PC 側 companion が別途必要）",
    [STR_PLUGIN_DESC_MENUMUSIC] = "メニュー音楽（WeWaffles/kai-menu-music、selector と WAV は別途必要）",
    [STR_PLUGIN_DESC_SEEDSWAP_SIG] = "SeedSwap が初回 HOME 追加時に自身で配置します。単体配布はありません",
    [STR_PLUGIN_DESC_NUPVFS] = "単体配布がありません。今ある nupvfs.nso を大切に保管してください",
    [STR_PLUGIN_DESC_ULTRAHAND] = "okaihen に内蔵されています。単体プラグインとしての配布はありません",
    [STR_FAMILY_OFFICIAL] = "公式",
    [STR_FAMILY_OKAIHEN] = "okaihen",
    [STR_FAMILY_SEANHEUC] = "SeanHeuc",
    [STR_FAMILY_NX2FLOW] = "nx2-flow",
    [STR_FAMILY_OTHER] = "その他",
    [STR_MENU_RELOAD] = "kaiHEN をリロード（再起動なし）",
    [STR_MENU_CAP] = "古いコピーの保存上限",
    [STR_CAP_UNLIMITED] = "無制限",
    [STR_RELOAD_TITLE] = "kaiHEN リロード",
    [STR_RELOAD_BODY] =
        "SD カード上の /kaihen（hen/ro）を、再起動なしで今の HEN と入れ替えて\n"
        "プラグインも再起動します。切替直後に使うと新しい環境がすぐ有効になります。\n"
        "対応: ホットリロード対応 kaiHEN（公式 1.0.0 以降と、その系統のフォーク）。\n"
        "日付版（20261201.1 など）は非対応で、再起動が必要です。",
    [STR_RELOAD_UNSUPPORTED] =
        "今動いている HEN はリロードに対応していません。\n"
        "対応は公式 kaiHEN 1.0.0 以降（とその系統のフォーク）です。\n"
        "日付版（20261201.1 など）では再起動して Civ7 の Load Game から入り直してください。",
    [STR_RELOAD_NO_SESSION] =
        "HEN と通信できませんでした。hbmenu から起動しているか確認してください。\n"
        "リロードは実行されていません。再起動で新しい環境に入れます。",
    [STR_RELOAD_CONFIRM_BODY] =
        "SD カード上の /kaihen で HEN と RO を入れ替え、プラグインを再起動します。\n"
        "実行中は HOME ボタンが効きません。終わったらこのアプリは閉じて\n"
        "HOME 画面に戻ります（hbmenu には戻りません）。\n"
        "失敗した場合は今の HEN がそのまま動き続けます（再起動で復旧できます）。",
    [STR_RELOAD_NOW] = "今すぐリロード（再起動なし）",
    [STR_RELOAD_WORKING] = "リロード中… 電源を切らないでください（B: 取消を試みる）",
    [STR_RELOAD_DONE] = "リロードが完了しました。A で閉じて HOME 画面に戻ります。",
    [STR_RELOAD_FAILED] = "リロードに失敗しました。今の HEN がそのまま動いています。",
    [STR_RELOAD_PROTOCOL] = "HEN プロトコル",
    [STR_DELETE] = "削除",
    [STR_DELETE_CONFIRM_TITLE] = "本当に削除しますか？",
    [STR_DELETE_CONFIRM_BODY] =
        "このコピーは完全に削除され、元に戻せません。\n"
        "現在の環境と、最新の prev バックアップは削除できません。",
    [STR_DELETE_REFUSED_LIVE] =
        "これは現在の環境と同じプロファイルです。\n"
        "大切な動作環境なので削除できません。先に別の環境へ切り替えてください。",
    [STR_DELETE_REFUSED_NEWEST_PREV] =
        "これは最新の prev バックアップです。\n"
        "直前の環境へ戻るためのものなので削除できません。古いものから削除してください。",
    [STR_DELETE_DONE] = "削除しました。",
    [STR_CAP_TITLE] = "古いコピーの保存上限",
    [STR_CAP_BODY] =
        "切替・保存・ダウンロードで増える古いコピー（prev バックアップと\n"
        "退避された旧プロファイル）を、HEN の系統ごとに新しい順で上限まで\n"
        "残し、それより古いものを自動で削除します。例えば上限 3 なら公式 3、\n"
        "SeanHeuc 3、okaihen 3 がそれぞれ残ります。\n"
        "現在の環境と同じコピーと最新の prev は上限に関係なく残ります。\n"
        "無制限（初期値）では自動削除は一切しません。",
    [STR_CAP_CONFIRM_BODY] =
        "この上限を適用すると、古いコピーが今すぐ削除されます。\n"
        "削除されたコピーは元に戻せません。",
    [STR_MENU_FILER] = "ファイル管理（SD カード）",
    [STR_FILER_TITLE] = "ファイル管理",
    [STR_FILER_HINT] = "A: 開く  X: 操作  Y: 新規フォルダ  B: 上へ",
    [STR_FILER_EMPTY] = "（空のフォルダ）",
    [STR_FILER_FOLDER] = "フォルダ",
    [STR_FILER_OPS_TITLE] = "操作を選択",
    [STR_FILER_RENAME] = "名前を変更",
    [STR_FILER_COPY] = "コピー",
    [STR_FILER_MOVE] = "移動",
    [STR_FILER_DELETE] = "削除",
    [STR_FILER_NEW_FOLDER] = "新しいフォルダ",
    [STR_FILER_PICK_DEST] = "保存先フォルダを選択（A: 開く、X: ここに置く）",
    [STR_FILER_PASTE_HERE] = "ここに置く",
    [STR_FILER_PROTECTED] =
        "これは現在の環境（/kaihen、hbmenu.nro）か、このツールの\n"
        "フォルダなので、ファイル管理からは変更できません。\n"
        "プロファイルはプロファイル一覧から操作してください。",
    [STR_FILER_WARN] =
        "注意: これは他の自作アプリや、直前の環境へ戻るための\n"
        "バックアップに関係する場所です。変更すると起動できなく\n"
        "なることがあります。本当に続けますか？",
    [STR_FILER_OVERWRITE] =
        "同じ名前のものが既にあります。上書きすると元に戻せません。\n"
        "上書きしますか？",
    [STR_FILER_EXISTS] = "同じ名前のものが既にあります。",
    [STR_FILER_DONE] = "完了しました。",
    [STR_FILER_FAILED] = "失敗しました。ログを確認してください。",
    [STR_FILER_NAME_PROMPT] = "新しい名前",
    [STR_FILER_FOLDER_PROMPT] = "フォルダ名",
    [STR_FILER_FREE] = "空き",
    [STR_FILER_ITEMS] = "項目",
    [STR_FILER_PROTECT] = "ファイル管理の保護",
    [STR_FILER_PROTECT_ON] = "保護: 有効",
    [STR_FILER_PROTECT_OFF] = "保護: 無効",
    [STR_FILER_PROTECT_BODY] =
        "有効（初期値）: 現在の環境（/kaihen、hbmenu.nro）とこのツールの\n"
        "フォルダは、ファイル管理から削除・移動・名前変更できません。\n"
        "無効: 操作できますが、実行前に毎回強い確認が出ます。\n"
        "現在の環境を壊すと起動できなくなることがあります。",
    [STR_FILER_PROTECTED_OFF_CONFIRM] =
        "保護が無効になっています。これは現在の環境か、このツールの\n"
        "フォルダです。壊すと起動できなくなることがあります。\n"
        "本当に実行しますか？",
};

static const char* const STRINGS_EN[STR_COUNT] = {
    [STR_TITLE] = "HEN Switcher",
    [STR_SUBTITLE] = "kaiHEN / okaihen profiles + plugin manager",
    [STR_MENU_PROFILES] = "Profiles / switch",
    [STR_MENU_PLUGINS] = "Plugins (current environment)",
    [STR_MENU_DOWNLOAD] = "Download a HEN",
    [STR_MENU_PREV] = "Restore previous set (prev backup)",
    [STR_MENU_LANG] = "Language / 言語",
    [STR_CURRENT] = "Current environment",
    [STR_GUESS_OKAIHEN_FOLDER] = "Looks like okaihen (folder-layout plugins)",
    [STR_GUESS_OKAIHEN_FLAT] = "Looks like okaihen (nupvfs present)",
    [STR_GUESS_UNKNOWN] = "Official kaiHEN or modified HEN (unknown)",
    [STR_GUESS_NONE] = "/kaihen not found",
    [STR_SNAPSHOT_OK] = "Current set matches a saved profile",
    [STR_SNAPSHOT_MISSING] = "Current set is NOT saved. Snapshot required before switching",
    [STR_SNAPSHOT_NOW] = "Snapshot current set",
    [STR_HINT_HOME] = "Up/Down: select  A: OK  +: exit",
    [STR_HINT_LIST] = "Up/Down/stick: select  A: OK  B: back",
    [STR_HINT_BACK] = "B: back",
    [STR_SELECT] = "OK",
    [STR_BACK] = "Back",
    [STR_CANCEL] = "Cancel",
    [STR_CONFIRM] = "Confirm",
    [STR_YES_SWITCH] = "Switch now",
    [STR_PROFILES_TITLE] = "Profiles",
    [STR_NO_PROFILES] = "No saved profiles yet.\nSnapshot the current set first.",
    [STR_PROFILE_SWITCHABLE] = "switchable",
    [STR_PROFILE_INCOMPLETE] = "missing files (cannot switch)",
    [STR_MATCHES_CURRENT] = "matches current",
    [STR_SWITCH_CONFIRM_TITLE] = "Switch to this profile?",
    [STR_SWITCH_CONFIRM_BODY] =
        "The current /kaihen is kept as kaihen.prev-<date> (never deleted).\n"
        "The switch applies from the next boot; the running HEN does not change.\n"
        "After switching, reboot and re-enter via Civ7 Load Game.",
    [STR_SWITCH_REFUSED_NOSNAP] =
        "The current set matches no saved profile.\n"
        "Snapshot it first so the known-good setup cannot be lost.",
    [STR_SWITCH_REFUSED_INCOMPLETE] =
        "This profile is missing required files.\nIt cannot be switched to.",
    [STR_SNAPSHOT_PICK_TITLE] = "Snapshot slot",
    [STR_SNAPSHOT_PICK_BODY] =
        "Saves the whole current /kaihen and hbmenu.nro.\n"
        "An existing slot is moved aside first (never deleted).",
    [STR_SNAPSHOT_EXISTS] = "exists (moved aside, then overwritten)",
    [STR_SNAPSHOT_DONE] = "Snapshot saved.",
    [STR_WORKING] = "Working... do not power off",
    [STR_SCANNING] = "Scanning...",
    [STR_SWITCH_DONE_TITLE] = "Switch complete",
    [STR_SWITCH_DONE_BODY] =
        "The files on the SD card have been swapped.\n"
        "The running HEN is still the old one.\n"
        "Reboot and re-enter via Civ7 Load Game to use the new set.\n"
        "The previous set remains in the kaihen.prev-<date> folder.",
    [STR_REBOOT_NOW] = "Reboot now",
    [STR_EXIT_LATER] = "Exit (reboot manually later)",
    [STR_PLUGINS_TITLE] = "Plugins (current /kaihen)",
    [STR_PLUGINS_WARN] =
        "A toggles enabled/disabled. Applies from next boot.\n"
        "Unknown or leftover plugins can stall boot.\n"
        "Toggling makes the current set differ from its snapshot;\n"
        "snapshot again before switching.",
    [STR_NO_PLUGINS] = "No plugins.",
    [STR_PLUGIN_ON] = "enabled",
    [STR_PLUGIN_OFF] = "disabled",
    [STR_PLUGIN_OTHER] = "unknown layout (locked)",
    [STR_PLUGIN_TOGGLED] = "Plugin moved. Applies from next boot.",
    [STR_PROFILE_PLUGINS_TITLE] = "Plugins in profile (read-only)",
    [STR_DOWNLOAD_TITLE] = "Download HEN",
    [STR_DOWNLOAD_NOTE] =
        "Fetched from GitHub and saved as a profile (live /kaihen untouched).\n"
        "Saved as *-dl profiles; snapshot slots are never overwritten.\n"
        "Needs an online connection; keep your 90DNS settings as they are.",
    [STR_DOWNLOAD_CHECKING] = "Checking latest release...",
    [STR_DOWNLOAD_LATEST] = "latest",
    [STR_DOWNLOAD_VERSION] = "version",
    [STR_DOWNLOAD_CONFIRM_BODY] =
        "Download and save as a profile.\n"
        "The current environment does not change; switch separately\n"
        "from the profile list.",
    [STR_DOWNLOADING] = "Downloading...",
    [STR_DOWNLOAD_DONE] = "Saved as a profile. Switch from the profile list.",
    [STR_DOWNLOAD_FAILED] = "Download failed. Check the log.",
    [STR_SRC_OFFICIAL] = "Official kaiHEN 20261201.1 (download)",
    [STR_SRC_OFFICIAL100] = "Official kaiHEN 1.0.0 (download)",
    [STR_SRC_SEANHEUC] = "SeanHeuc kaiHEN fork (download)",
    [STR_SRC_OKAIHEN] = "okaihen (download)",
    [STR_SRC_NX2FLOW] = "nx2-flow modified HEN (download)",
    [STR_SRC_OFFICIAL_DESC] =
        "Full set from ouncebrew/kaihen, date-based line (pinned to 20261201.1)",
    [STR_SRC_OFFICIAL100_DESC] =
        "Warning: may not boot via the Civ VII autoloader (only SmileBASIC 4 is officially supported). Switch at your own risk; keep a known-good profile",
    [STR_SRC_SEANHEUC_DESC] =
        "Full set from SeanHeuc/kaihen (fork ahead of upstream, no OunceShell)",
    [STR_SRC_OKAIHEN_DESC] =
        "okaihen overlaid on the official 20261201.1 base (no nupvfs included)",
    [STR_SRC_NX2FLOW_DESC] =
        "nx2-flow hen/ro overlaid on the SeanHeuc base",
    [STR_PREV_TITLE] = "Prev backups",
    [STR_NO_PREV] = "No prev backups.",
    [STR_PREV_RESTORE_CONFIRM] =
        "Restore this prev backup?\n"
        "The current set is kept as a new prev backup.",
    [STR_ERROR_TITLE] = "Error",
    [STR_OK] = "OK",
    [STR_FILES] = "files",
    [STR_SIZE_MB] = "MB",
    [STR_CREATED] = "created",
    [STR_BASE] = "base",
    [STR_SOURCE] = "source",
    [STR_MENU_PLUGIN_DL] = "Download plugins",
    [STR_PLUGIN_DL_TITLE] = "Plugin download",
    [STR_PLUGIN_DL_NOTE] =
        "Fetched from GitHub into a profile you choose (live set untouched).\n"
        "Installing into the live set is possible, but then a re-snapshot\n"
        "is required before switching. Keep your 90DNS settings as they are.",
    [STR_PLUGIN_MANUAL] = "manual",
    [STR_PLUGIN_UNAVAILABLE] = "unavailable",
    [STR_PLUGIN_TARGET_TITLE] = "Choose target",
    [STR_PLUGIN_TARGET_LIVE] = "Install into the live set (/kaihen)",
    [STR_PLUGIN_DL_CONFIRM_BODY] =
        "Download and install into the target profile.\n"
        "An existing plugin of the same name is moved aside (never deleted).\n"
        "It applies when you boot that profile.",
    [STR_PLUGIN_DL_DONE] = "Installed into the profile. Switch and reboot to use it.",
    [STR_PLUGIN_DL_LIVE_DONE] =
        "Installed into the live set. Applies from next boot.\n"
        "The live set no longer matches a saved profile;\n"
        "snapshot it again before switching.",
    [STR_PLUGIN_DESC_FTPD] = "FTP server plugin (NerdsMcGee/kaihen-ftpd-plugin)",
    [STR_PLUGIN_DESC_OUNCERPC] = "Discord Rich Presence (WeWaffles/ouncerpc; PC companion also needed)",
    [STR_PLUGIN_DESC_MENUMUSIC] = "Menu music (WeWaffles/kai-menu-music; selector + WAV also needed)",
    [STR_PLUGIN_DESC_SEEDSWAP_SIG] = "SeedSwap places it itself on first HOME add; no standalone asset",
    [STR_PLUGIN_DESC_NUPVFS] = "No standalone distribution; keep your existing nupvfs.nso safe",
    [STR_PLUGIN_DESC_ULTRAHAND] = "Built into okaihen; no standalone plugin distribution",
    [STR_FAMILY_OFFICIAL] = "Official",
    [STR_FAMILY_OKAIHEN] = "okaihen",
    [STR_FAMILY_SEANHEUC] = "SeanHeuc",
    [STR_FAMILY_NX2FLOW] = "nx2-flow",
    [STR_FAMILY_OTHER] = "Other",
    [STR_MENU_RELOAD] = "Reload kaiHEN (no reboot)",
    [STR_MENU_CAP] = "Old-copy retention cap",
    [STR_CAP_UNLIMITED] = "unlimited",
    [STR_RELOAD_TITLE] = "Reload kaiHEN",
    [STR_RELOAD_BODY] =
        "Replaces the running HEN and RO with /kaihen on the SD card,\n"
        "without rebooting, and restarts the plugins. Right after a switch\n"
        "this applies the new set immediately.\n"
        "Supported: kaiHEN with hot reload (official 1.0.0+ and forks based\n"
        "on it). Date-based builds (20261201.1 etc.) need a reboot instead.",
    [STR_RELOAD_UNSUPPORTED] =
        "The running HEN does not support reload.\n"
        "Hot reload needs official kaiHEN 1.0.0+ (or a fork based on it).\n"
        "On date-based builds (20261201.1 etc.), reboot and re-enter\n"
        "via Civ7 Load Game instead.",
    [STR_RELOAD_NO_SESSION] =
        "Could not talk to HEN. Make sure this was started from hbmenu.\n"
        "Nothing was reloaded; reboot to enter the new set.",
    [STR_RELOAD_CONFIRM_BODY] =
        "The HEN and RO in /kaihen on the SD card will take over and the\n"
        "plugins will restart. The HOME button is blocked meanwhile.\n"
        "When it finishes, this app closes to the HOME Menu\n"
        "(it does not return to hbmenu).\n"
        "If it fails, the current HEN keeps running (reboot to recover).",
    [STR_RELOAD_NOW] = "Reload now (no reboot)",
    [STR_RELOAD_WORKING] = "Reloading... do not power off (B: try to cancel)",
    [STR_RELOAD_DONE] = "Reload complete. Press A to close to the HOME Menu.",
    [STR_RELOAD_FAILED] = "Reload failed. The current HEN is still running.",
    [STR_RELOAD_PROTOCOL] = "HEN protocol",
    [STR_DELETE] = "delete",
    [STR_DELETE_CONFIRM_TITLE] = "Really delete this?",
    [STR_DELETE_CONFIRM_BODY] =
        "This copy will be deleted completely and cannot be restored.\n"
        "The current set and the newest prev backup cannot be deleted.",
    [STR_DELETE_REFUSED_LIVE] =
        "This profile matches the current set.\n"
        "It is your known-good setup, so it cannot be deleted.\n"
        "Switch to another set first.",
    [STR_DELETE_REFUSED_NEWEST_PREV] =
        "This is the newest prev backup.\n"
        "It is your way back to the previous set, so it cannot be\n"
        "deleted. Delete older ones instead.",
    [STR_DELETE_DONE] = "Deleted.",
    [STR_CAP_TITLE] = "Old-copy retention cap",
    [STR_CAP_BODY] =
        "Old copies that pile up from switching/snapshotting/downloading\n"
        "(prev backups and moved-aside profiles) are kept newest-first up\n"
        "to this cap per HEN family; older ones are deleted automatically.\n"
        "At cap 3, for example, 3 official + 3 SeanHeuc + 3 okaihen stay.\n"
        "A copy matching the current set and the newest prev backup are\n"
        "always kept. Unlimited (the default) never deletes anything.",
    [STR_CAP_CONFIRM_BODY] =
        "Applying this cap will delete old copies right now.\n"
        "Deleted copies cannot be restored.",
    [STR_MENU_FILER] = "File manager (SD card)",
    [STR_FILER_TITLE] = "File manager",
    [STR_FILER_HINT] = "A: open  X: operations  Y: new folder  B: up",
    [STR_FILER_EMPTY] = "(empty folder)",
    [STR_FILER_FOLDER] = "folder",
    [STR_FILER_OPS_TITLE] = "Choose operation",
    [STR_FILER_RENAME] = "Rename",
    [STR_FILER_COPY] = "Copy",
    [STR_FILER_MOVE] = "Move",
    [STR_FILER_DELETE] = "Delete",
    [STR_FILER_NEW_FOLDER] = "New folder",
    [STR_FILER_PICK_DEST] =
        "Choose destination folder (A: open, X: put it here)",
    [STR_FILER_PASTE_HERE] = "Put it here",
    [STR_FILER_PROTECTED] =
        "This is the live set (/kaihen, hbmenu.nro) or this tool's\n"
        "own folder, so the file manager cannot change it.\n"
        "Manage profiles from the profile list instead.",
    [STR_FILER_WARN] =
        "Warning: this belongs to other homebrew or to the backup\n"
        "that takes you back to the previous set. Changing it can\n"
        "stop things from starting. Really continue?",
    [STR_FILER_OVERWRITE] =
        "Something with the same name already exists. Overwriting\n"
        "cannot be undone. Overwrite it?",
    [STR_FILER_EXISTS] = "Something with the same name already exists.",
    [STR_FILER_DONE] = "Done.",
    [STR_FILER_FAILED] = "Failed. Check the log.",
    [STR_FILER_NAME_PROMPT] = "New name",
    [STR_FILER_FOLDER_PROMPT] = "Folder name",
    [STR_FILER_FREE] = "free",
    [STR_FILER_ITEMS] = "items",
    [STR_FILER_PROTECT] = "File-manager protection",
    [STR_FILER_PROTECT_ON] = "protection: ON",
    [STR_FILER_PROTECT_OFF] = "protection: OFF",
    [STR_FILER_PROTECT_BODY] =
        "ON (default): the live set (/kaihen, hbmenu.nro) and this tool's\n"
        "own folder cannot be deleted, moved or renamed in the filer.\n"
        "OFF: allowed, but a strong confirmation shows every time.\n"
        "Breaking the live set can stop the console from booting HEN.",
    [STR_FILER_PROTECTED_OFF_CONFIRM] =
        "Protection is OFF. This is the live set or this tool's own\n"
        "folder. Breaking it can stop HEN from booting.\n"
        "Really do this?",
};

#define T(id) (g_lang ? STRINGS_EN[id] : STRINGS_JA[id])

#endif // HEN_SWITCHER_STRINGS_H
