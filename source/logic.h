// logic.h - pure logic for hen-switcher (host-testable, no libnx).
//
// Covers: FNV-1a 64 hashing, profile.txt metadata + file manifest
// parse/serialize/compare, plugin layout classification, swap-plan
// generation, zip entry safety + per-source entry mapping, GitHub
// release JSON field extraction and asset selection.

#ifndef HEN_SWITCHER_LOGIC_H
#define HEN_SWITCHER_LOGIC_H

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// ------------------------------------------------------------ hashing

// FNV-1a 64-bit. Not cryptographic; used to detect copy corruption
// and to tell whether the live set still matches a stored profile.
#define FNV1A64_OFFSET 14695981039346656037ull
#define FNV1A64_PRIME 1099511628211ull

static inline uint64_t fnv1a64_update(uint64_t h, const void* data,
                                      size_t len) {
    const unsigned char* p = (const unsigned char*)data;
    for (size_t i = 0; i < len; i++) {
        h ^= p[i];
        h *= FNV1A64_PRIME;
    }
    return h;
}

static inline uint64_t fnv1a64(const void* data, size_t len) {
    return fnv1a64_update(FNV1A64_OFFSET, data, len);
}

// ------------------------------------------------------------ manifest

#define MANIFEST_MAX_FILES 512
#define MANIFEST_PATH_MAX 256

typedef struct {
    char path[MANIFEST_PATH_MAX]; // e.g. "kaihen/bin/hen/main", "hbmenu.nro"
    unsigned long long size;
    uint64_t hash;
} ManifestEntry;

typedef struct {
    ManifestEntry entries[MANIFEST_MAX_FILES];
    int count;
    bool overflow; // more files than MANIFEST_MAX_FILES were seen
} Manifest;

static inline void manifest_init(Manifest* m) {
    memset(m, 0, sizeof(*m));
}

// Insert keeping entries sorted by path; duplicate path replaces.
static inline bool manifest_add(Manifest* m, const char* path,
                                unsigned long long size, uint64_t hash) {
    if (strlen(path) >= MANIFEST_PATH_MAX)
        return false;
    int lo = 0, hi = m->count;
    while (lo < hi) {
        int mid = (lo + hi) / 2;
        int c = strcmp(path, m->entries[mid].path);
        if (c == 0) {
            m->entries[mid].size = size;
            m->entries[mid].hash = hash;
            return true;
        }
        if (c < 0)
            hi = mid;
        else
            lo = mid + 1;
    }
    if (m->count >= MANIFEST_MAX_FILES) {
        m->overflow = true;
        return false;
    }
    memmove(&m->entries[lo + 1], &m->entries[lo],
            (size_t)(m->count - lo) * sizeof(ManifestEntry));
    snprintf(m->entries[lo].path, MANIFEST_PATH_MAX, "%s", path);
    m->entries[lo].size = size;
    m->entries[lo].hash = hash;
    m->count++;
    return true;
}

static inline const ManifestEntry* manifest_find(const Manifest* m,
                                                 const char* path) {
    int lo = 0, hi = m->count - 1;
    while (lo <= hi) {
        int mid = (lo + hi) / 2;
        int c = strcmp(path, m->entries[mid].path);
        if (c == 0)
            return &m->entries[mid];
        if (c < 0)
            hi = mid - 1;
        else
            lo = mid + 1;
    }
    return NULL;
}

// Exact set equality (paths, sizes, hashes). Overflow never matches.
static inline bool manifest_equal(const Manifest* a, const Manifest* b) {
    if (a->overflow || b->overflow || a->count != b->count)
        return false;
    for (int i = 0; i < a->count; i++) {
        if (strcmp(a->entries[i].path, b->entries[i].path) != 0 ||
            a->entries[i].size != b->entries[i].size ||
            a->entries[i].hash != b->entries[i].hash)
            return false;
    }
    return true;
}

static inline unsigned long long manifest_total_size(const Manifest* m) {
    unsigned long long total = 0;
    for (int i = 0; i < m->count; i++)
        total += m->entries[i].size;
    return total;
}

// ------------------------------------------------------- profile.txt
//
// Format (one key=value per line, '#' comments):
//   name=okaihen (snapshot)
//   id=okaihen
//   base=okaihen v2.0.0 / official 20261201.1
//   created=2026-12-16 21:30:00
//   source=snapshot | download:... | manual
//   file=kaihen/bootstrap.bin<TAB>38592<TAB>0123456789abcdef
//   file=hbmenu.nro<TAB>...<TAB>...

typedef struct {
    char name[128];
    char id[64];
    char base[192];
    char created[64];
    char source[192];
    Manifest manifest;
} ProfileMeta;

static inline void profile_meta_init(ProfileMeta* p) {
    memset(p, 0, sizeof(*p));
    manifest_init(&p->manifest);
}

// Parse profile.txt contents. Returns false only on a malformed
// file= line (unknown keys and comments are ignored).
static inline bool profile_meta_parse(const char* text, ProfileMeta* out) {
    profile_meta_init(out);
    const char* p = text;
    while (*p) {
        const char* eol = strchr(p, '\n');
        size_t len = eol ? (size_t)(eol - p) : strlen(p);
        char line[640];
        if (len >= sizeof(line))
            len = sizeof(line) - 1;
        memcpy(line, p, len);
        line[len] = '\0';
        if (len && line[len - 1] == '\r')
            line[len - 1] = '\0';
        p = eol ? eol + 1 : p + strlen(p);

        if (!line[0] || line[0] == '#')
            continue;
        char* eq = strchr(line, '=');
        if (!eq)
            continue;
        *eq = '\0';
        const char* key = line;
        const char* val = eq + 1;
        if (strcmp(key, "name") == 0)
            snprintf(out->name, sizeof(out->name), "%s", val);
        else if (strcmp(key, "id") == 0)
            snprintf(out->id, sizeof(out->id), "%s", val);
        else if (strcmp(key, "base") == 0)
            snprintf(out->base, sizeof(out->base), "%s", val);
        else if (strcmp(key, "created") == 0)
            snprintf(out->created, sizeof(out->created), "%s", val);
        else if (strcmp(key, "source") == 0)
            snprintf(out->source, sizeof(out->source), "%s", val);
        else if (strcmp(key, "file") == 0) {
            // file=<path>\t<size>\t<hash hex>
            char path[MANIFEST_PATH_MAX];
            unsigned long long size = 0;
            unsigned long long hash = 0;
            const char* tab1 = strchr(val, '\t');
            if (!tab1)
                return false;
            size_t plen = (size_t)(tab1 - val);
            if (plen == 0 || plen >= sizeof(path))
                return false;
            memcpy(path, val, plen);
            path[plen] = '\0';
            char* end = NULL;
            size = strtoull(tab1 + 1, &end, 10);
            if (!end || *end != '\t')
                return false;
            hash = strtoull(end + 1, &end, 16);
            if (end == val)
                return false;
            if (!manifest_add(&out->manifest, path, size, (uint64_t)hash))
                return false;
        }
    }
    return true;
}

// Serialize into buf. Returns bytes written, or -1 if it does not fit.
static inline int profile_meta_serialize(const ProfileMeta* p, char* buf,
                                         size_t buf_size) {
    size_t used = 0;
    int n = snprintf(buf, buf_size,
                     "# hen-switcher profile\n"
                     "name=%s\nid=%s\nbase=%s\ncreated=%s\nsource=%s\n",
                     p->name, p->id, p->base, p->created, p->source);
    if (n < 0 || (size_t)n >= buf_size)
        return -1;
    used = (size_t)n;
    for (int i = 0; i < p->manifest.count; i++) {
        const ManifestEntry* e = &p->manifest.entries[i];
        n = snprintf(buf + used, buf_size - used, "file=%s\t%llu\t%016llx\n",
                     e->path, e->size, (unsigned long long)e->hash);
        if (n < 0 || (size_t)n >= buf_size - used)
            return -1;
        used += (size_t)n;
    }
    return (int)used;
}

// A profile id becomes a folder name: [a-z0-9._-], no leading dot,
// never "." or "..", and not one of our temp/prev prefixes.
static inline bool profile_id_valid(const char* id) {
    if (!id || !id[0] || id[0] == '.')
        return false;
    if (strcmp(id, ".") == 0 || strcmp(id, "..") == 0)
        return false;
    size_t len = strlen(id);
    if (len > 48)
        return false;
    for (size_t i = 0; i < len; i++) {
        char c = id[i];
        bool ok = (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') ||
                  c == '-' || c == '_' || c == '.';
        if (!ok)
            return false;
    }
    if (strstr(id, ".."))
        return false;
    return true;
}

// ------------------------------------------------------------ plugins
//
// Two layouts coexist:
//   flat:   plugins/<name>.nso
//   folder: plugins/<name>/<name>.nso   (okaihen v2.0.0 form)
// A folder whose inner .nso does not match the folder name, or any
// other file, is "other" and is listed but never toggled.

typedef enum {
    PLUGIN_FLAT,
    PLUGIN_FOLDER,
    PLUGIN_OTHER,
} PluginLayout;

// Classify one entry found directly inside a plugins directory.
// is_dir: entry is a directory. inner_nso: for a directory, the name
// of a "<dirname>.nso" file inside it if present, else NULL.
// name_out receives the plugin display name (without .nso).
static inline PluginLayout plugin_classify(const char* entry, bool is_dir,
                                           const char* inner_nso,
                                           char* name_out, size_t name_size) {
    if (!is_dir) {
        size_t len = strlen(entry);
        if (len > 4 && strcmp(entry + len - 4, ".nso") == 0) {
            if (name_out)
                snprintf(name_out, name_size, "%.*s", (int)(len - 4), entry);
            return PLUGIN_FLAT;
        }
        if (name_out)
            snprintf(name_out, name_size, "%s", entry);
        return PLUGIN_OTHER;
    }
    if (name_out)
        snprintf(name_out, name_size, "%s", entry);
    if (inner_nso) {
        char expect[MANIFEST_PATH_MAX];
        snprintf(expect, sizeof(expect), "%s.nso", entry);
        if (strcmp(inner_nso, expect) == 0)
            return PLUGIN_FOLDER;
    }
    return PLUGIN_OTHER;
}

// ---------------------------------------------------------- swap plan
//
// A switch is a sequence of renames. The plan is generated up front
// (pure, host-tested) and executed step by step; on failure the
// completed steps are undone in reverse order.

typedef enum {
    SWAP_RENAME, // rename(from, to); to must not exist
} SwapOpKind;

typedef struct {
    SwapOpKind kind;
    char from[MANIFEST_PATH_MAX];
    char to[MANIFEST_PATH_MAX];
    char label[64]; // for logging
} SwapStep;

#define SWAP_MAX_STEPS 8

typedef struct {
    SwapStep steps[SWAP_MAX_STEPS];
    int count;
} SwapPlan;

// Build the rename plan for installing a staged set:
//   live_kaihen -> prev_kaihen        (if live exists)
//   stage_kaihen -> live_kaihen
//   live_hbmenu -> prev_hbmenu        (if both live and staged exist)
//   stage_hbmenu -> live_hbmenu       (if staged exists)
// Paths are full SD paths ("sdmc:/kaihen" etc.).
static inline bool swap_plan_build(SwapPlan* plan, const char* live_kaihen,
                                   const char* prev_kaihen,
                                   const char* stage_kaihen,
                                   bool live_kaihen_exists,
                                   const char* live_hbmenu,
                                   const char* prev_hbmenu,
                                   const char* stage_hbmenu,
                                   bool live_hbmenu_exists,
                                   bool stage_hbmenu_exists) {
    memset(plan, 0, sizeof(*plan));
    struct {
        const char* from;
        const char* to;
        const char* label;
        bool include;
    } rows[] = {
        {live_kaihen, prev_kaihen, "live kaihen -> prev backup",
         live_kaihen_exists},
        {stage_kaihen, live_kaihen, "staged kaihen -> live", true},
        {live_hbmenu, prev_hbmenu, "live hbmenu -> prev backup",
         live_hbmenu_exists && stage_hbmenu_exists},
        {stage_hbmenu, live_hbmenu, "staged hbmenu -> live",
         stage_hbmenu_exists},
    };
    for (size_t i = 0; i < sizeof(rows) / sizeof(rows[0]); i++) {
        if (!rows[i].include)
            continue;
        if (plan->count >= SWAP_MAX_STEPS)
            return false;
        if (strlen(rows[i].from) >= MANIFEST_PATH_MAX ||
            strlen(rows[i].to) >= MANIFEST_PATH_MAX)
            return false;
        SwapStep* s = &plan->steps[plan->count++];
        s->kind = SWAP_RENAME;
        snprintf(s->from, sizeof(s->from), "%s", rows[i].from);
        snprintf(s->to, sizeof(s->to), "%s", rows[i].to);
        snprintf(s->label, sizeof(s->label), "%s", rows[i].label);
    }
    return plan->count > 0;
}

// ------------------------------------------------------- zip handling

// A zip entry path is safe to consider only if it is relative, has
// no ".." component, no backslashes, no drive/colon, and is not
// empty. Unsafe entries abort the whole install (never skipped
// silently: a hostile/corrupt zip must not half-apply).
static inline bool zip_entry_safe(const char* path) {
    if (!path || !path[0])
        return false;
    if (path[0] == '/' || path[0] == '\\')
        return false;
    if (strchr(path, '\\') || strchr(path, ':'))
        return false;
    const char* p = path;
    while (*p) {
        const char* slash = strchr(p, '/');
        size_t len = slash ? (size_t)(slash - p) : strlen(p);
        if (len == 2 && p[0] == '.' && p[1] == '.')
            return false;
        if (len == 1 && p[0] == '.')
            return false;
        if (!slash)
            break;
        p = slash + 1;
    }
    return true;
}

// Where a zip entry lands inside a profile folder, per source kind.
// Returns true and fills dest_rel (e.g. "kaihen/bin/hen/main") for
// entries we install; false for entries we skip (licenses, dev
// files). Caller must check zip_entry_safe first.
typedef enum {
    ZIP_KIND_BASE,    // official / SeanHeuc kaiHEN full zip
    ZIP_KIND_OKAIHEN, // okaihen overlay zip
    ZIP_KIND_FORK,    // nx2-flow fork hen/ro overlay zip
} ZipKind;

static inline bool zip_entry_dest(ZipKind kind, const char* entry,
                                  char* dest_rel, size_t dest_size) {
    size_t len = strlen(entry);
    if (len == 0 || entry[len - 1] == '/')
        return false; // directory entry
    switch (kind) {
    case ZIP_KIND_BASE:
        if (strncmp(entry, "sdcard/kaihen/", 14) == 0)
            return snprintf(dest_rel, dest_size, "kaihen/%s", entry + 14) <
                   (int)dest_size;
        if (strcmp(entry, "sdcard/hbmenu.nro") == 0)
            return snprintf(dest_rel, dest_size, "hbmenu.nro") <
                   (int)dest_size;
        if (strcmp(entry, "bootstrap.bin") == 0)
            return snprintf(dest_rel, dest_size, "kaihen/bootstrap.bin") <
                   (int)dest_size;
        return false; // licenses/, sdcard/switch/ounceshell/, ...
    case ZIP_KIND_OKAIHEN:
        if (strcmp(entry, "hen/main") == 0)
            return snprintf(dest_rel, dest_size, "kaihen/bin/hen/main") <
                   (int)dest_size;
        if (strcmp(entry, "ro/main") == 0)
            return snprintf(dest_rel, dest_size, "kaihen/bin/ro/main") <
                   (int)dest_size;
        if (strcmp(entry, "attach/subsdk") == 0)
            return snprintf(dest_rel, dest_size, "kaihen/bin/attach/subsdk") <
                   (int)dest_size;
        if (strcmp(entry, "bootstrap.bin") == 0)
            return snprintf(dest_rel, dest_size, "kaihen/bootstrap.bin") <
                   (int)dest_size;
        return false; // libkaihen/ dev files
    case ZIP_KIND_FORK:
        if (strcmp(entry, "sdcard/kaihen/bin/hen/main") == 0 ||
            strcmp(entry, "sdcard/kaihen/bin/ro/main") == 0)
            return snprintf(dest_rel, dest_size, "%s", entry + 7) <
                   (int)dest_size;
        return false; // README.txt
    }
    return false;
}

// Required files for a profile to be switchable at all. The
// bootstrap may sit at kaihen/bootstrap.bin (official, older
// SeanHeuc) or kaihen/bin/bootstrap.bin (SeanHeuc 20261219.1+;
// Civ-Autoloader prefers bin/ and falls back to kaihen/).
static inline bool manifest_has_required(const Manifest* m,
                                         char* missing, size_t missing_size) {
    const ManifestEntry* boot = manifest_find(m, "kaihen/bootstrap.bin");
    if (!boot || boot->size == 0)
        boot = manifest_find(m, "kaihen/bin/bootstrap.bin");
    if (!boot || boot->size == 0) {
        if (missing)
            snprintf(missing, missing_size, "kaihen/bootstrap.bin");
        return false;
    }
    static const char* required[] = {
        "kaihen/bin/hen/main",
        "kaihen/bin/ro/main",
        "kaihen/bin/game/main",
    };
    for (size_t i = 0; i < sizeof(required) / sizeof(required[0]); i++) {
        const ManifestEntry* e = manifest_find(m, required[i]);
        if (!e || e->size == 0) {
            if (missing)
                snprintf(missing, missing_size, "%s", required[i]);
            return false;
        }
    }
    return true;
}

// ------------------------------------------------- GitHub release JSON
//
// Minimal extractors for the releases/latest response. We only need
// tag_name, published_at, and per-asset name/size/browser_download_url.

typedef struct {
    char name[192];
    unsigned long long size;
    char url[1024];
} ReleaseAsset;

// Extract a top-level-ish string field: first "key": "value".
// (tag_name/published_at appear before assets in the API response.)
static inline bool json_string_field(const char* json, const char* key,
                                     char* out, size_t out_size) {
    char pat[64];
    snprintf(pat, sizeof(pat), "\"%s\"", key);
    const char* p = strstr(json, pat);
    if (!p)
        return false;
    p += strlen(pat);
    while (*p == ' ' || *p == ':' || *p == '\t' || *p == '\n' || *p == '\r')
        p++;
    if (*p != '"')
        return false;
    p++;
    size_t used = 0;
    while (*p && *p != '"') {
        char c = *p;
        if (c == '\\' && p[1]) {
            p++;
            c = *p;
            if (c == 'n') c = '\n';
            else if (c == 't') c = '\t';
            else if (c == 'r') c = '\r';
        }
        if (used + 1 < out_size)
            out[used++] = c;
        p++;
    }
    if (out_size)
        out[used] = '\0';
    return *p == '"';
}

// Collect assets from the "assets": [ ... ] array. Each asset object
// carries "name", "size", "browser_download_url" (in that order in
// practice, but we search within the object span either way).
static inline int json_release_assets(const char* json, ReleaseAsset* assets,
                                      int max_assets) {
    const char* p = strstr(json, "\"assets\"");
    if (!p)
        return 0;
    p = strchr(p, '[');
    if (!p)
        return 0;
    p++;
    int count = 0;
    while (*p && count < max_assets) {
        // Skip to next object start or array end.
        while (*p && *p != '{' && *p != ']')
            p++;
        if (*p != '{')
            break;
        // Find matching close brace (strings may contain braces;
        // asset URLs/names do not, but handle quotes anyway).
        const char* obj = p;
        int depth = 0;
        bool in_str = false, esc = false;
        while (*p) {
            char c = *p;
            if (esc)
                esc = false;
            else if (c == '\\' && in_str)
                esc = true;
            else if (c == '"')
                in_str = !in_str;
            else if (!in_str && c == '{')
                depth++;
            else if (!in_str && c == '}') {
                depth--;
                if (depth == 0) {
                    p++;
                    break;
                }
            }
            p++;
        }
        size_t obj_len = (size_t)(p - obj);
        char* buf = (char*)malloc(obj_len + 1);
        if (!buf)
            break;
        memcpy(buf, obj, obj_len);
        buf[obj_len] = '\0';
        ReleaseAsset* a = &assets[count];
        memset(a, 0, sizeof(*a));
        bool ok = json_string_field(buf, "name", a->name, sizeof(a->name)) &&
                  json_string_field(buf, "browser_download_url", a->url,
                                    sizeof(a->url));
        const char* sp = strstr(buf, "\"size\"");
        if (sp) {
            sp = strchr(sp, ':');
            if (sp)
                a->size = strtoull(sp + 1, NULL, 10);
        }
        free(buf);
        if (ok)
            count++;
    }
    return count;
}

// Asset selection per source. tag is the release tag_name.
//   base:    "kaiHEN-<tag>.zip" (date-based releases) or
//            "kaihen_<tag with '.' -> '_'>.zip" (official 1.0.0:
//            kaihen_1_0_0.zip)
//   okaihen: "okaihen.zip" exactly
//   fork:    "kaihen-nx2-fork-*.zip"
static inline const ReleaseAsset* pick_asset(ZipKind kind, const char* tag,
                                             const ReleaseAsset* assets,
                                             int count) {
    char want[256];
    for (int i = 0; i < count; i++) {
        const char* name = assets[i].name;
        bool match = false;
        switch (kind) {
        case ZIP_KIND_BASE: {
            snprintf(want, sizeof(want), "kaiHEN-%s.zip", tag);
            match = strcmp(name, want) == 0;
            if (!match) {
                char underscored[128];
                snprintf(underscored, sizeof(underscored), "%s", tag);
                for (char* c = underscored; *c; c++)
                    if (*c == '.')
                        *c = '_';
                snprintf(want, sizeof(want), "kaihen_%s.zip",
                         underscored);
                match = strcmp(name, want) == 0;
            }
            break;
        }
        case ZIP_KIND_OKAIHEN:
            match = strcmp(name, "okaihen.zip") == 0;
            break;
        case ZIP_KIND_FORK: {
            size_t len = strlen(name);
            match = strncmp(name, "kaihen-nx2-fork-", 16) == 0 && len > 4 &&
                    strcmp(name + len - 4, ".zip") == 0;
            break;
        }
        }
        if (match)
            return &assets[i];
    }
    return NULL;
}

// ------------------------------------------------- plugin downloads

// A downloadable plugin asset is a release zip whose name starts
// with a known prefix (e.g. "kaihen-ftpd-plugin-") and ends ".zip".
static inline bool plugin_asset_match(const char* asset_name,
                                      const char* prefix) {
    size_t plen = strlen(prefix), alen = strlen(asset_name);
    return alen > plen + 4 && strncmp(asset_name, prefix, plen) == 0 &&
           strcmp(asset_name + alen - 4, ".zip") == 0;
}

static inline const ReleaseAsset* pick_plugin_asset(
    const char* prefix, const ReleaseAsset* assets, int count) {
    for (int i = 0; i < count; i++)
        if (plugin_asset_match(assets[i].name, prefix))
            return &assets[i];
    return NULL;
}

// A zip entry is the plugin binary we install iff it is safe and
// ends with "kaihen/plugins/<plugin_name>.nso" (any leading folder
// prefix, e.g. "SD Card/", is allowed). Everything else in the zip
// (companions, licenses, selector .nro) is skipped.
static inline bool plugin_zip_entry_match(const char* entry,
                                          const char* plugin_name) {
    if (!zip_entry_safe(entry))
        return false;
    char suffix[MANIFEST_PATH_MAX];
    if (snprintf(suffix, sizeof(suffix), "kaihen/plugins/%s.nso",
                 plugin_name) >= (int)sizeof(suffix))
        return false;
    size_t elen = strlen(entry), slen = strlen(suffix);
    if (elen < slen)
        return false;
    if (strcmp(entry + elen - slen, suffix) != 0)
        return false;
    // The match must start at a path boundary.
    return elen == slen || entry[elen - slen - 1] == '/';
}

// NSO magic check on the first bytes of a downloaded plugin.
static inline bool nso_magic_ok(const unsigned char* buf, size_t len) {
    return len >= 4 && memcmp(buf, "NSO0", 4) == 0;
}

// Where a plugin lands inside a set, relative to the set root
// (manifest-style path). Folder layout is the okaihen v2 form.
static inline bool plugin_install_rel(const char* plugin_name,
                                      bool folder_layout, char* out,
                                      size_t out_size) {
    int n = folder_layout
                ? snprintf(out, out_size, "kaihen/plugins/%s/%s.nso",
                           plugin_name, plugin_name)
                : snprintf(out, out_size, "kaihen/plugins/%s.nso",
                           plugin_name);
    return n >= 0 && n < (int)out_size;
}

// Decide the layout for a target set from its existing plugins:
// folder form iff any existing plugin already uses it.
static inline bool plugin_layout_is_folder(const PluginLayout* layouts,
                                           int count) {
    for (int i = 0; i < count; i++)
        if (layouts[i] == PLUGIN_FOLDER)
            return true;
    return false;
}

// ------------------------------------------------------- list scrolling
//
// A selectable list longer than the screen: sel is the selected
// index, top is the first visible index, page is how many rows fit.
// Movement wraps around (as the fixed-size lists always did); the
// window snaps so the selection is visible after a wrap.

typedef struct {
    int sel;
    int top;
} ListView;

static inline void list_view_init(ListView* v) {
    v->sel = 0;
    v->top = 0;
}

// Keep sel inside [0, count) and top so sel is visible and the
// window does not scroll past the end. Safe for count <= 0.
static inline void list_view_clamp(ListView* v, int count, int page) {
    if (page < 1)
        page = 1;
    if (count <= 0) {
        v->sel = 0;
        v->top = 0;
        return;
    }
    if (v->sel < 0)
        v->sel = 0;
    if (v->sel >= count)
        v->sel = count - 1;
    if (v->top > v->sel)
        v->top = v->sel;
    if (v->top < v->sel - page + 1)
        v->top = v->sel - page + 1;
    int max_top = count > page ? count - page : 0;
    if (v->top > max_top)
        v->top = max_top;
    if (v->top < 0)
        v->top = 0;
}

// Move the selection by delta (usually +-1), wrapping at both ends.
static inline void list_view_move(ListView* v, int count, int page,
                                  int delta) {
    if (count <= 0) {
        v->sel = 0;
        v->top = 0;
        return;
    }
    int sel = (v->sel + delta) % count;
    if (sel < 0)
        sel += count;
    v->sel = sel;
    list_view_clamp(v, count, page);
}

// Scrollbar thumb geometry inside a track of track_h pixels.
// When everything fits, the thumb fills the track.
static inline void list_scrollbar(int count, int page, int top,
                                  int track_h, int* thumb_y,
                                  int* thumb_h) {
    if (count <= page || count <= 0 || track_h <= 0) {
        *thumb_y = 0;
        *thumb_h = track_h > 0 ? track_h : 0;
        return;
    }
    int h = track_h * page / count;
    if (h < 24)
        h = 24;
    if (h > track_h)
        h = track_h;
    int max_top = count - page;
    if (top < 0)
        top = 0;
    if (top > max_top)
        top = max_top;
    *thumb_h = h;
    *thumb_y = max_top > 0 ? (track_h - h) * top / max_top : 0;
}

// ------------------------------------------------------------- marquee
//
// Horizontal scrolling for the selected list row when its text is
// wider than the row. Pure timing/offset logic: the caller feeds
// elapsed milliseconds since the selection settled plus the text
// and available widths measured with the real font atlas, and
// draws the text shifted left by `offset` pixels, clipped to the
// row. Cycle: rest at the start (ellipsis form, scrolling=false)
// for MARQUEE_DELAY_MS, scroll to the end at
// MARQUEE_SPEED_PX_PER_SEC, pause MARQUEE_PAUSE_MS with the end
// visible, scroll back at the same speed, then rest again.
// Text that fits never scrolls (offset 0, scrolling=false).

#define MARQUEE_DELAY_MS 800
#define MARQUEE_PAUSE_MS 600
#define MARQUEE_SPEED_PX_PER_SEC 110

typedef struct {
    int offset;     // pixels to shift the text left
    bool scrolling; // false during the start rest (draw ellipsis)
} MarqueeState;

static inline int marquee_max_offset(int text_w, int avail_w) {
    return text_w > avail_w ? text_w - avail_w : 0;
}

// Milliseconds for one scroll leg (start->end or end->start).
static inline int marquee_scroll_ms(int text_w, int avail_w) {
    int max_off = marquee_max_offset(text_w, avail_w);
    if (max_off <= 0)
        return 0;
    return (max_off * 1000 + MARQUEE_SPEED_PX_PER_SEC - 1) /
           MARQUEE_SPEED_PX_PER_SEC;
}

// Full cycle length, or 0 when the text fits.
static inline int marquee_cycle_ms(int text_w, int avail_w) {
    int scroll = marquee_scroll_ms(text_w, avail_w);
    if (scroll <= 0)
        return 0;
    return MARQUEE_DELAY_MS + scroll + MARQUEE_PAUSE_MS + scroll;
}

static inline MarqueeState marquee_eval(long long elapsed_ms,
                                        int text_w, int avail_w) {
    MarqueeState st = { 0, false };
    int max_off = marquee_max_offset(text_w, avail_w);
    int scroll = marquee_scroll_ms(text_w, avail_w);
    if (max_off <= 0 || scroll <= 0)
        return st;
    long long cycle = marquee_cycle_ms(text_w, avail_w);
    long long t = elapsed_ms % cycle;
    if (t < 0)
        t += cycle;
    if (t < MARQUEE_DELAY_MS)
        return st; // rest: ellipsis form
    t -= MARQUEE_DELAY_MS;
    st.scrolling = true;
    if (t < scroll) {
        st.offset = (int)((long long)max_off * t / scroll);
        return st;
    }
    t -= scroll;
    if (t < MARQUEE_PAUSE_MS) {
        st.offset = max_off; // end visible
        return st;
    }
    t -= MARQUEE_PAUSE_MS;
    st.offset = max_off - (int)((long long)max_off * t / scroll);
    if (st.offset < 0)
        st.offset = 0;
    return st;
}

// --------------------------------------------------------- HEN family
//
// Display-only classification for color-coding and grouping the
// profile list. Switching decisions never depend on this.
// Enum order is the group order in the list.

typedef enum {
    FAMILY_OFFICIAL, // ouncebrew/kaihen (date-based line and 1.0.0)
    FAMILY_OKAIHEN,
    FAMILY_SEANHEUC, // SeanHeuc fork
    FAMILY_NX2FLOW,  // nx2-flow modified HEN
    FAMILY_OTHER,
    FAMILY_COUNT,
} HenFamily;

static inline bool text_contains_ci(const char* hay, const char* needle) {
    if (!hay || !needle || !needle[0])
        return false;
    size_t nlen = strlen(needle);
    for (const char* p = hay; *p; p++) {
        size_t i = 0;
        while (i < nlen && p[i]) {
            char a = p[i], b = needle[i];
            if (a >= 'A' && a <= 'Z')
                a = (char)(a - 'A' + 'a');
            if (b >= 'A' && b <= 'Z')
                b = (char)(b - 'A' + 'a');
            if (a != b)
                break;
            i++;
        }
        if (i == nlen)
            return true;
    }
    return false;
}

static inline bool text_starts_ci(const char* text, const char* prefix) {
    if (!text || !prefix)
        return false;
    size_t plen = strlen(prefix);
    if (strlen(text) < plen)
        return false;
    for (size_t i = 0; i < plen; i++) {
        char a = text[i], b = prefix[i];
        if (a >= 'A' && a <= 'Z')
            a = (char)(a - 'A' + 'a');
        if (b >= 'A' && b <= 'Z')
            b = (char)(b - 'A' + 'a');
        if (a != b)
            return false;
    }
    return true;
}

// Classify a profile from its metadata. Any field may be NULL/""
// (manual folders without profile.txt). has_nupvfs: the manifest
// contains the okaihen-only nupvfs plugin (flat or folder form) —
// the same signal guess_current_env() uses for the live set, so a
// snapshot of an okaihen set reads as okaihen whatever slot it was
// saved into. Overlay names are checked before base-repo names
// because e.g. an okaihen download's base text mentions both
// ouncebrew/kaihen and okaihen.
static inline HenFamily family_classify(const char* id, const char* source,
                                        const char* base, const char* name,
                                        bool has_nupvfs) {
    // A download source is authoritative.
    if (source && text_starts_ci(source, "download:")) {
        if (text_contains_ci(source, "okaihen"))
            return FAMILY_OKAIHEN;
        if (text_contains_ci(source, "nx2-flow") ||
            text_contains_ci(source, "nx2flow"))
            return FAMILY_NX2FLOW;
        if (text_contains_ci(source, "seanheuc"))
            return FAMILY_SEANHEUC;
        if (text_contains_ci(source, "ouncebrew"))
            return FAMILY_OFFICIAL;
    }
    if (has_nupvfs)
        return FAMILY_OKAIHEN;
    // Profile id / snapshot slot name (official, official-dl,
    // official100-dl, okaihen, okaihen-dl, seanheuc-dl, nx2flow,
    // nx2flow-dl, plus moved-aside *.old-* copies of those).
    if (id) {
        if (text_starts_ci(id, "okaihen"))
            return FAMILY_OKAIHEN;
        if (text_starts_ci(id, "nx2flow") || text_starts_ci(id, "nx2-flow"))
            return FAMILY_NX2FLOW;
        if (text_starts_ci(id, "seanheuc"))
            return FAMILY_SEANHEUC;
        if (text_starts_ci(id, "official"))
            return FAMILY_OFFICIAL;
    }
    if (base) {
        if (text_contains_ci(base, "okaihen"))
            return FAMILY_OKAIHEN;
        if (text_contains_ci(base, "nx2-flow") ||
            text_contains_ci(base, "nx2flow"))
            return FAMILY_NX2FLOW;
        if (text_contains_ci(base, "seanheuc"))
            return FAMILY_SEANHEUC;
        if (text_contains_ci(base, "ouncebrew"))
            return FAMILY_OFFICIAL;
    }
    if (name) {
        if (text_contains_ci(name, "okaihen"))
            return FAMILY_OKAIHEN;
        if (text_contains_ci(name, "nx2-flow") ||
            text_contains_ci(name, "nx2flow"))
            return FAMILY_NX2FLOW;
        if (text_contains_ci(name, "seanheuc"))
            return FAMILY_SEANHEUC;
        if (text_contains_ci(name, "official"))
            return FAMILY_OFFICIAL;
    }
    return FAMILY_OTHER;
}

// Group order for the profile list: family first, then id.
static inline int family_order_cmp(HenFamily fa, const char* ida,
                                   HenFamily fb, const char* idb) {
    if (fa != fb)
        return fa < fb ? -1 : 1;
    return strcmp(ida ? ida : "", idb ? idb : "");
}

// ------------------------------------------------- deletion + cap
//
// Deletion is strictly scoped: a profile folder directly under
// profiles/, or a prev backup (kaihen.prev-<stamp> plus its
// hbmenu.prev-<stamp>.nro). These validators are the gate; the
// recursive delete in main.c additionally re-checks the prefix of
// every path it touches.

// A deletable profile id: like profile_id_valid but longer, so
// moved-aside copies ("okaihen.old-20261231-235959") qualify.
// Still no leading dot, no "..", no separators.
static inline bool profile_delete_id_ok(const char* id) {
    if (!id || !id[0] || id[0] == '.')
        return false;
    size_t len = strlen(id);
    if (len > 80)
        return false;
    for (size_t i = 0; i < len; i++) {
        char c = id[i];
        bool ok = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                  (c >= '0' && c <= '9') || c == '-' || c == '_' ||
                  c == '.';
        if (!ok)
            return false;
    }
    if (strstr(id, ".."))
        return false;
    return true;
}

// A prev-backup stamp as timestamp_str() writes it:
// YYYYMMDD-HHMMSS (digits and one dash, fixed shape).
static inline bool prev_stamp_ok(const char* stamp) {
    if (!stamp || strlen(stamp) != 15 || stamp[8] != '-')
        return false;
    for (int i = 0; i < 15; i++) {
        if (i == 8)
            continue;
        if (stamp[i] < '0' || stamp[i] > '9')
            return false;
    }
    return true;
}

// Is this profile id a moved-aside old copy ("<id>.old-<stamp>")?
// When stamp_out is given it receives the stamp part (for age
// ordering); returns false for a live slot/download id.
static inline bool profile_is_old_copy(const char* id, char* stamp_out,
                                       size_t stamp_size) {
    if (!id)
        return false;
    const char* p = strstr(id, ".old-");
    if (!p || p == id)
        return false;
    const char* stamp = p + 5;
    if (!prev_stamp_ok(stamp))
        return false;
    if (stamp_out && stamp_size)
        snprintf(stamp_out, stamp_size, "%s", stamp);
    return true;
}

// Retention cap for automatically accumulated old copies: prev
// backups and moved-aside profiles. cap <= 0 means unlimited
// (the default; nothing is ever pruned). A finite cap keeps the
// newest `cap` unprotected entries of each kind *per HEN family*
// (Issue #4 follow-up: 3 official + 3 SeanHeuc + 3 okaihen at
// cap 3, not 3 total) and deletes the older ones. Protected
// entries (the newest prev backup, a copy matching the live set)
// are never deleted and do not count toward the cap, so the kept
// total can exceed it.
typedef enum {
    CAP_KIND_PREV,
    CAP_KIND_OLD_PROFILE,
} CapKind;

typedef struct {
    CapKind kind;
    HenFamily family;
    char stamp[32]; // sortable age key, newest = largest
    bool protected_;
} CapItem;

// Fill delete_flags[i] for each item. Returns how many to delete.
static inline int cap_prune_select(const CapItem* items, int count, int cap,
                                   bool* delete_flags) {
    for (int i = 0; i < count; i++)
        delete_flags[i] = false;
    if (cap <= 0 || count <= 0)
        return 0;
    int to_delete = 0;
    for (int i = 0; i < count; i++) {
        if (items[i].protected_)
            continue;
        // Rank among unprotected entries of the same kind and
        // family, newest first. Ties keep the earlier-listed entry.
        int rank = 0;
        for (int j = 0; j < count; j++) {
            if (j == i || items[j].protected_ ||
                items[j].kind != items[i].kind ||
                items[j].family != items[i].family)
                continue;
            int c = strcmp(items[j].stamp, items[i].stamp);
            if (c > 0 || (c == 0 && j < i))
                rank++;
        }
        if (rank >= cap) {
            delete_flags[i] = true;
            to_delete++;
        }
    }
    return to_delete;
}

// The cap values the UI cycles through (0 = unlimited).
static inline int cap_next_value(int cap) {
    switch (cap) {
    case 0: return 3;
    case 3: return 5;
    case 5: return 10;
    default: return 0;
    }
}

static inline bool cap_value_valid(int cap) {
    return cap == 0 || cap == 3 || cap == 5 || cap == 10;
}

// ------------------------------------------------------------ filer
//
// SD file manager path safety. All filer paths are absolute
// "sdmc:/..." with no trailing slash (except the root "sdmc:/"
// itself). The live HEN set, hbmenu.nro and this tool's own
// folder are never deletable/movable/renamable from the filer;
// profiles stay managed by the profile screens. /switch and
// kaihen-adjacent paths (prev backups) get a strong warning.

static inline bool filer_path_ok(const char* path) {
    if (!path || strncmp(path, "sdmc:/", 6) != 0)
        return false;
    if (strchr(path, '\\'))
        return false;
    if (strstr(path, "//"))
        return false;
    // No "." or ".." components.
    const char* p = path + 6;
    while (*p) {
        const char* slash = strchr(p, '/');
        size_t len = slash ? (size_t)(slash - p) : strlen(p);
        if ((len == 1 && p[0] == '.') ||
            (len == 2 && p[0] == '.' && p[1] == '.'))
            return false;
        if (!slash)
            break;
        p = slash + 1;
        if (!*p)
            return false; // trailing slash (root handled: p at NUL
                          // only when path is exactly "sdmc:/")
    }
    return true;
}

// path == base, or path is under base/ (both filer-normalized).
static inline bool filer_at_or_under(const char* path, const char* base) {
    size_t blen = strlen(base);
    if (strncmp(path, base, blen) != 0)
        return false;
    return path[blen] == '\0' || path[blen] == '/';
}

static inline bool filer_protected(const char* path) {
    if (!filer_path_ok(path))
        return true; // malformed: treat as untouchable
    if (strcmp(path, "sdmc:/") == 0)
        return true;
    if (filer_at_or_under(path, "sdmc:/kaihen"))
        return true;
    if (strcmp(path, "sdmc:/hbmenu.nro") == 0)
        return true;
    if (filer_at_or_under(path, "sdmc:/switch/hen-switcher"))
        return true;
    return false;
}

// Not protected, but touching it can break other homebrew or the
// rollback path: warn strongly before delete/move/rename.
static inline bool filer_warn_path(const char* path) {
    if (!filer_path_ok(path) || filer_protected(path))
        return false;
    if (filer_at_or_under(path, "sdmc:/switch"))
        return true;
    if (strncmp(path, "sdmc:/kaihen.prev-", 18) == 0 ||
        strncmp(path, "sdmc:/hbmenu.prev-", 18) == 0)
        return true;
    if (strncmp(path, "sdmc:/kaihen.", 13) == 0 ||
        strncmp(path, "sdmc:/hbmenu.", 13) == 0)
        return true;
    return false;
}

// A single new name (rename target / new folder): one component,
// FAT-safe characters only.
static inline bool filer_name_ok(const char* name) {
    if (!name || !name[0])
        return false;
    if (strcmp(name, ".") == 0 || strcmp(name, "..") == 0)
        return false;
    size_t len = strlen(name);
    if (len > 200)
        return false;
    if (name[len - 1] == '.' || name[len - 1] == ' ')
        return false;
    for (size_t i = 0; i < len; i++) {
        unsigned char c = (unsigned char)name[i];
        if (c < 0x20 || c == '/' || c == '\\' || c == ':' ||
            c == '*' || c == '?' || c == '"' || c == '<' ||
            c == '>' || c == '|')
            return false;
    }
    return true;
}

// True when child is parent itself or inside parent (moving a
// folder into itself must be refused).
static inline bool filer_within(const char* parent, const char* child) {
    return filer_at_or_under(child, parent);
}

// Filer list order: folders first, then name (case-insensitive).
static inline int filer_sort_cmp(bool a_dir, const char* a_name,
                                 bool b_dir, const char* b_name) {
    if (a_dir != b_dir)
        return a_dir ? -1 : 1;
    const char* a = a_name ? a_name : "";
    const char* b = b_name ? b_name : "";
    while (*a && *b) {
        char ca = *a, cb = *b;
        if (ca >= 'A' && ca <= 'Z')
            ca = (char)(ca - 'A' + 'a');
        if (cb >= 'A' && cb <= 'Z')
            cb = (char)(cb - 'A' + 'a');
        if (ca != cb)
            return ca < cb ? -1 : 1;
        a++;
        b++;
    }
    if (*a == *b)
        return 0;
    return *a ? 1 : -1;
}

// ------------------------------------------------------- hot reload
//
// kaiHEN hot reload (official 1.0.0+, HEN homebrew commands
// 105 GetReloadStatus / 106 CancelReload / 107
// ReloadHenFromApplication; see ouncebrew/kaihen-updater).
// Support is detected by probing GetReloadStatus, never by
// guessing from a version string: a HEN without the command
// answers an error (KAIHEN_RESULT_UNKNOWN_COMMAND, or BadInput
// on very old builds) and nothing has changed.

typedef enum {
    RELOAD_NO_SESSION,  // no HEN session (not started via hbmenu)
    RELOAD_SUPPORTED,   // GetReloadStatus answered
    RELOAD_UNSUPPORTED, // session ok, command refused
} ReloadSupport;

static inline ReloadSupport reload_support_decide(bool session_ok,
                                                  unsigned status_rc) {
    if (!session_ok)
        return RELOAD_NO_SESSION;
    return status_rc == 0 ? RELOAD_SUPPORTED : RELOAD_UNSUPPORTED;
}

// HenReloadPhase values (kaihen/protocol.h).
enum {
    RELOAD_PHASE_NONE = 0,
    RELOAD_PHASE_WAITING = 1,
    RELOAD_PHASE_RUNNING = 2,
    RELOAD_PHASE_FAILED = 3,
    RELOAD_PHASE_PLUGINS = 4,
    RELOAD_PHASE_FINISHED = 5,
};

// A reload that reached Plugins/Finished is the new HEN running:
// the caller's old sessions are gone and it must exit to HOME.
static inline bool reload_phase_is_new_hen(unsigned phase) {
    return phase == RELOAD_PHASE_PLUGINS || phase == RELOAD_PHASE_FINISHED;
}

#endif // HEN_SWITCHER_LOGIC_H
