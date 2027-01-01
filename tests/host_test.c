// Host-side tests for source/logic.h.
// Build: cc -I../source host_test.c -o host_test && ./host_test
#include "logic.h"
#include <assert.h>
#include <stdio.h>

static int failures;
#define CHECK(cond) do { if (!(cond)) { \
    printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); failures++; } } while (0)

static void test_hash(void) {
    // FNV-1a 64 known vectors.
    CHECK(fnv1a64("", 0) == 14695981039346656037ull);
    CHECK(fnv1a64("a", 1) == 0xaf63dc4c8601ec8cull);
    CHECK(fnv1a64("foobar", 6) == 0x85944171f73967e8ull);
    uint64_t h = fnv1a64_update(FNV1A64_OFFSET, "foo", 3);
    h = fnv1a64_update(h, "bar", 3);
    CHECK(h == fnv1a64("foobar", 6));
}

static void test_manifest(void) {
    Manifest a, b;
    manifest_init(&a);
    manifest_init(&b);
    manifest_add(&a, "kaihen/bin/hen/main", 100, 0x1111);
    manifest_add(&a, "hbmenu.nro", 200, 0x2222);
    manifest_add(&a, "kaihen/bootstrap.bin", 50, 0x3333);
    // Sorted order regardless of insertion order.
    CHECK(strcmp(a.entries[0].path, "hbmenu.nro") == 0);
    CHECK(strcmp(a.entries[1].path, "kaihen/bin/hen/main") == 0);
    manifest_add(&b, "kaihen/bootstrap.bin", 50, 0x3333);
    manifest_add(&b, "kaihen/bin/hen/main", 100, 0x1111);
    manifest_add(&b, "hbmenu.nro", 200, 0x2222);
    CHECK(manifest_equal(&a, &b));
    CHECK(manifest_total_size(&a) == 350);
    // Hash difference breaks equality (snapshot protection).
    manifest_add(&b, "hbmenu.nro", 200, 0x9999);
    CHECK(!manifest_equal(&a, &b));
    // Extra file breaks equality.
    manifest_add(&b, "hbmenu.nro", 200, 0x2222);
    manifest_add(&b, "kaihen/plugins/x.nso", 1, 1);
    CHECK(!manifest_equal(&a, &b));
    CHECK(manifest_find(&a, "kaihen/bootstrap.bin") != NULL);
    CHECK(manifest_find(&a, "kaihen/nope") == NULL);
}

static void test_profile_meta(void) {
    ProfileMeta p, q;
    profile_meta_init(&p);
    snprintf(p.name, sizeof(p.name), "okaihen (snapshot)");
    snprintf(p.id, sizeof(p.id), "okaihen");
    snprintf(p.base, sizeof(p.base), "snapshot of live set");
    snprintf(p.created, sizeof(p.created), "2026-12-16 21:30:00");
    snprintf(p.source, sizeof(p.source), "snapshot");
    manifest_add(&p.manifest, "kaihen/bootstrap.bin", 38592, 0xdeadbeefcafeull);
    manifest_add(&p.manifest, "kaihen/bin/hen/main", 287352, 0x1234);
    manifest_add(&p.manifest, "hbmenu.nro", 11852414, 0xabcd);
    static char buf[65536];
    int n = profile_meta_serialize(&p, buf, sizeof(buf));
    CHECK(n > 0);
    CHECK(profile_meta_parse(buf, &q));
    CHECK(strcmp(q.name, "okaihen (snapshot)") == 0);
    CHECK(strcmp(q.id, "okaihen") == 0);
    CHECK(strcmp(q.created, "2026-12-16 21:30:00") == 0);
    CHECK(manifest_equal(&p.manifest, &q.manifest));
    // Malformed file line rejected.
    CHECK(!profile_meta_parse("name=x\nfile=broken-line\n", &q));
    CHECK(!profile_meta_parse("file=a/b\tnotanumber\tabc\n", &q) ||
          q.manifest.count == 0);
    // Comments / unknown keys ignored; CRLF tolerated.
    CHECK(profile_meta_parse("# hi\r\nname=y\r\nunknown=1\r\n", &q));
    CHECK(strcmp(q.name, "y") == 0);
    // Id validation.
    CHECK(profile_id_valid("okaihen"));
    CHECK(profile_id_valid("official-20261201.1"));
    // Download ids (*-dl) are valid and distinct from snapshot slots.
    CHECK(profile_id_valid("official-dl"));
    CHECK(profile_id_valid("okaihen-dl"));
    CHECK(profile_id_valid("nx2flow-dl"));
    CHECK(!profile_id_valid(""));
    CHECK(!profile_id_valid(".hidden"));
    CHECK(!profile_id_valid(".."));
    CHECK(!profile_id_valid("a/b"));
    CHECK(!profile_id_valid("a..b"));
    CHECK(!profile_id_valid("UPPER"));
}

static void test_plugins(void) {
    char name[128];
    CHECK(plugin_classify("nupvfs.nso", false, NULL, name, sizeof(name)) ==
          PLUGIN_FLAT);
    CHECK(strcmp(name, "nupvfs") == 0);
    CHECK(plugin_classify("nupvfs", true, "nupvfs.nso", name, sizeof(name)) ==
          PLUGIN_FOLDER);
    CHECK(strcmp(name, "nupvfs") == 0);
    // Folder with mismatched inner nso: other (never toggled).
    CHECK(plugin_classify("foo", true, "bar.nso", name, sizeof(name)) ==
          PLUGIN_OTHER);
    CHECK(plugin_classify("foo", true, NULL, name, sizeof(name)) ==
          PLUGIN_OTHER);
    CHECK(plugin_classify("readme.txt", false, NULL, name, sizeof(name)) ==
          PLUGIN_OTHER);
    CHECK(plugin_classify(".nso", false, NULL, name, sizeof(name)) ==
          PLUGIN_OTHER);
}

static void test_swap_plan(void) {
    SwapPlan plan;
    // Full switch: live kaihen + hbmenu, staged hbmenu present.
    CHECK(swap_plan_build(&plan, "sdmc:/kaihen", "sdmc:/kaihen.prev-T",
                          "sdmc:/switch/hen-switcher/.stage-T/kaihen", true,
                          "sdmc:/hbmenu.nro", "sdmc:/hbmenu.prev-T.nro",
                          "sdmc:/switch/hen-switcher/.stage-T/hbmenu.nro",
                          true, true));
    CHECK(plan.count == 4);
    CHECK(strcmp(plan.steps[0].from, "sdmc:/kaihen") == 0);
    CHECK(strcmp(plan.steps[0].to, "sdmc:/kaihen.prev-T") == 0);
    CHECK(strcmp(plan.steps[1].to, "sdmc:/kaihen") == 0);
    CHECK(strcmp(plan.steps[3].to, "sdmc:/hbmenu.nro") == 0);
    // No staged hbmenu: live hbmenu untouched (2 steps).
    CHECK(swap_plan_build(&plan, "sdmc:/kaihen", "sdmc:/kaihen.prev-T",
                          "stage/kaihen", true, "sdmc:/hbmenu.nro",
                          "sdmc:/hbmenu.prev-T.nro", "stage/hbmenu.nro",
                          true, false));
    CHECK(plan.count == 2);
    // No live kaihen (first install): only staged moves in.
    CHECK(swap_plan_build(&plan, "sdmc:/kaihen", "sdmc:/kaihen.prev-T",
                          "stage/kaihen", false, "sdmc:/hbmenu.nro",
                          "sdmc:/hbmenu.prev-T.nro", "stage/hbmenu.nro",
                          false, true));
    CHECK(plan.count == 2);
    CHECK(strcmp(plan.steps[0].to, "sdmc:/kaihen") == 0);
}

static void test_zip(void) {
    CHECK(zip_entry_safe("sdcard/kaihen/bin/hen/main"));
    CHECK(!zip_entry_safe("/etc/passwd"));
    CHECK(!zip_entry_safe("../kaihen/bin/hen/main"));
    CHECK(!zip_entry_safe("sdcard/../kaihen"));
    CHECK(!zip_entry_safe("sdcard\\kaihen"));
    CHECK(!zip_entry_safe("C:/kaihen"));
    CHECK(!zip_entry_safe(""));
    CHECK(!zip_entry_safe("./kaihen"));

    char dest[256];
    // Base zip mapping (official 20261201.1 layout).
    CHECK(zip_entry_dest(ZIP_KIND_BASE, "sdcard/kaihen/bin/hen/main",
                         dest, sizeof(dest)) &&
          strcmp(dest, "kaihen/bin/hen/main") == 0);
    CHECK(zip_entry_dest(ZIP_KIND_BASE, "sdcard/kaihen/lib/libounce.so.1",
                         dest, sizeof(dest)) &&
          strcmp(dest, "kaihen/lib/libounce.so.1") == 0);
    CHECK(zip_entry_dest(ZIP_KIND_BASE, "sdcard/hbmenu.nro", dest,
                         sizeof(dest)) &&
          strcmp(dest, "hbmenu.nro") == 0);
    CHECK(zip_entry_dest(ZIP_KIND_BASE, "bootstrap.bin", dest,
                         sizeof(dest)) &&
          strcmp(dest, "kaihen/bootstrap.bin") == 0);
    // kaiHEN 1.0.0 layout extras stay out of the profile.
    CHECK(!zip_entry_dest(ZIP_KIND_BASE, "sdcard/switch/hpak.nro", dest,
                          sizeof(dest)));
    CHECK(zip_entry_dest(ZIP_KIND_BASE, "sdcard/kaihen/system.json",
                         dest, sizeof(dest)) &&
          strcmp(dest, "kaihen/system.json") == 0);
    CHECK(zip_entry_dest(ZIP_KIND_BASE,
                         "sdcard/kaihen/bin/creport/rtld", dest,
                         sizeof(dest)) &&
          strcmp(dest, "kaihen/bin/creport/rtld") == 0);
    CHECK(!zip_entry_dest(ZIP_KIND_BASE, "licenses/foo.txt", dest,
                          sizeof(dest)));
    CHECK(!zip_entry_dest(ZIP_KIND_BASE,
                          "sdcard/switch/ounceshell/ounceshell.nro", dest,
                          sizeof(dest)));
    // SeanHeuc 20261219.1 layout: bootstrap under bin/.
    CHECK(zip_entry_dest(ZIP_KIND_BASE, "sdcard/kaihen/bin/bootstrap.bin",
                         dest, sizeof(dest)) &&
          strcmp(dest, "kaihen/bin/bootstrap.bin") == 0);
    CHECK(!zip_entry_dest(ZIP_KIND_BASE, "sdcard/kaihen/", dest,
                          sizeof(dest)));
    // okaihen overlay mapping.
    CHECK(zip_entry_dest(ZIP_KIND_OKAIHEN, "hen/main", dest, sizeof(dest)) &&
          strcmp(dest, "kaihen/bin/hen/main") == 0);
    CHECK(zip_entry_dest(ZIP_KIND_OKAIHEN, "ro/main", dest, sizeof(dest)) &&
          strcmp(dest, "kaihen/bin/ro/main") == 0);
    CHECK(zip_entry_dest(ZIP_KIND_OKAIHEN, "attach/subsdk", dest,
                         sizeof(dest)) &&
          strcmp(dest, "kaihen/bin/attach/subsdk") == 0);
    CHECK(zip_entry_dest(ZIP_KIND_OKAIHEN, "bootstrap.bin", dest,
                         sizeof(dest)) &&
          strcmp(dest, "kaihen/bootstrap.bin") == 0);
    CHECK(!zip_entry_dest(ZIP_KIND_OKAIHEN, "libkaihen/libkaihen.a", dest,
                          sizeof(dest)));
    // Fork overlay mapping: only hen/ro.
    CHECK(zip_entry_dest(ZIP_KIND_FORK, "sdcard/kaihen/bin/hen/main", dest,
                         sizeof(dest)) &&
          strcmp(dest, "kaihen/bin/hen/main") == 0);
    CHECK(!zip_entry_dest(ZIP_KIND_FORK, "README.txt", dest, sizeof(dest)));
    CHECK(!zip_entry_dest(ZIP_KIND_FORK, "sdcard/kaihen/bootstrap.bin",
                          dest, sizeof(dest)));
}

static void test_required(void) {
    Manifest m;
    manifest_init(&m);
    char missing[128];
    CHECK(!manifest_has_required(&m, missing, sizeof(missing)));
    CHECK(strcmp(missing, "kaihen/bootstrap.bin") == 0);
    manifest_add(&m, "kaihen/bootstrap.bin", 1, 1);
    manifest_add(&m, "kaihen/bin/hen/main", 1, 1);
    manifest_add(&m, "kaihen/bin/ro/main", 1, 1);
    CHECK(!manifest_has_required(&m, missing, sizeof(missing)));
    CHECK(strcmp(missing, "kaihen/bin/game/main") == 0);
    manifest_add(&m, "kaihen/bin/game/main", 1, 1);
    CHECK(manifest_has_required(&m, missing, sizeof(missing)));
    // Zero-size required file counts as missing.
    manifest_add(&m, "kaihen/bin/hen/main", 0, 1);
    CHECK(!manifest_has_required(&m, missing, sizeof(missing)));
    // Bootstrap only at kaihen/bin/bootstrap.bin (SeanHeuc
    // 20261219.1+) also satisfies the requirement.
    Manifest m2;
    manifest_init(&m2);
    manifest_add(&m2, "kaihen/bin/bootstrap.bin", 33856, 1);
    manifest_add(&m2, "kaihen/bin/hen/main", 1, 1);
    manifest_add(&m2, "kaihen/bin/ro/main", 1, 1);
    manifest_add(&m2, "kaihen/bin/game/main", 1, 1);
    CHECK(manifest_has_required(&m2, missing, sizeof(missing)));
}

static const char* SAMPLE_JSON =
    "{\"tag_name\":\"20261201.1\",\"name\":\"kaiHEN 20261201.1\","
    "\"published_at\":\"2026-12-01T17:00:39Z\",\"assets\":["
    "{\"name\":\"kaiHEN-20261201.1.zip\",\"size\":20965958,"
    "\"browser_download_url\":\"https://github.com/ouncebrew/kaihen/"
    "releases/download/20261201.1/kaiHEN-20261201.1.zip\"},"
    "{\"name\":\"libkaihen-20261201.1-1-any.pkg.tar.zst\",\"size\":26831,"
    "\"browser_download_url\":\"https://example.invalid/lib.pkg\"}]}";

static void test_json(void) {
    char tag[96], date[32];
    CHECK(json_string_field(SAMPLE_JSON, "tag_name", tag, sizeof(tag)));
    CHECK(strcmp(tag, "20261201.1") == 0);
    CHECK(json_string_field(SAMPLE_JSON, "published_at", date, sizeof(date)));
    CHECK(strncmp(date, "2026-12-01", 10) == 0);
    ReleaseAsset assets[8];
    int n = json_release_assets(SAMPLE_JSON, assets, 8);
    CHECK(n == 2);
    CHECK(strcmp(assets[0].name, "kaiHEN-20261201.1.zip") == 0);
    CHECK(assets[0].size == 20965958ull);
    const ReleaseAsset* picked =
        pick_asset(ZIP_KIND_BASE, tag, assets, n);
    CHECK(picked == &assets[0]);
    // Wrong tag: no base asset picked (never guess a filename).
    CHECK(pick_asset(ZIP_KIND_BASE, "99999999.9", assets, n) == NULL);
    CHECK(pick_asset(ZIP_KIND_OKAIHEN, tag, assets, n) == NULL);
    // SeanHeuc fork asset: kaiHEN-<tag>.zip among libkaihen pkg.
    ReleaseAsset sh[2] = {
        {"libkaihen-20261219.1-1-any.pkg.tar.zst", 27000, "https://x/y"},
        {"kaiHEN-20261219.1.zip", 21005617, "https://x/z"},
    };
    CHECK(pick_asset(ZIP_KIND_BASE, "20261219.1", sh, 2) == &sh[1]);
    // Official 1.0.0 asset: kaihen_1_0_0.zip (lowercase,
    // underscores). The old kaiHEN-<tag>.zip expectation missed it
    // (Issue #2).
    ReleaseAsset v100[1] = {
        {"kaihen_1_0_0.zip", 21482550, "https://x/100"},
    };
    CHECK(pick_asset(ZIP_KIND_BASE, "1.0.0", v100, 1) == &v100[0]);
    CHECK(pick_asset(ZIP_KIND_BASE, "1.0.1", v100, 1) == NULL);
    // Date-based naming still wins for its own tag, and a 1.0.0
    // asset is never picked for a date tag (separate entries).
    CHECK(pick_asset(ZIP_KIND_BASE, "20261201.1", v100, 1) == NULL);

    static const char* OK_JSON =
        "{\"tag_name\":\"build-4d1a496\",\"published_at\":\"2026-12-15\","
        "\"assets\":[{\"name\":\"okaihen.zip\",\"size\":294191,"
        "\"browser_download_url\":\"https://example.invalid/okaihen.zip\"},"
        "{\"name\":\"SHA256SUMS.txt\",\"size\":659,"
        "\"browser_download_url\":\"https://example.invalid/sums\"}]}";
    n = json_release_assets(OK_JSON, assets, 8);
    CHECK(n == 2);
    picked = pick_asset(ZIP_KIND_OKAIHEN, "build-4d1a496", assets, n);
    CHECK(picked && strcmp(picked->name, "okaihen.zip") == 0);

    static const char* FORK_JSON =
        "{\"tag_name\":\"v0.8.2\",\"assets\":["
        "{\"name\":\"nx2-flow-0.8.2.zip\",\"size\":14899050,"
        "\"browser_download_url\":\"https://example.invalid/a.zip\"},"
        "{\"name\":\"kaihen-nx2-fork-20261208.1.zip\",\"size\":284508,"
        "\"browser_download_url\":\"https://example.invalid/b.zip\"}]}";
    n = json_release_assets(FORK_JSON, assets, 8);
    CHECK(n == 2);
    picked = pick_asset(ZIP_KIND_FORK, "v0.8.2", assets, n);
    CHECK(picked &&
          strcmp(picked->name, "kaihen-nx2-fork-20261208.1.zip") == 0);
}

static void test_plugin_download(void) {
    CHECK(plugin_asset_match("kaihen-ftpd-plugin-v1.1.1.zip",
                             "kaihen-ftpd-plugin-"));
    CHECK(!plugin_asset_match("kaihen-ftpd-plugin-v1.1.1.nro",
                              "kaihen-ftpd-plugin-"));
    CHECK(!plugin_asset_match("ouncerpc-v0.4.1.zip",
                              "kaihen-ftpd-plugin-"));
    static ReleaseAsset assets[3];
    memset(assets, 0, sizeof(assets));
    snprintf(assets[0].name, sizeof(assets[0].name), "ouncerpc-v0.4.1.zip");
    snprintf(assets[1].name, sizeof(assets[1].name), "README.md");
    const ReleaseAsset* picked =
        pick_plugin_asset("ouncerpc-", assets, 2);
    CHECK(picked && strcmp(picked->name, "ouncerpc-v0.4.1.zip") == 0);
    CHECK(pick_plugin_asset("kai-menu-music-", assets, 2) == NULL);

    CHECK(plugin_zip_entry_match("kaihen/plugins/ftpd.nso", "ftpd"));
    CHECK(plugin_zip_entry_match("SD Card/kaihen/plugins/ouncerpc.nso",
                                 "ouncerpc"));
    CHECK(!plugin_zip_entry_match("kaihen/plugins/ftpd.nso", "ouncerpc"));
    CHECK(!plugin_zip_entry_match("xkaihen/plugins/ftpd.nso", "ftpd"));
    CHECK(!plugin_zip_entry_match("../kaihen/plugins/ftpd.nso", "ftpd"));
    CHECK(!plugin_zip_entry_match("switch/kai-menu-music-selector/"
                                  "kai-menu-music-selector.nro",
                                  "kai-menu-music"));

    CHECK(nso_magic_ok((const unsigned char*)"NSO0rest", 8));
    CHECK(!nso_magic_ok((const unsigned char*)"NRO0rest", 8));
    CHECK(!nso_magic_ok((const unsigned char*)"NS", 2));

    char rel[MANIFEST_PATH_MAX];
    CHECK(plugin_install_rel("ftpd", false, rel, sizeof(rel)) &&
          strcmp(rel, "kaihen/plugins/ftpd.nso") == 0);
    CHECK(plugin_install_rel("ftpd", true, rel, sizeof(rel)) &&
          strcmp(rel, "kaihen/plugins/ftpd/ftpd.nso") == 0);

    PluginLayout flat[] = {PLUGIN_FLAT, PLUGIN_OTHER};
    PluginLayout fold[] = {PLUGIN_FLAT, PLUGIN_FOLDER};
    CHECK(!plugin_layout_is_folder(flat, 2));
    CHECK(plugin_layout_is_folder(fold, 2));
    CHECK(!plugin_layout_is_folder(flat, 0));
}

static void test_list_view(void) {
    ListView v;
    list_view_init(&v);
    CHECK(v.sel == 0 && v.top == 0);
    // Empty and single-page lists never scroll.
    list_view_move(&v, 0, 6, 1);
    CHECK(v.sel == 0 && v.top == 0);
    list_view_move(&v, 4, 6, 1);
    CHECK(v.sel == 1 && v.top == 0);
    list_view_move(&v, 4, 6, -1);
    CHECK(v.sel == 0 && v.top == 0);
    // Wrap up from the top lands on the last item, window snapped.
    list_view_move(&v, 12, 6, -1);
    CHECK(v.sel == 11 && v.top == 6);
    // Wrap down from the bottom returns to the top.
    list_view_move(&v, 12, 6, 1);
    CHECK(v.sel == 0 && v.top == 0);
    // Walking down scrolls only once the selection leaves the page.
    for (int i = 0; i < 5; i++)
        list_view_move(&v, 12, 6, 1);
    CHECK(v.sel == 5 && v.top == 0);
    list_view_move(&v, 12, 6, 1);
    CHECK(v.sel == 6 && v.top == 1);
    for (int i = 0; i < 5; i++)
        list_view_move(&v, 12, 6, 1);
    CHECK(v.sel == 11 && v.top == 6);
    // Walking back up keeps the window until the top edge.
    for (int i = 0; i < 5; i++)
        list_view_move(&v, 12, 6, -1);
    CHECK(v.sel == 6 && v.top == 6);
    list_view_move(&v, 12, 6, -1);
    CHECK(v.sel == 5 && v.top == 5);
    // Clamp after the list shrinks under the selection.
    v.sel = 11;
    v.top = 6;
    list_view_clamp(&v, 8, 6);
    CHECK(v.sel == 7 && v.top == 2);
    list_view_clamp(&v, 3, 6);
    CHECK(v.sel == 2 && v.top == 0);
    list_view_clamp(&v, 0, 6);
    CHECK(v.sel == 0 && v.top == 0);
    // Scrollbar geometry.
    int ty, th;
    list_scrollbar(4, 6, 0, 600, &ty, &th);
    CHECK(ty == 0 && th == 600); // fits: full track
    list_scrollbar(12, 6, 0, 600, &ty, &th);
    CHECK(th == 300 && ty == 0);
    list_scrollbar(12, 6, 6, 600, &ty, &th);
    CHECK(th == 300 && ty == 300); // bottom: thumb at track end
    list_scrollbar(12, 6, 3, 600, &ty, &th);
    CHECK(ty == 150);
    list_scrollbar(100, 6, 94, 600, &ty, &th);
    CHECK(th == 36 && ty == 564);
    list_scrollbar(1000, 6, 0, 600, &ty, &th);
    CHECK(th == 24); // minimum thumb
}

static void test_marquee(void) {
    // Fits: never scrolls.
    CHECK(marquee_max_offset(400, 400) == 0);
    CHECK(marquee_max_offset(300, 400) == 0);
    CHECK(marquee_cycle_ms(300, 400) == 0);
    MarqueeState ms = marquee_eval(5000, 300, 400);
    CHECK(ms.offset == 0 && !ms.scrolling);
    // Overflow 600px at 110px/s: leg = ceil(600000/110) ms.
    CHECK(marquee_max_offset(1000, 400) == 600);
    CHECK(marquee_scroll_ms(1000, 400) == 5455);
    CHECK(marquee_cycle_ms(1000, 400) ==
          MARQUEE_DELAY_MS + 5455 + MARQUEE_PAUSE_MS + 5455);
    ms = marquee_eval(0, 1000, 400); // start rest (ellipsis)
    CHECK(ms.offset == 0 && !ms.scrolling);
    ms = marquee_eval(MARQUEE_DELAY_MS - 1, 1000, 400);
    CHECK(ms.offset == 0 && !ms.scrolling);
    ms = marquee_eval(MARQUEE_DELAY_MS, 1000, 400);
    CHECK(ms.offset == 0 && ms.scrolling);
    // ~110px after one second of scrolling.
    ms = marquee_eval(MARQUEE_DELAY_MS + 1000, 1000, 400);
    CHECK(ms.scrolling && ms.offset >= 105 && ms.offset <= 115);
    // End of the leg + pause: end fully revealed.
    ms = marquee_eval(MARQUEE_DELAY_MS + 5455, 1000, 400);
    CHECK(ms.offset == 600 && ms.scrolling);
    ms = marquee_eval(MARQUEE_DELAY_MS + 5455 + MARQUEE_PAUSE_MS - 1,
                      1000, 400);
    CHECK(ms.offset == 600 && ms.scrolling);
    // Scrolling back.
    ms = marquee_eval(MARQUEE_DELAY_MS + 5455 + MARQUEE_PAUSE_MS +
                          2727,
                      1000, 400);
    CHECK(ms.scrolling && ms.offset > 250 && ms.offset < 350);
    // Cycle wraps to the rest phase, then scrolls again.
    ms = marquee_eval(marquee_cycle_ms(1000, 400), 1000, 400);
    CHECK(ms.offset == 0 && !ms.scrolling);
    ms = marquee_eval(marquee_cycle_ms(1000, 400) +
                          MARQUEE_DELAY_MS + 1000,
                      1000, 400);
    CHECK(ms.scrolling && ms.offset >= 105 && ms.offset <= 115);
    // Tiny overflow (1px): short leg, still rests/scrolls/pauses.
    CHECK(marquee_scroll_ms(401, 400) == 10);
    CHECK(marquee_cycle_ms(401, 400) ==
          MARQUEE_DELAY_MS + 10 + MARQUEE_PAUSE_MS + 10);
    ms = marquee_eval(MARQUEE_DELAY_MS + 10, 401, 400);
    CHECK(ms.offset == 1 && ms.scrolling);
}

static void test_family(void) {
    // Downloaded profiles: source is authoritative.
    CHECK(family_classify("official-dl",
                          "download:github.com/ouncebrew/kaihen",
                          "ouncebrew/kaihen 20261201.1",
                          "Official kaiHEN 20261201.1 (download)",
                          false) == FAMILY_OFFICIAL);
    CHECK(family_classify("official100-dl",
                          "download:github.com/ouncebrew/kaihen",
                          "ouncebrew/kaihen 1.0.0",
                          "Official kaiHEN 1.0.0 (download)",
                          false) == FAMILY_OFFICIAL);
    CHECK(family_classify("seanheuc-dl",
                          "download:github.com/SeanHeuc/kaihen",
                          "SeanHeuc/kaihen 20261219.1",
                          "SeanHeuc kaiHEN fork (download)",
                          false) == FAMILY_SEANHEUC);
    // okaihen base text mentions ouncebrew too; overlay must win.
    CHECK(family_classify(
              "okaihen-dl",
              "download:github.com/Doofenshmirtz-Homebrew-Incorporated/"
              "okaihen",
              "ouncebrew/kaihen 20261201.1 + "
              "Doofenshmirtz-Homebrew-Incorporated/okaihen v2.0.0",
              "okaihen (download)", false) == FAMILY_OKAIHEN);
    // nx2-flow base is the SeanHeuc fork; overlay must win.
    CHECK(family_classify("nx2flow-dl",
                          "download:github.com/Olmectron/nx2-flow",
                          "SeanHeuc/kaihen 20261219.1 + "
                          "Olmectron/nx2-flow 0.8.2",
                          "nx2-flow modified HEN (download)",
                          false) == FAMILY_NX2FLOW);
    // Snapshots: slot id, unless nupvfs says the set is okaihen.
    CHECK(family_classify("okaihen", "snapshot", "snapshot of live set",
                          "okaihen (snapshot)", true) == FAMILY_OKAIHEN);
    CHECK(family_classify("official", "snapshot", "snapshot of live set",
                          "official (snapshot)", true) == FAMILY_OKAIHEN);
    CHECK(family_classify("official", "snapshot", "snapshot of live set",
                          "official (snapshot)", false) ==
          FAMILY_OFFICIAL);
    CHECK(family_classify("nx2flow", "snapshot", "snapshot of live set",
                          "nx2flow (snapshot)", false) == FAMILY_NX2FLOW);
    // Moved-aside copies keep their family.
    CHECK(family_classify("okaihen-dl.old-20261230-120000", "download:x",
                          "", "", false) == FAMILY_OKAIHEN);
    CHECK(family_classify("official-dl.old-20261230-120000", NULL, NULL,
                          NULL, false) == FAMILY_OFFICIAL);
    // Manual folders: id/name hints, else other.
    CHECK(family_classify("my-backup", "manual", "", "my-backup",
                          false) == FAMILY_OTHER);
    CHECK(family_classify("test1", "manual", "", "SeanHeuc test",
                          false) == FAMILY_SEANHEUC);
    CHECK(family_classify(NULL, NULL, NULL, NULL, false) == FAMILY_OTHER);
    // Group order: family first, then id.
    CHECK(family_order_cmp(FAMILY_OFFICIAL, "official100-dl",
                           FAMILY_OKAIHEN, "okaihen") < 0);
    CHECK(family_order_cmp(FAMILY_OKAIHEN, "okaihen", FAMILY_SEANHEUC,
                           "seanheuc-dl") < 0);
    CHECK(family_order_cmp(FAMILY_SEANHEUC, "seanheuc-dl",
                           FAMILY_NX2FLOW, "nx2flow") < 0);
    CHECK(family_order_cmp(FAMILY_NX2FLOW, "nx2flow", FAMILY_OTHER,
                           "aaa") < 0);
    CHECK(family_order_cmp(FAMILY_OKAIHEN, "okaihen-dl", FAMILY_OKAIHEN,
                           "okaihen") > 0);
    CHECK(family_order_cmp(FAMILY_OTHER, "aaa", FAMILY_OTHER, "aaa") == 0);
}


static void test_delete_cap(void) {
    // Deletable profile ids, incl. moved-aside copies.
    CHECK(profile_delete_id_ok("okaihen"));
    CHECK(profile_delete_id_ok("official100-dl"));
    CHECK(profile_delete_id_ok("okaihen.old-20261231-235959"));
    CHECK(!profile_delete_id_ok(""));
    CHECK(!profile_delete_id_ok(".tmp-snap-20261231-235959"));
    CHECK(!profile_delete_id_ok(".."));
    CHECK(!profile_delete_id_ok("../kaihen"));
    CHECK(!profile_delete_id_ok("a/b"));
    CHECK(!profile_delete_id_ok("a..b"));
    CHECK(!profile_delete_id_ok(NULL));
    // Prev stamps: exact YYYYMMDD-HHMMSS shape only.
    CHECK(prev_stamp_ok("20261231-235959"));
    CHECK(!prev_stamp_ok("20261231"));
    CHECK(!prev_stamp_ok("2026-12-31-235959"));
    CHECK(!prev_stamp_ok("2026123a-235959"));
    CHECK(!prev_stamp_ok("../../etc/passwd"));
    CHECK(!prev_stamp_ok(NULL));
    // Old-copy recognition.
    char stamp[32];
    CHECK(profile_is_old_copy("okaihen.old-20261230-120000", stamp,
                              sizeof(stamp)));
    CHECK(strcmp(stamp, "20261230-120000") == 0);
    CHECK(!profile_is_old_copy("okaihen", stamp, sizeof(stamp)));
    CHECK(!profile_is_old_copy("official-dl", stamp, sizeof(stamp)));
    CHECK(!profile_is_old_copy("x.old-notastamp", stamp, sizeof(stamp)));
    CHECK(!profile_is_old_copy(".old-20261230-120000", stamp,
                               sizeof(stamp)));

    // Cap selection: per kind per family, newest kept, protected
    // exempt.
    CapItem items[] = {
        {CAP_KIND_PREV, FAMILY_OFFICIAL, "20261231-100000", true},
        {CAP_KIND_PREV, FAMILY_OFFICIAL, "20261230-100000", false},
        {CAP_KIND_PREV, FAMILY_OFFICIAL, "20261229-100000", false},
        {CAP_KIND_PREV, FAMILY_OFFICIAL, "20261228-100000", false},
        {CAP_KIND_OLD_PROFILE, FAMILY_OKAIHEN, "20261231-090000",
         false},
        {CAP_KIND_OLD_PROFILE, FAMILY_OKAIHEN, "20261230-090000",
         true}, // live match
        {CAP_KIND_OLD_PROFILE, FAMILY_OKAIHEN, "20261229-090000",
         false},
        {CAP_KIND_OLD_PROFILE, FAMILY_OKAIHEN, "20261228-090000",
         false},
    };
    bool flags[8];
    // Unlimited: nothing.
    CHECK(cap_prune_select(items, 8, 0, flags) == 0);
    for (int i = 0; i < 8; i++)
        CHECK(!flags[i]);
    // Cap 1: keep newest unprotected of each kind; protected stay
    // and do not count toward the cap.
    CHECK(cap_prune_select(items, 8, 1, flags) == 4);
    CHECK(!flags[0] && !flags[1] && flags[2] && flags[3]);
    CHECK(!flags[4] && !flags[5] && flags[6] && flags[7]);
    // Cap 3: everything fits (3 unprotected per kind).
    CHECK(cap_prune_select(items, 8, 3, flags) == 0);
    // Cap values the UI cycles.
    CHECK(cap_next_value(0) == 3);
    CHECK(cap_next_value(3) == 5);
    CHECK(cap_next_value(5) == 10);
    CHECK(cap_next_value(10) == 0);
    CHECK(cap_value_valid(0) && cap_value_valid(3) &&
          cap_value_valid(5) && cap_value_valid(10));
    CHECK(!cap_value_valid(1) && !cap_value_valid(-3));

    // Mario's example (Issue #4): cap 3 keeps 3 official + 3
    // SeanHeuc + 3 okaihen prev backups; only the 4th of a family
    // is pruned, and families never eat each other's slots.
    CapItem mixed[12];
    const HenFamily fams[3] = {FAMILY_OFFICIAL, FAMILY_SEANHEUC,
                               FAMILY_OKAIHEN};
    int mi = 0;
    for (int f = 0; f < 3; f++)
        for (int k = 0; k < 4; k++) {
            mixed[mi].kind = CAP_KIND_PREV;
            mixed[mi].family = fams[f];
            snprintf(mixed[mi].stamp, sizeof(mixed[mi].stamp),
                     "202612%02d-100000", 31 - k);
            mixed[mi].protected_ = false;
            mi++;
        }
    bool mflags[12];
    CHECK(cap_prune_select(mixed, 12, 3, mflags) == 3);
    for (int f = 0; f < 3; f++) {
        CHECK(!mflags[f * 4 + 0] && !mflags[f * 4 + 1] &&
              !mflags[f * 4 + 2] && mflags[f * 4 + 3]);
    }
    // Exactly 3 per family: nothing pruned.
    CapItem exact[9];
    int ei = 0;
    for (int f = 0; f < 3; f++)
        for (int k = 0; k < 3; k++) {
            exact[ei] = mixed[f * 4 + k];
            ei++;
        }
    CHECK(cap_prune_select(exact, 9, 3, mflags) == 0);
}

static void test_filer(void) {
    CHECK(filer_path_ok("sdmc:/"));
    CHECK(filer_path_ok("sdmc:/switch/gh-updater/tools.txt"));
    CHECK(!filer_path_ok("sdmc:"));
    CHECK(!filer_path_ok("/switch"));
    CHECK(!filer_path_ok("sdmc:/switch/../kaihen"));
    CHECK(!filer_path_ok("sdmc:/switch/./x"));
    CHECK(!filer_path_ok("sdmc:/switch/"));
    CHECK(!filer_path_ok("sdmc://switch"));
    CHECK(!filer_path_ok("sdmc:/a\\b"));
    CHECK(!filer_path_ok(NULL));
    // Protected: live set, hbmenu, own folder, root, malformed.
    CHECK(filer_protected("sdmc:/"));
    CHECK(filer_protected("sdmc:/kaihen"));
    CHECK(filer_protected("sdmc:/kaihen/bin/hen/main"));
    CHECK(filer_protected("sdmc:/hbmenu.nro"));
    CHECK(filer_protected("sdmc:/switch/hen-switcher"));
    CHECK(filer_protected("sdmc:/switch/hen-switcher/profiles/x"));
    CHECK(filer_protected("sdmc:/kaihen/../switch"));
    CHECK(!filer_protected("sdmc:/kaihen.prev-20261231-235959"));
    CHECK(!filer_protected("sdmc:/switch/gh-updater"));
    CHECK(!filer_protected("sdmc:/games/game.nsp"));
    // Warn: /switch, prev backups, kaihen/hbmenu-adjacent.
    CHECK(filer_warn_path("sdmc:/switch"));
    CHECK(filer_warn_path("sdmc:/switch/gh-updater/gh-updater.nro"));
    CHECK(filer_warn_path("sdmc:/kaihen.prev-20261231-235959"));
    CHECK(filer_warn_path("sdmc:/hbmenu.prev-20261231-235959.nro"));
    CHECK(!filer_warn_path("sdmc:/kaihen")); // protected instead
    CHECK(!filer_warn_path("sdmc:/games/game.nsp"));
    // New names.
    CHECK(filer_name_ok("new folder"));
    CHECK(filer_name_ok("game (1).nsp"));
    CHECK(!filer_name_ok(""));
    CHECK(!filer_name_ok("."));
    CHECK(!filer_name_ok(".."));
    CHECK(!filer_name_ok("a/b"));
    CHECK(!filer_name_ok("a:b"));
    CHECK(!filer_name_ok("trailing."));
    CHECK(!filer_name_ok(NULL));
    // Move-into-itself.
    CHECK(filer_within("sdmc:/a", "sdmc:/a"));
    CHECK(filer_within("sdmc:/a", "sdmc:/a/b/c"));
    CHECK(!filer_within("sdmc:/a", "sdmc:/ab"));
    CHECK(!filer_within("sdmc:/a/b", "sdmc:/a"));
    // Sort: folders first, then case-insensitive name.
    CHECK(filer_sort_cmp(true, "zzz", false, "aaa") < 0);
    CHECK(filer_sort_cmp(false, "aaa", true, "zzz") > 0);
    CHECK(filer_sort_cmp(false, "Banana", false, "apple") > 0);
    CHECK(filer_sort_cmp(true, "games", true, "Games2") < 0);
    CHECK(filer_sort_cmp(false, "same", false, "same") == 0);
}

static void test_reload_gating(void) {
    CHECK(reload_support_decide(false, 0) == RELOAD_NO_SESSION);
    CHECK(reload_support_decide(true, 0) == RELOAD_SUPPORTED);
    // Unknown command (HEN without hot reload) and any other
    // refusal both mean unsupported; nothing was attempted.
    CHECK(reload_support_decide(true, 0x1ba0a) == RELOAD_UNSUPPORTED);
    CHECK(reload_support_decide(true, 0x123) == RELOAD_UNSUPPORTED);
    CHECK(!reload_phase_is_new_hen(RELOAD_PHASE_NONE));
    CHECK(!reload_phase_is_new_hen(RELOAD_PHASE_WAITING));
    CHECK(!reload_phase_is_new_hen(RELOAD_PHASE_RUNNING));
    CHECK(!reload_phase_is_new_hen(RELOAD_PHASE_FAILED));
    CHECK(reload_phase_is_new_hen(RELOAD_PHASE_PLUGINS));
    CHECK(reload_phase_is_new_hen(RELOAD_PHASE_FINISHED));
}

int main(void) {
    test_hash();
    test_manifest();
    test_profile_meta();
    test_plugins();
    test_swap_plan();
    test_zip();
    test_required();
    test_json();
    test_plugin_download();
    test_list_view();
    test_marquee();
    test_family();
    test_delete_cap();
    test_filer();
    test_reload_gating();
    if (failures) {
        printf("%d failure(s)\n", failures);
        return 1;
    }
    printf("all host tests passed\n");
    return 0;
}
