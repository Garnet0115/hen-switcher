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
    if (failures) {
        printf("%d failure(s)\n", failures);
        return 1;
    }
    printf("all host tests passed\n");
    return 0;
}
