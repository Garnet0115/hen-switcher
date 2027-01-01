// hen-switcher v0.1.9 - kaiHEN / okaihen profile switcher + plugin
// manager for Switch 2 (23.0.1, kaiHEN via Civ7 autoloader).
// Author: Muse feat.Garnet. Prototype for hardware test.
//
// Safety contract:
//  - Writes only under sdmc:/switch/hen-switcher/, plus rename-swap
//    of sdmc:/kaihen (previous set kept as sdmc:/kaihen.prev-<ts>)
//    and sdmc:/hbmenu.nro (kept as sdmc:/hbmenu.prev-<ts>.nro).
//  - Deletion is explicit and scoped (Issue #4): the user can
//    delete a stored profile or an old prev backup from the list
//    (Minus, with confirmation); the profile matching the live
//    set and the newest prev backup are refused. An optional
//    retention cap (default unlimited) prunes old copies only:
//    prev backups and moved-aside profiles, oldest first, per
//    HEN family, never the live-matching copy or the newest
//    prev. Other deletions are this tool's own temp/stage/
//    download files, plus explicit file-manager operations.
//  - Long list-row text (v0.1.9): the selected row marquees
//    horizontally (title + sub line) after a short rest;
//    other rows stay ellipsis-truncated. Display only.
//  - File manager (v0.1.8): browse/copy/move/rename/delete on
//    sdmc:/ only. The live /kaihen tree, /hbmenu.nro and
//    /switch/hen-switcher itself are refused; /switch and
//    kaihen-adjacent paths warn strongly. Overwrites confirm.
//  - Switching is refused until the live set exactly matches a
//    stored profile manifest (snapshot protection), and refused
//    when staged verification or the free-space check fails.
//  - Downloads land in a stored profile only, under *-dl ids
//    distinct from the snapshot slots, so a download can never
//    displace a snapshot. Live /kaihen is never written by the
//    download path. Socket/SSL services are
//    initialized lazily, only when the download screen is used.
//  - A switch changes files on the SD card only. The running HEN
//    is unchanged until reboot + Civ7 Load Game re-entry, or a
//    hot reload when the running HEN supports it (Issue #3:
//    official kaiHEN 1.0.0+; detected by probing the HEN
//    GetReloadStatus command, never guessed from a version).
//    Reload replaces HEN+RO with /kaihen/bin/{hen,ro}/main and
//    restarts plugins; afterwards this app must exit to HOME.
//
// Verified release layouts (GitHub API + zip listing):
//  - ouncebrew/kaihen 20261201.1 (2026-12-16), asset
//    kaiHEN-20261201.1.zip: sdcard/kaihen/**, sdcard/hbmenu.nro,
//    bootstrap.bin at zip root. Pinned as the date-based entry.
//  - ouncebrew/kaihen 1.0.0 (2026-12-30), asset kaihen_1_0_0.zip
//    (21,482,550 bytes): same sdcard layout, bootstrap.bin at zip
//    root, plus sdcard/switch/hpak.nro and ounceshell (not
//    extracted). Separate pinned entry (official100-dl); its
//    release notes warn most autoloaders (incl. Civ VII) may need
//    updates, only SmileBASIC 4 officially supported.
//  - Doofenshmirtz-Homebrew-Incorporated/okaihen latest
//    build-4d1a496..., asset okaihen.zip: hen/main, ro/main,
//    attach/subsdk, bootstrap.bin (overlay; no game/main, no
//    hbmenu, no plugins/nupvfs) -> built on the official base.
//  - Olmectron/nx2-flow v0.8.2 asset kaihen-nx2-fork-20261208.1.zip:
//    sdcard/kaihen/bin/{hen,ro}/main only; its README requires the
//    SeanHeuc/kaihen 20261208.1 full set as base -> built on that.
//  - SeanHeuc/kaihen latest 20261219.1, asset
//    kaiHEN-20261219.1.zip (verified 2026-12-25): sdcard/kaihen/**
//    (bootstrap at kaihen/bin/bootstrap.bin; older releases had
//    kaihen/bootstrap.bin), sdcard/hbmenu.nro,
//    sdcard/switch/ounceshell/ounceshell.nro (not extracted:
//    profiles hold kaihen/ + hbmenu.nro only).

#include <switch.h>

#include <arpa/inet.h>
#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <limits.h>
#include <minizip/unzip.h>
#include <netdb.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <time.h>
#include <unistd.h>

#include "logic.h"

static int g_lang = 0; // 0 = Japanese, 1 = English
#include "strings.h"

#define APP_VERSION "0.1.9"
#define BASE_DIR "sdmc:/switch/hen-switcher"
#define PROFILES_DIR BASE_DIR "/profiles"
#define CONFIG_PATH BASE_DIR "/config.txt"
#define LOG_PATH BASE_DIR "/hen-switcher.log"
#define LIVE_KAIHEN "sdmc:/kaihen"
#define LIVE_HBMENU "sdmc:/hbmenu.nro"
#define MAX_REDIRECTS 6
#define HEADER_MAX 32768
#define IO_BUF_SIZE (64 * 1024)
#define MAX_DOWNLOAD_SIZE (128ull * 1024 * 1024)
#define MAX_API_SIZE (2 * 1024 * 1024)

// ---------------------------------------------------------------- logging

static FILE* g_log;
static void log_line(const char* fmt, ...) {
    char buf[1536];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    if (g_log) {
        time_t now = time(NULL);
        struct tm tmv;
        localtime_r(&now, &tmv);
        fprintf(g_log, "[%04d-%02d-%02d %02d:%02d:%02d] %s\n",
                tmv.tm_year + 1900, tmv.tm_mon + 1, tmv.tm_mday,
                tmv.tm_hour, tmv.tm_min, tmv.tm_sec, buf);
        fflush(g_log);
    }
}

#include "gui_part.h"

// ------------------------------------------------------------- fs helpers

static bool path_exists(const char* path) {
    struct stat st;
    return stat(path, &st) == 0;
}

static bool path_is_dir(const char* path) {
    struct stat st;
    return stat(path, &st) == 0 && S_ISDIR(st.st_mode);
}

static long long path_size(const char* path) {
    struct stat st;
    return stat(path, &st) == 0 ? (long long)st.st_size : -1;
}

static bool mkdirs(const char* dir) {
    char copy[512];
    if (strlen(dir) >= sizeof(copy))
        return false;
    strcpy(copy, dir);
    char* p = strchr(copy, ':');
    p = p ? p + 1 : copy;
    if (*p == '/')
        p++;
    for (; *p; p++) {
        if (*p == '/') {
            *p = '\0';
            if (mkdir(copy, 0777) != 0 && errno != EEXIST)
                return false;
            *p = '/';
        }
    }
    return mkdir(copy, 0777) == 0 || errno == EEXIST;
}

static bool mkdirs_for_file(const char* path) {
    char copy[512];
    if (strlen(path) >= sizeof(copy))
        return false;
    strcpy(copy, path);
    char* slash = strrchr(copy, '/');
    if (!slash)
        return true;
    *slash = '\0';
    return mkdirs(copy);
}

static void timestamp_str(char* out, size_t out_size) {
    time_t now = time(NULL);
    struct tm tmv;
    localtime_r(&now, &tmv);
    snprintf(out, out_size, "%04d%02d%02d-%02d%02d%02d", tmv.tm_year + 1900,
             tmv.tm_mon + 1, tmv.tm_mday, tmv.tm_hour, tmv.tm_min,
             tmv.tm_sec);
}

static void datetime_str(char* out, size_t out_size) {
    time_t now = time(NULL);
    struct tm tmv;
    localtime_r(&now, &tmv);
    snprintf(out, out_size, "%04d-%02d-%02d %02d:%02d:%02d",
             tmv.tm_year + 1900, tmv.tm_mon + 1, tmv.tm_mday, tmv.tm_hour,
             tmv.tm_min, tmv.tm_sec);
}

// Hash one file (FNV-1a 64). Returns false on read error.
static bool hash_file(const char* path, uint64_t* hash_out,
                      unsigned long long* size_out) {
    FILE* f = fopen(path, "rb");
    if (!f)
        return false;
    static unsigned char buf[IO_BUF_SIZE];
    uint64_t h = FNV1A64_OFFSET;
    unsigned long long total = 0;
    size_t n;
    while ((n = fread(buf, 1, sizeof(buf), f)) > 0) {
        h = fnv1a64_update(h, buf, n);
        total += n;
    }
    bool ok = ferror(f) == 0;
    fclose(f);
    if (!ok)
        return false;
    *hash_out = h;
    *size_out = total;
    return true;
}

// Walk root_dir recursively; manifest paths are rel_prefix + relative
// path (e.g. root "sdmc:/kaihen", prefix "kaihen/").
static bool walk_manifest(const char* root_dir, const char* rel_prefix,
                          Manifest* m) {
    DIR* d = opendir(root_dir);
    if (!d)
        return false;
    struct dirent* e;
    bool ok = true;
    while ((e = readdir(d)) != NULL) {
        if (strcmp(e->d_name, ".") == 0 || strcmp(e->d_name, "..") == 0)
            continue;
        char full[512], rel[MANIFEST_PATH_MAX];
        snprintf(full, sizeof(full), "%s/%s", root_dir, e->d_name);
        if (snprintf(rel, sizeof(rel), "%s%s", rel_prefix, e->d_name) >=
            (int)sizeof(rel)) {
            log_line("walk: path too long, skipped: %s", full);
            ok = false;
            continue;
        }
        struct stat st;
        if (stat(full, &st) != 0) {
            log_line("walk: stat failed: %s", full);
            ok = false;
            continue;
        }
        if (S_ISDIR(st.st_mode)) {
            char sub_prefix[MANIFEST_PATH_MAX];
            snprintf(sub_prefix, sizeof(sub_prefix), "%s/", rel);
            if (!walk_manifest(full, sub_prefix, m))
                ok = false;
        } else {
            uint64_t h;
            unsigned long long size;
            if (!hash_file(full, &h, &size)) {
                log_line("walk: hash failed: %s", full);
                ok = false;
                continue;
            }
            if (!manifest_add(m, rel, size, h)) {
                log_line("walk: manifest full/too long at %s", rel);
                ok = false;
            }
        }
    }
    closedir(d);
    return ok;
}

// Manifest of a set rooted at set_root: set_root/kaihen/** as
// "kaihen/**" plus set_root/hbmenu.nro if present. For the live set
// set_root is "sdmc:" (kaihen at sdmc:/kaihen).
static bool set_manifest(const char* set_root, Manifest* m) {
    manifest_init(m);
    char kaihen_dir[512];
    snprintf(kaihen_dir, sizeof(kaihen_dir), "%s/kaihen", set_root);
    bool ok = true;
    if (path_is_dir(kaihen_dir)) {
        if (!walk_manifest(kaihen_dir, "kaihen/", m))
            ok = false;
    }
    char hbmenu[512];
    snprintf(hbmenu, sizeof(hbmenu), "%s/hbmenu.nro", set_root);
    if (path_exists(hbmenu)) {
        uint64_t h;
        unsigned long long size;
        if (hash_file(hbmenu, &h, &size))
            manifest_add(m, "hbmenu.nro", size, h);
        else
            ok = false;
    }
    return ok;
}

// Copy one file, verifying the copy hashes to the same value.
static bool copy_file_verified(const char* src, const char* dest,
                               uint64_t expect_hash,
                               unsigned long long expect_size) {
    if (!mkdirs_for_file(dest))
        return false;
    FILE* in = fopen(src, "rb");
    if (!in)
        return false;
    char tmp[560];
    snprintf(tmp, sizeof(tmp), "%s.hstmp", dest);
    FILE* out = fopen(tmp, "wb");
    if (!out) {
        fclose(in);
        return false;
    }
    static unsigned char buf[IO_BUF_SIZE];
    uint64_t h = FNV1A64_OFFSET;
    unsigned long long total = 0;
    size_t n;
    bool ok = true;
    while ((n = fread(buf, 1, sizeof(buf), in)) > 0) {
        h = fnv1a64_update(h, buf, n);
        total += n;
        if (fwrite(buf, 1, n, out) != n) {
            ok = false;
            break;
        }
    }
    if (ferror(in))
        ok = false;
    fclose(in);
    if (fclose(out) != 0)
        ok = false;
    if (ok && (h != expect_hash || total != expect_size)) {
        log_line("copy verify mismatch: %s (size %llu/%llu)", dest, total,
                 expect_size);
        ok = false;
    }
    if (!ok) {
        unlink(tmp);
        return false;
    }
    unlink(dest);
    if (rename(tmp, dest) != 0) {
        log_line("copy rename failed: %s -> %s (%s)", tmp, dest,
                 strerror(errno));
        unlink(tmp);
        return false;
    }
    return true;
}

// Copy every file in manifest from src_root to dest_root
// (manifest paths are relative to both roots). Progress callback
// receives (files_done, files_total, bytes_done, bytes_total).
typedef void (*CopyProgressFn)(int files_done, int files_total,
                               unsigned long long bytes_done,
                               unsigned long long bytes_total, void* user);

static bool copy_set(const char* src_root, const char* dest_root,
                     const Manifest* m, CopyProgressFn progress, void* user,
                     char* err, size_t err_size) {
    unsigned long long bytes_total = manifest_total_size(m);
    unsigned long long bytes_done = 0;
    for (int i = 0; i < m->count; i++) {
        const ManifestEntry* e = &m->entries[i];
        char src[512], dest[512];
        snprintf(src, sizeof(src), "%s/%s", src_root, e->path);
        snprintf(dest, sizeof(dest), "%s/%s", dest_root, e->path);
        if (!copy_file_verified(src, dest, e->hash, e->size)) {
            snprintf(err, err_size, "copy failed: %s", e->path);
            log_line("copy_set: %s (%s -> %s)", err, src, dest);
            return false;
        }
        bytes_done += e->size;
        if (progress)
            progress(i + 1, m->count, bytes_done, bytes_total, user);
    }
    return true;
}

// Recursively delete a directory tree, strictly scoped: dir must
// start with allowed_prefix (which ends with the distinguishing
// part, e.g. BASE_DIR "/" or "sdmc:/kaihen.prev-"), and every
// child path is built from it, so nothing outside can be reached.
// Entry names with a separator or ".." are refused outright.
static bool delete_tree_scoped(const char* dir,
                               const char* allowed_prefix) {
    if (strncmp(dir, allowed_prefix, strlen(allowed_prefix)) != 0) {
        log_line("delete_tree refused (outside %s): %s", allowed_prefix,
                 dir);
        return false;
    }
    DIR* d = opendir(dir);
    if (!d)
        return unlink(dir) == 0;
    bool ok = true;
    struct dirent* e;
    while ((e = readdir(d)) != NULL) {
        if (strcmp(e->d_name, ".") == 0 || strcmp(e->d_name, "..") == 0)
            continue;
        if (strchr(e->d_name, '/') || strchr(e->d_name, '\\')) {
            log_line("delete_tree refused entry name: %s", e->d_name);
            ok = false;
            continue;
        }
        char full[512];
        if (snprintf(full, sizeof(full), "%s/%s", dir, e->d_name) >=
            (int)sizeof(full)) {
            ok = false;
            continue;
        }
        struct stat st;
        if (stat(full, &st) == 0 && S_ISDIR(st.st_mode)) {
            if (!delete_tree_scoped(full, allowed_prefix))
                ok = false;
        } else if (unlink(full) != 0) {
            ok = false;
        }
    }
    closedir(d);
    if (rmdir(dir) != 0)
        ok = false;
    return ok;
}

// This tool's own temp / stage / download dirs under BASE_DIR.
static bool delete_tree_own_temp(const char* dir) {
    return delete_tree_scoped(dir, BASE_DIR "/");
}

static bool free_space_bytes(unsigned long long* out) {
    FsFileSystem* fs = fsdevGetDeviceFileSystem("sdmc");
    if (!fs)
        return false;
    s64 free_bytes = 0;
    Result rc = fsFsGetFreeSpace(fs, "/", &free_bytes);
    if (R_FAILED(rc) || free_bytes < 0) {
        log_line("free space query failed rc=0x%x", rc);
        return false;
    }
    *out = (unsigned long long)free_bytes;
    return true;
}

static char* read_whole_file(const char* path, size_t max_size,
                             size_t* len_out) {
    FILE* f = fopen(path, "rb");
    if (!f)
        return NULL;
    char* buf = malloc(max_size + 1);
    if (!buf) {
        fclose(f);
        return NULL;
    }
    size_t len = fread(buf, 1, max_size, f);
    fclose(f);
    buf[len] = '\0';
    if (len_out)
        *len_out = len;
    return buf;
}

static bool write_whole_file(const char* path, const char* data, size_t len) {
    if (!mkdirs_for_file(path))
        return false;
    char tmp[560];
    snprintf(tmp, sizeof(tmp), "%s.hstmp", path);
    FILE* f = fopen(tmp, "wb");
    if (!f)
        return false;
    bool ok = fwrite(data, 1, len, f) == len;
    if (fclose(f) != 0)
        ok = false;
    if (!ok) {
        unlink(tmp);
        return false;
    }
    unlink(path);
    return rename(tmp, path) == 0;
}

// ----------------------------------------------------------------- config

// Retention cap for old copies (Issue #4); 0 = unlimited.
static int g_snapshot_cap = 0;
// File-manager protection for the live set / own folder.
// Default ON; OFF still asks a strong confirmation each time.
static int g_filer_protect = 1;

static void config_load(void) {
    char* text = read_whole_file(CONFIG_PATH, 4096, NULL);
    if (text) {
        if (strstr(text, "lang=en"))
            g_lang = 1;
        else if (strstr(text, "lang=ja"))
            g_lang = 0;
        if (strstr(text, "filer_protect=off"))
            g_filer_protect = 0;
        else if (strstr(text, "filer_protect=on"))
            g_filer_protect = 1;
        const char* cap = strstr(text, "snapshot_cap=");
        if (cap) {
            int v = atoi(cap + strlen("snapshot_cap="));
            if (cap_value_valid(v))
                g_snapshot_cap = v;
        }
        free(text);
        return;
    }
    // First run: console language decides.
    if (R_SUCCEEDED(setInitialize())) {
        u64 lang_code = 0;
        if (R_SUCCEEDED(setGetLanguageCode(&lang_code))) {
            SetLanguage lang;
            if (R_SUCCEEDED(setMakeLanguage(lang_code, &lang)))
                g_lang = (lang == SetLanguage_JA) ? 0 : 1;
        }
        setExit();
    }
}

static void config_save(void) {
    char buf[256];
    int n = snprintf(buf, sizeof(buf),
                     "# hen-switcher config\nlang=%s\nsnapshot_cap=%d\n"
                     "filer_protect=%s\n",
                     g_lang ? "en" : "ja", g_snapshot_cap,
                     g_filer_protect ? "on" : "off");
    write_whole_file(CONFIG_PATH, buf, (size_t)n);
}

// ------------------------------------------------------------------ HTTPS
// Adapted from gh-updater: system ssl service, peer CA + hostname +
// date verification, redirect following, chunked + content-length.

typedef struct {
    char host[256];
    char path[1536];
    int port;
} Url;

static bool parse_url(const char* url, Url* out) {
    if (strncmp(url, "https://", 8) != 0)
        return false;
    const char* host = url + 8;
    const char* slash = strchr(host, '/');
    const char* host_end = slash ? slash : host + strlen(host);
    const char* colon = memchr(host, ':', (size_t)(host_end - host));
    const char* name_end = colon ? colon : host_end;
    size_t host_len = (size_t)(name_end - host);
    if (host_len == 0 || host_len >= sizeof(out->host))
        return false;
    memcpy(out->host, host, host_len);
    out->host[host_len] = '\0';
    out->port = colon ? atoi(colon + 1) : 443;
    if (out->port <= 0 || out->port > 65535)
        return false;
    snprintf(out->path, sizeof(out->path), "%s", slash ? slash : "/");
    return true;
}

// Resolve a possibly-relative redirect Location against the current URL.
static bool join_url(const char* base, const char* location, char* out, size_t out_size) {
    if (strncmp(location, "https://", 8) == 0) {
        return snprintf(out, out_size, "%s", location) < (int)out_size;
    }
    Url b;
    if (!parse_url(base, &b))
        return false;
    if (strncmp(location, "//", 2) == 0)
        return snprintf(out, out_size, "https:%s", location) < (int)out_size;
    if (location[0] == '/') {
        if (b.port == 443)
            return snprintf(out, out_size, "https://%s%s", b.host, location) < (int)out_size;
        return snprintf(out, out_size, "https://%s:%d%s", b.host, b.port, location) < (int)out_size;
    }
    char dir[1536];
    snprintf(dir, sizeof(dir), "%s", b.path);
    char* last = strrchr(dir, '/');
    if (last)
        last[1] = '\0';
    else
        strcpy(dir, "/");
    if (b.port == 443)
        return snprintf(out, out_size, "https://%s%s%s", b.host, dir, location) < (int)out_size;
    return snprintf(out, out_size, "https://%s:%d%s%s", b.host, b.port, dir, location) < (int)out_size;
}

typedef struct {
    SslContext context;
    SslConnection connection;
    int sock;
    bool context_open;
    bool connection_open;
    // Buffered reader over sslConnectionRead.
    uint8_t buf[IO_BUF_SIZE];
    size_t buf_pos;
    size_t buf_len;
    bool eof;
} Tls;

static void tls_close(Tls* tls) {
    if (tls->connection_open) {
        sslConnectionClose(&tls->connection);
        tls->connection_open = false;
    }
    if (tls->context_open) {
        sslContextClose(&tls->context);
        tls->context_open = false;
    }
    if (tls->sock >= 0) {
        close(tls->sock);
        tls->sock = -1;
    }
}

static bool tls_open(Tls* tls, const Url* url, char* err, size_t err_size) {
    memset(tls, 0, sizeof(*tls));
    tls->sock = -1;

    char service[8];
    snprintf(service, sizeof(service), "%d", url->port);
    struct addrinfo hints;
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    struct addrinfo* addrs = NULL;
    int gai = getaddrinfo(url->host, service, &hints, &addrs);
    if (gai != 0) {
        snprintf(err, err_size, "DNS lookup failed for %s (%s). "
                 "Check the Wi-Fi connection and DNS settings.",
                 url->host, gai_strerror(gai));
        return false;
    }
    int last_errno = 0;
    for (struct addrinfo* a = addrs; a; a = a->ai_next) {
        int fd = socket(a->ai_family, a->ai_socktype, a->ai_protocol);
        if (fd < 0) {
            last_errno = errno;
            continue;
        }
        struct timeval tv = { .tv_sec = 30, .tv_usec = 0 };
        setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
        setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv));
        if (connect(fd, a->ai_addr, a->ai_addrlen) == 0) {
            tls->sock = fd;
            break;
        }
        last_errno = errno;
        close(fd);
    }
    freeaddrinfo(addrs);
    if (tls->sock < 0) {
        snprintf(err, err_size, "Could not connect to %s:%d (%s).",
                 url->host, url->port, strerror(last_errno));
        return false;
    }

    Result rc = sslCreateContext(&tls->context, SslVersion_Auto24);
    if (R_FAILED(rc)) {
        snprintf(err, err_size, "sslCreateContext failed (0x%x).", rc);
        tls_close(tls);
        return false;
    }
    tls->context_open = true;
    rc = sslContextCreateConnection(&tls->context, &tls->connection);
    if (R_FAILED(rc)) {
        snprintf(err, err_size, "sslContextCreateConnection failed (0x%x).", rc);
        tls_close(tls);
        return false;
    }
    tls->connection_open = true;
    sslConnectionSetOption(&tls->connection, SslOptionType_DoNotCloseSocket, true);
    int ssl_fd = socketSslConnectionSetSocketDescriptor(&tls->connection, tls->sock);
    if (ssl_fd < 0 && errno != ENOENT) {
        snprintf(err, err_size, "SSL socket setup failed (0x%x).", socketGetLastResult());
        tls_close(tls);
        return false;
    }
    rc = sslConnectionSetHostName(&tls->connection, url->host, (u32)strlen(url->host) + 1);
    if (R_FAILED(rc)) {
        snprintf(err, err_size, "sslConnectionSetHostName failed (0x%x).", rc);
        tls_close(tls);
        return false;
    }
    rc = sslConnectionSetVerifyOption(&tls->connection,
                                      SslVerifyOption_PeerCa |
                                      SslVerifyOption_HostName |
                                      SslVerifyOption_DateCheck);
    if (R_FAILED(rc)) {
        snprintf(err, err_size, "sslConnectionSetVerifyOption failed (0x%x).", rc);
        tls_close(tls);
        return false;
    }
    rc = sslConnectionDoHandshake(&tls->connection, NULL, NULL, NULL, 0);
    if (R_FAILED(rc)) {
        snprintf(err, err_size,
                 "TLS handshake with %s failed (0x%x). If the console clock "
                 "is wrong, certificate date checks fail - check the date/time.",
                 url->host, rc);
        tls_close(tls);
        return false;
    }
    return true;
}

// Read up to len bytes. Returns bytes read, 0 on EOF, -1 on error.
static ssize_t tls_read(Tls* tls, void* out, size_t len) {
    if (tls->buf_pos >= tls->buf_len) {
        if (tls->eof)
            return 0;
        u32 got = 0;
        Result rc = sslConnectionRead(&tls->connection, tls->buf,
                                      sizeof(tls->buf), &got);
        if (R_FAILED(rc) || got == 0) {
            tls->eof = true;
            return R_FAILED(rc) ? -1 : 0;
        }
        tls->buf_pos = 0;
        tls->buf_len = got;
    }
    size_t avail = tls->buf_len - tls->buf_pos;
    if (len > avail)
        len = avail;
    memcpy(out, tls->buf + tls->buf_pos, len);
    tls->buf_pos += len;
    return (ssize_t)len;
}

static bool tls_write_all(Tls* tls, const char* data, size_t len) {
    size_t sent = 0;
    while (sent < len) {
        u32 wrote = 0;
        Result rc = sslConnectionWrite(&tls->connection, data + sent,
                                       (u32)(len - sent), &wrote);
        if (R_FAILED(rc) || wrote == 0)
            return false;
        sent += wrote;
    }
    return true;
}

typedef struct {
    int status;
    long long content_length; // -1 if absent
    bool chunked;
    char location[2048];
} HttpHead;

// Send a GET and read the response head. Body bytes already buffered in
// tls remain available through tls_read. accept may be NULL for */*.
static bool http_get_head_ex(Tls* tls, const Url* url, const char* accept,
                             const char* extra_header,
                             HttpHead* head, char* err, size_t err_size) {
    char request[4096];
    int n = snprintf(request, sizeof(request),
                     "GET %s HTTP/1.1\r\n"
                     "Host: %s\r\n"
                     "User-Agent: %s\r\n"
                     "Accept: %s\r\n"
                     "%s"
                     "Connection: close\r\n"
                     "\r\n",
                     url->path, url->host, "hen-switcher/" APP_VERSION " (kaiHEN Switch 2 homebrew)",
                     accept ? accept : "*/*",
                     extra_header ? extra_header : "");
    if (n <= 0 || n >= (int)sizeof(request)) {
        snprintf(err, err_size, "Request too long.");
        return false;
    }
    if (!tls_write_all(tls, request, (size_t)n)) {
        snprintf(err, err_size, "Failed to send request to %s.", url->host);
        return false;
    }

    static char header[HEADER_MAX];
    size_t used = 0;
    // Read until end of headers. Byte-at-a-time through the buffered reader
    // is fine for a header block.
    while (used < sizeof(header) - 1) {
        char c;
        ssize_t r = tls_read(tls, &c, 1);
        if (r < 0) {
            snprintf(err, err_size, "Connection to %s failed while reading the response.", url->host);
            return false;
        }
        if (r == 0)
            break;
        header[used++] = c;
        if (used >= 4 && memcmp(header + used - 4, "\r\n\r\n", 4) == 0)
            break;
    }
    header[used] = '\0';
    if (used < 4 || memcmp(header + used - 4, "\r\n\r\n", 4) != 0) {
        snprintf(err, err_size, "Malformed or oversized response from %s.", url->host);
        return false;
    }

    memset(head, 0, sizeof(*head));
    head->content_length = -1;
    if (sscanf(header, "HTTP/%*d.%*d %d", &head->status) != 1) {
        snprintf(err, err_size, "Could not parse response from %s.", url->host);
        return false;
    }
    // Scan header lines case-insensitively.
    for (char* line = header; line; ) {
        char* next = strstr(line, "\r\n");
        if (next)
            *next = '\0';
        if (strncasecmp(line, "Content-Length:", 15) == 0)
            head->content_length = strtoll(line + 15, NULL, 10);
        else if (strncasecmp(line, "Transfer-Encoding:", 18) == 0 &&
                 strcasestr(line, "chunked"))
            head->chunked = true;
        else if (strncasecmp(line, "Location:", 9) == 0) {
            const char* v = line + 9;
            while (*v == ' ' || *v == '\t')
                v++;
            snprintf(head->location, sizeof(head->location), "%s", v);
        }
        line = next ? next + 2 : NULL;
    }
    return true;
}

static bool http_get_head(Tls* tls, const Url* url, const char* accept,
                          HttpHead* head, char* err, size_t err_size) {
    return http_get_head_ex(tls, url, accept, NULL, head, err, err_size);
}

// Body sinks: a file on the SD card, or a capped memory buffer.
typedef bool (*SinkFn)(void* ctx, const uint8_t* data, size_t len);

static bool file_sink(void* ctx, const uint8_t* data, size_t len) {
    return fwrite(data, 1, len, (FILE*)ctx) == len;
}

typedef struct {
    char* buf;
    size_t len;
    size_t cap;
    size_t max;
} MemSink;

static bool mem_sink(void* ctx, const uint8_t* data, size_t len) {
    MemSink* m = (MemSink*)ctx;
    if (m->len + len > m->max)
        return false;
    if (m->len + len + 1 > m->cap) {
        size_t cap = m->cap ? m->cap : 65536;
        while (cap < m->len + len + 1)
            cap *= 2;
        char* buf = realloc(m->buf, cap);
        if (!buf)
            return false;
        m->buf = buf;
        m->cap = cap;
    }
    memcpy(m->buf + m->len, data, len);
    m->len += len;
    m->buf[m->len] = '\0';
    return true;
}

// Stream the body to a sink. Returns bytes written, or -1 on error.
typedef void (*ProgressFn)(unsigned long long done, long long total, void* user);

static long long http_read_body(Tls* tls, const HttpHead* head,
                                SinkFn sink, void* sink_ctx,
                                ProgressFn progress, void* user,
                                char* err, size_t err_size) {
    static uint8_t buf[IO_BUF_SIZE];
    unsigned long long done = 0;

    if (head->chunked) {
        for (;;) {
            // Chunk size line.
            char line[64];
            size_t li = 0;
            for (;;) {
                char c;
                ssize_t r = tls_read(tls, &c, 1);
                if (r <= 0) {
                    snprintf(err, err_size, "Connection closed inside chunked body.");
                    return -1;
                }
                if (c == '\n')
                    break;
                if (c != '\r' && li < sizeof(line) - 1)
                    line[li++] = c;
            }
            line[li] = '\0';
            unsigned long long chunk = strtoull(line, NULL, 16);
            if (chunk == 0) {
                // Trailer lines until an empty line; ignore contents.
                int empty = 0;
                while (!empty) {
                    li = 0;
                    for (;;) {
                        char c;
                        ssize_t r = tls_read(tls, &c, 1);
                        if (r <= 0)
                            return (long long)done;
                        if (c == '\n')
                            break;
                        if (c != '\r')
                            li++;
                    }
                    empty = (li == 0);
                }
                break;
            }
            unsigned long long left = chunk;
            while (left > 0) {
                size_t want = left > sizeof(buf) ? sizeof(buf) : (size_t)left;
                ssize_t r = tls_read(tls, buf, want);
                if (r <= 0) {
                    snprintf(err, err_size, "Connection closed mid-download.");
                    return -1;
                }
                if (sink && !sink(sink_ctx, buf, (size_t)r)) {
                    snprintf(err, err_size, "Writing the download failed (full card or too large?).");
                    return -1;
                }
                done += (unsigned long long)r;
                left -= (unsigned long long)r;
                if (progress)
                    progress(done, -1, user);
            }
            // Trailing CRLF after each chunk.
            char crlf[2];
            size_t got = 0;
            while (got < 2) {
                ssize_t r = tls_read(tls, crlf + got, 2 - got);
                if (r <= 0) {
                    snprintf(err, err_size, "Connection closed mid-download.");
                    return -1;
                }
                got += (size_t)r;
            }
        }
        return (long long)done;
    }

    unsigned long long left = head->content_length >= 0
        ? (unsigned long long)head->content_length : ULLONG_MAX;
    while (left > 0) {
        size_t want = left > sizeof(buf) ? sizeof(buf) : (size_t)left;
        ssize_t r = tls_read(tls, buf, want);
        if (r < 0) {
            snprintf(err, err_size, "Connection failed mid-download.");
            return -1;
        }
        if (r == 0)
            break;
        if (sink && !sink(sink_ctx, buf, (size_t)r)) {
            snprintf(err, err_size, "Writing the download failed (full card or too large?).");
            return -1;
        }
        done += (unsigned long long)r;
        if (left != ULLONG_MAX)
            left -= (unsigned long long)r;
        if (progress)
            progress(done, head->content_length, user);
    }
    if (head->content_length >= 0 && done != (unsigned long long)head->content_length) {
        snprintf(err, err_size,
                 "Download incomplete: got %llu of %lld bytes. Nothing was installed.",
                 done, head->content_length);
        return -1;
    }
    return (long long)done;
}

static bool is_redirect(int status) {
    return status == 301 || status == 302 || status == 303 ||
           status == 307 || status == 308;
}

// Shared GET-with-redirects driver. Exactly one of dest_path / final_url /
// mem must be set:
//  - dest_path: stream the body to that file.
//  - final_url: discard the body, return the post-redirect URL.
//  - mem: collect the body in memory (capped at mem->max).
// status_out (optional) receives the final HTTP status.
// Returns bytes downloaded, or -1 on error (err filled).
static long long https_get_ex(const char* url, const char* accept,
                              const char* dest_path,
                              char* final_url, size_t final_url_size,
                              MemSink* mem,
                              ProgressFn progress, void* user,
                              int* status_out,
                              char* err, size_t err_size) {
    char current[2048];
    snprintf(current, sizeof(current), "%s", url);
    for (int hop = 0; hop <= MAX_REDIRECTS; hop++) {
        Url parsed;
        if (!parse_url(current, &parsed)) {
            snprintf(err, err_size, "Unsupported URL: %s", current);
            return -1;
        }
        log_line("GET https://%s%s", parsed.host, parsed.path);
        Tls tls;
        if (!tls_open(&tls, &parsed, err, err_size))
            return -1;
        HttpHead head;
        if (!http_get_head(&tls, &parsed, accept, &head, err, err_size)) {
            tls_close(&tls);
            return -1;
        }
        log_line("  -> HTTP %d, content-length %lld%s", head.status,
                 head.content_length, head.chunked ? " (chunked)" : "");
        if (status_out)
            *status_out = head.status;
        if (is_redirect(head.status) && head.location[0]) {
            char next[2048];
            bool ok = join_url(current, head.location, next, sizeof(next));
            tls_close(&tls);
            if (!ok) {
                snprintf(err, err_size, "Bad redirect from %s.", parsed.host);
                return -1;
            }
            snprintf(current, sizeof(current), "%s", next);
            continue;
        }
        if (head.status != 200) {
            tls_close(&tls);
            if (head.status == 404)
                snprintf(err, err_size,
                         "HTTP 404 from %s. The release file name may have "
                         "changed; update manually this time.", parsed.host);
            else if (head.status == 403 || head.status == 429)
                snprintf(err, err_size,
                         "HTTP %d from %s (rate limited?). Wait a while and retry.",
                         head.status, parsed.host);
            else
                snprintf(err, err_size, "HTTP %d from %s.", head.status, parsed.host);
            return -1;
        }
        if (final_url) {
            // Caller only wanted the post-redirect URL; body is discarded.
            snprintf(final_url, final_url_size, "%s", current);
            tls_close(&tls);
            return 0;
        }
        if (mem) {
            long long bytes = http_read_body(&tls, &head, mem_sink, mem,
                                             progress, user, err, err_size);
            tls_close(&tls);
            return bytes;
        }
        FILE* dest = fopen(dest_path, "wb");
        if (!dest) {
            tls_close(&tls);
            snprintf(err, err_size, "Could not create %s (%s).",
                     dest_path, strerror(errno));
            return -1;
        }
        long long bytes = http_read_body(&tls, &head, file_sink, dest,
                                         progress, user, err, err_size);
        bool close_ok = fclose(dest) == 0;
        tls_close(&tls);
        if (bytes >= 0 && !close_ok) {
            snprintf(err, err_size, "Writing to the SD card failed (full card?).");
            return -1;
        }
        return bytes;
    }
    snprintf(err, err_size, "Too many redirects.");
    return -1;
}


// --------------------------------------------------------------- profiles

#define MAX_PROFILES 32

typedef struct {
    char id[64];
    char dir[512];
    ProfileMeta meta;
    bool meta_ok;      // profile.txt parsed
    bool switchable;   // required files present in manifest
    char missing[128];
    HenFamily family;  // display grouping/color only
} Profile;

static Profile g_profiles[MAX_PROFILES];
static int g_profile_count;
static Manifest g_current_manifest;
static bool g_current_ok;      // live set readable
static int g_current_match;    // profile index matching live set, or -1

static void profiles_scan(void) {
    g_profile_count = 0;
    DIR* d = opendir(PROFILES_DIR);
    if (!d)
        return;
    struct dirent* e;
    while ((e = readdir(d)) != NULL && g_profile_count < MAX_PROFILES) {
        if (e->d_name[0] == '.')
            continue; // temp dirs (.tmp-*) and dotfiles
        char dir[512];
        snprintf(dir, sizeof(dir), "%s/%s", PROFILES_DIR, e->d_name);
        if (!path_is_dir(dir))
            continue;
        Profile* p = &g_profiles[g_profile_count];
        memset(p, 0, sizeof(*p));
        snprintf(p->id, sizeof(p->id), "%s", e->d_name);
        snprintf(p->dir, sizeof(p->dir), "%s", dir);
        char meta_path[560];
        snprintf(meta_path, sizeof(meta_path), "%s/profile.txt", dir);
        char* text = read_whole_file(meta_path, 256 * 1024, NULL);
        if (text) {
            p->meta_ok = profile_meta_parse(text, &p->meta);
            free(text);
        }
        if (!p->meta_ok) {
            // No (valid) metadata: build a manifest from disk so the
            // profile is still listed; it becomes switchable only if
            // the required files are really there. Hashes computed
            // now become the reference for staged verification.
            profile_meta_init(&p->meta);
            snprintf(p->meta.name, sizeof(p->meta.name), "%s", p->id);
            snprintf(p->meta.id, sizeof(p->meta.id), "%s", p->id);
            snprintf(p->meta.source, sizeof(p->meta.source), "manual");
            set_manifest(dir, &p->meta.manifest);
            p->meta_ok = true;
            log_line("profile %s: no profile.txt, manifest from disk (%d files)",
                     p->id, p->meta.manifest.count);
        }
        if (!p->meta.name[0])
            snprintf(p->meta.name, sizeof(p->meta.name), "%s", p->id);
        p->switchable = manifest_has_required(&p->meta.manifest, p->missing,
                                              sizeof(p->missing));
        bool has_nupvfs =
            manifest_find(&p->meta.manifest,
                          "kaihen/plugins/nupvfs.nso") != NULL ||
            manifest_find(&p->meta.manifest,
                          "kaihen/plugins/nupvfs/nupvfs.nso") != NULL;
        p->family = family_classify(p->id, p->meta.source, p->meta.base,
                                    p->meta.name, has_nupvfs);
        g_profile_count++;
    }
    closedir(d);
    // Group by HEN family (official, okaihen, SeanHeuc, nx2-flow,
    // other), then by id, so the list reads in family blocks.
    for (int i = 0; i < g_profile_count; i++)
        for (int j = i + 1; j < g_profile_count; j++)
            if (family_order_cmp(g_profiles[j].family, g_profiles[j].id,
                                 g_profiles[i].family,
                                 g_profiles[i].id) < 0) {
                static Profile tmp;
                tmp = g_profiles[i];
                g_profiles[i] = g_profiles[j];
                g_profiles[j] = tmp;
            }
}

static void current_rescan(void) {
    g_current_ok = set_manifest("sdmc:", &g_current_manifest);
    g_current_match = -1;
    if (g_current_ok) {
        for (int i = 0; i < g_profile_count; i++) {
            if (manifest_equal(&g_current_manifest,
                               &g_profiles[i].meta.manifest)) {
                g_current_match = i;
                break;
            }
        }
    }
    log_line("current set: %d files, %.1f MB, match=%s",
             g_current_manifest.count,
             manifest_total_size(&g_current_manifest) / 1048576.0,
             g_current_match >= 0 ? g_profiles[g_current_match].id : "(none)");
}

// Defined with the GUI screens below; draws one "Scanning..." frame
// so a long /kaihen hash walk never looks like a black-screen hang
// (Issue #1: large /kaihen/contents/ can take minutes to hash).
static void gui_scanning_splash(void);

static void rescan_all(void) {
    gui_scanning_splash();
    log_line("rescan: start");
    profiles_scan();
    current_rescan();
    log_line("rescan: done");
}

// Heuristic guess of the live environment (display only; switching
// decisions never depend on this).
typedef enum {
    GUESS_NONE,
    GUESS_OKAIHEN_FOLDER,
    GUESS_OKAIHEN_FLAT,
    GUESS_UNKNOWN,
} EnvGuess;

static EnvGuess guess_current_env(void) {
    if (!path_is_dir(LIVE_KAIHEN))
        return GUESS_NONE;
    if (path_exists(LIVE_KAIHEN "/plugins/nupvfs/nupvfs.nso"))
        return GUESS_OKAIHEN_FOLDER;
    if (path_exists(LIVE_KAIHEN "/plugins/nupvfs.nso"))
        return GUESS_OKAIHEN_FLAT;
    return GUESS_UNKNOWN;
}

// Write profile.txt for a profile dir from meta (manifest included).
static bool profile_write_meta(const char* dir, const ProfileMeta* meta) {
    static char buf[256 * 1024];
    int n = profile_meta_serialize(meta, buf, sizeof(buf));
    if (n < 0)
        return false;
    char path[560];
    snprintf(path, sizeof(path), "%s/profile.txt", dir);
    return write_whole_file(path, buf, (size_t)n);
}

// Move an existing profile dir aside (never delete). Returns true if
// the slot is now free.
static bool profile_move_aside(const char* id) {
    char dir[512];
    snprintf(dir, sizeof(dir), "%s/%s", PROFILES_DIR, id);
    if (!path_exists(dir))
        return true;
    char ts[32], aside[512];
    timestamp_str(ts, sizeof(ts));
    snprintf(aside, sizeof(aside), "%s/%s.old-%s", PROFILES_DIR, id, ts);
    if (path_exists(aside))
        return false;
    log_line("moving existing profile aside: %s -> %s", dir, aside);
    return rename(dir, aside) == 0;
}

// Install a fully-built temp profile dir into profiles/<id>.
// tmp_dir must be under BASE_DIR. Existing slot is moved aside.
static bool profile_install_tmp(const char* tmp_dir, const char* id,
                                char* err, size_t err_size) {
    if (!profile_id_valid(id)) {
        snprintf(err, err_size, "invalid profile id: %s", id);
        return false;
    }
    if (!profile_move_aside(id)) {
        snprintf(err, err_size, "could not move existing profile %s aside",
                 id);
        return false;
    }
    char dir[512];
    snprintf(dir, sizeof(dir), "%s/%s", PROFILES_DIR, id);
    if (rename(tmp_dir, dir) != 0) {
        snprintf(err, err_size, "rename %s -> %s failed (%s)", tmp_dir, dir,
                 strerror(errno));
        return false;
    }
    log_line("profile installed: %s", dir);
    return true;
}

// Snapshot the live set into profiles/<id>.
static bool snapshot_current(const char* id, const char* name,
                             CopyProgressFn progress, void* user,
                             char* err, size_t err_size) {
    static Manifest m;
    gui_scanning_splash();
    if (!set_manifest("sdmc:", &m) || m.count == 0) {
        snprintf(err, err_size, "live set unreadable or empty");
        return false;
    }
    char missing[128];
    if (!manifest_has_required(&m, missing, sizeof(missing)))
        log_line("snapshot: WARNING live set missing %s (saving anyway)",
                 missing);
    unsigned long long need = manifest_total_size(&m);
    unsigned long long free_bytes = 0;
    if (free_space_bytes(&free_bytes) && free_bytes < need + 16ull * 1048576) {
        snprintf(err, err_size,
                 "not enough free space: need %.1f MB, free %.1f MB",
                 need / 1048576.0, free_bytes / 1048576.0);
        return false;
    }
    char ts[32], tmp_dir[512];
    timestamp_str(ts, sizeof(ts));
    snprintf(tmp_dir, sizeof(tmp_dir), "%s/.tmp-snap-%s", BASE_DIR, ts);
    mkdirs(tmp_dir);
    log_line("snapshot: live -> %s (%d files, %.1f MB)", tmp_dir, m.count,
             need / 1048576.0);
    if (!copy_set("sdmc:", tmp_dir, &m, progress, user, err, err_size)) {
        delete_tree_own_temp(tmp_dir);
        return false;
    }
    // Verify the copy against the live manifest before installing.
    static Manifest check;
    gui_scanning_splash();
    if (!set_manifest(tmp_dir, &check) || !manifest_equal(&m, &check)) {
        snprintf(err, err_size, "snapshot verification failed");
        log_line("snapshot: verification failed, discarding %s", tmp_dir);
        delete_tree_own_temp(tmp_dir);
        return false;
    }
    ProfileMeta meta;
    profile_meta_init(&meta);
    snprintf(meta.name, sizeof(meta.name), "%s", name);
    snprintf(meta.id, sizeof(meta.id), "%s", id);
    snprintf(meta.base, sizeof(meta.base), "snapshot of live set");
    datetime_str(meta.created, sizeof(meta.created));
    snprintf(meta.source, sizeof(meta.source), "snapshot");
    meta.manifest = m;
    if (!profile_write_meta(tmp_dir, &meta)) {
        snprintf(err, err_size, "could not write profile.txt");
        delete_tree_own_temp(tmp_dir);
        return false;
    }
    if (!profile_install_tmp(tmp_dir, id, err, err_size)) {
        delete_tree_own_temp(tmp_dir);
        return false;
    }
    log_line("snapshot complete: profiles/%s", id);
    return true;
}

// ------------------------------------------------------------ switching

// Execute a swap plan; on failure undo completed steps in reverse.
// Returns true only if every step succeeded.
static bool swap_plan_execute(const SwapPlan* plan, char* err,
                              size_t err_size) {
    int done = 0;
    for (int i = 0; i < plan->count; i++) {
        const SwapStep* s = &plan->steps[i];
        log_line("swap step %d/%d: %s (%s -> %s)", i + 1, plan->count,
                 s->label, s->from, s->to);
        if (path_exists(s->to)) {
            snprintf(err, err_size, "swap target already exists: %s", s->to);
            log_line("swap: %s", err);
            break;
        }
        if (rename(s->from, s->to) != 0) {
            snprintf(err, err_size, "rename failed: %s -> %s (%s)", s->from,
                     s->to, strerror(errno));
            log_line("swap: %s", err);
            break;
        }
        done++;
    }
    if (done == plan->count)
        return true;
    // Roll back.
    log_line("swap: rolling back %d step(s)", done);
    for (int i = done - 1; i >= 0; i--) {
        const SwapStep* s = &plan->steps[i];
        if (rename(s->to, s->from) != 0)
            log_line("swap: ROLLBACK FAILED %s -> %s (%s); manual recovery "
                     "needed (see README)",
                     s->to, s->from, strerror(errno));
        else
            log_line("swap: rolled back %s", s->label);
    }
    return false;
}

// Switch the live set to a stored profile. Caller has already
// enforced snapshot protection; this re-checks it anyway.
static bool switch_to_profile(const Profile* p_in, CopyProgressFn progress,
                              void* user, char* err, size_t err_size) {
    // Copy first: rescan_all() rewrites g_profiles, which p_in may
    // point into. Static storage: a Profile carries a full manifest.
    static Profile prof_copy;
    prof_copy = *p_in;
    const Profile* p = &prof_copy;
    rescan_all();
    if (g_current_match < 0) {
        snprintf(err, err_size,
                 "refused: current set matches no saved profile");
        log_line("switch: %s", err);
        return false;
    }
    if (!p->switchable) {
        snprintf(err, err_size, "refused: profile missing %s", p->missing);
        log_line("switch: %s", err);
        return false;
    }
    unsigned long long need = manifest_total_size(&p->meta.manifest);
    unsigned long long free_bytes = 0;
    if (!free_space_bytes(&free_bytes)) {
        snprintf(err, err_size, "refused: free-space check failed");
        return false;
    }
    if (free_bytes < need + 16ull * 1048576) {
        snprintf(err, err_size,
                 "refused: not enough free space (need %.1f MB staged, "
                 "free %.1f MB)",
                 need / 1048576.0, free_bytes / 1048576.0);
        log_line("switch: %s", err);
        return false;
    }
    // Stage + verify.
    char ts[32], stage_dir[512];
    timestamp_str(ts, sizeof(ts));
    snprintf(stage_dir, sizeof(stage_dir), "%s/.stage-%s", BASE_DIR, ts);
    mkdirs(stage_dir);
    log_line("switch: staging profile %s -> %s", p->id, stage_dir);
    if (!copy_set(p->dir, stage_dir, &p->meta.manifest, progress, user, err,
                  err_size)) {
        delete_tree_own_temp(stage_dir);
        return false;
    }
    static Manifest staged;
    if (!set_manifest(stage_dir, &staged) ||
        !manifest_equal(&p->meta.manifest, &staged)) {
        snprintf(err, err_size, "staged verification failed; not switching");
        log_line("switch: %s", err);
        delete_tree_own_temp(stage_dir);
        return false;
    }
    // Rename-swap.
    char prev_kaihen[512], prev_hbmenu[512], stage_kaihen[512],
        stage_hbmenu[512];
    snprintf(prev_kaihen, sizeof(prev_kaihen), "sdmc:/kaihen.prev-%s", ts);
    snprintf(prev_hbmenu, sizeof(prev_hbmenu), "sdmc:/hbmenu.prev-%s.nro",
             ts);
    snprintf(stage_kaihen, sizeof(stage_kaihen), "%s/kaihen", stage_dir);
    snprintf(stage_hbmenu, sizeof(stage_hbmenu), "%s/hbmenu.nro", stage_dir);
    bool stage_has_hbmenu =
        manifest_find(&p->meta.manifest, "hbmenu.nro") != NULL;
    SwapPlan plan;
    if (!swap_plan_build(&plan, LIVE_KAIHEN, prev_kaihen, stage_kaihen,
                         path_is_dir(LIVE_KAIHEN), LIVE_HBMENU, prev_hbmenu,
                         stage_hbmenu, path_exists(LIVE_HBMENU),
                         stage_has_hbmenu)) {
        snprintf(err, err_size, "could not build swap plan");
        delete_tree_own_temp(stage_dir);
        return false;
    }
    if (!swap_plan_execute(&plan, err, err_size)) {
        delete_tree_own_temp(stage_dir);
        return false;
    }
    // Post-swap verification of the live set.
    static Manifest live;
    bool live_ok = set_manifest("sdmc:", &live);
    bool matches = live_ok && manifest_equal(&p->meta.manifest, &live);
    if (!stage_has_hbmenu) {
        // hbmenu was kept from the previous set; compare kaihen part
        // only by checking every profile file is present identically.
        matches = live_ok;
        for (int i = 0; matches && i < p->meta.manifest.count; i++) {
            const ManifestEntry* want = &p->meta.manifest.entries[i];
            const ManifestEntry* got = manifest_find(&live, want->path);
            if (!got || got->size != want->size || got->hash != want->hash)
                matches = false;
        }
    }
    delete_tree_own_temp(stage_dir); // now only empty dirs remain
    if (!matches) {
        snprintf(err, err_size,
                 "post-switch verification FAILED. Previous set kept at "
                 "%s; restore it from the prev screen or on PC.",
                 prev_kaihen);
        log_line("switch: %s", err);
        return false;
    }
    log_line("switch complete: now %s; previous kept at %s", p->id,
             prev_kaihen);
    return true;
}

// ---------------------------------------------------------- prev backups

#define MAX_PREV 32
typedef struct {
    char kaihen_dir[512]; // sdmc:/kaihen.prev-<ts>
    char hbmenu_file[512]; // sdmc:/hbmenu.prev-<ts>.nro or ""
    char stamp[64];
} PrevBackup;

static int prev_scan(PrevBackup* out, int max_out) {
    int count = 0;
    DIR* d = opendir("sdmc:/");
    if (!d)
        return 0;
    struct dirent* e;
    while ((e = readdir(d)) != NULL && count < max_out) {
        if (strncmp(e->d_name, "kaihen.prev-", 12) != 0)
            continue;
        char full[512];
        snprintf(full, sizeof(full), "sdmc:/%s", e->d_name);
        if (!path_is_dir(full))
            continue;
        PrevBackup* b = &out[count];
        memset(b, 0, sizeof(*b));
        snprintf(b->kaihen_dir, sizeof(b->kaihen_dir), "%s", full);
        snprintf(b->stamp, sizeof(b->stamp), "%s", e->d_name + 12);
        snprintf(b->hbmenu_file, sizeof(b->hbmenu_file),
                 "sdmc:/hbmenu.prev-%s.nro", b->stamp);
        if (!path_exists(b->hbmenu_file))
            b->hbmenu_file[0] = '\0';
        count++;
    }
    closedir(d);
    // Newest first (stamp sorts lexicographically).
    for (int i = 0; i < count; i++)
        for (int j = i + 1; j < count; j++)
            if (strcmp(out[j].stamp, out[i].stamp) > 0) {
                PrevBackup tmp = out[i];
                out[i] = out[j];
                out[j] = tmp;
            }
    return count;
}

// Restore a prev backup by rename-swap (current becomes new prev).
static bool restore_prev(const PrevBackup* b, char* err, size_t err_size) {
    rescan_all();
    if (g_current_match < 0) {
        snprintf(err, err_size,
                 "refused: current set matches no saved profile");
        log_line("restore prev: %s", err);
        return false;
    }
    // The prev set must look like a kaihen tree.
    char check[560];
    snprintf(check, sizeof(check), "%s/bin/hen/main", b->kaihen_dir);
    if (!path_exists(check)) {
        snprintf(err, err_size, "prev backup missing bin/hen/main");
        return false;
    }
    char ts[32], new_prev_kaihen[512], new_prev_hbmenu[512];
    timestamp_str(ts, sizeof(ts));
    snprintf(new_prev_kaihen, sizeof(new_prev_kaihen),
             "sdmc:/kaihen.prev-%s", ts);
    snprintf(new_prev_hbmenu, sizeof(new_prev_hbmenu),
             "sdmc:/hbmenu.prev-%s.nro", ts);
    SwapPlan plan;
    if (!swap_plan_build(&plan, LIVE_KAIHEN, new_prev_kaihen, b->kaihen_dir,
                         path_is_dir(LIVE_KAIHEN), LIVE_HBMENU,
                         new_prev_hbmenu, b->hbmenu_file,
                         path_exists(LIVE_HBMENU), b->hbmenu_file[0] != 0)) {
        snprintf(err, err_size, "could not build swap plan");
        return false;
    }
    if (!swap_plan_execute(&plan, err, err_size))
        return false;
    log_line("restore prev complete: %s live; previous kept at %s",
             b->kaihen_dir, new_prev_kaihen);
    return true;
}


// ------------------------------------------------- deletion + cap
// Issue #4: delete stored profiles / old prev backups from inside
// the tool, plus an optional retention cap for old copies.
// Protections: the profile matching the live set and the newest
// prev backup can never be deleted (manual or cap). Deletion is
// recursive only under profiles/ or kaihen.prev-<stamp>.

static bool profile_delete(const Profile* p, char* err, size_t err_size) {
    if (!profile_delete_id_ok(p->id)) {
        snprintf(err, err_size, "refused: bad profile id %s", p->id);
        return false;
    }
    char dir[512];
    snprintf(dir, sizeof(dir), "%s/%s", PROFILES_DIR, p->id);
    if (strcmp(dir, p->dir) != 0 || !path_is_dir(dir)) {
        snprintf(err, err_size, "refused: unexpected profile path %s",
                 p->dir);
        return false;
    }
    log_line("delete profile: %s (%s)", p->id, dir);
    if (!delete_tree_scoped(dir, PROFILES_DIR "/") || path_exists(dir)) {
        snprintf(err, err_size, "delete failed (partial?): %s", dir);
        log_line("delete profile FAILED: %s", dir);
        return false;
    }
    log_line("delete profile complete: %s", p->id);
    return true;
}

static bool prev_delete(const PrevBackup* b, char* err, size_t err_size) {
    if (!prev_stamp_ok(b->stamp)) {
        snprintf(err, err_size, "refused: bad prev stamp %s", b->stamp);
        return false;
    }
    char dir[512], hbmenu[512];
    snprintf(dir, sizeof(dir), "sdmc:/kaihen.prev-%s", b->stamp);
    snprintf(hbmenu, sizeof(hbmenu), "sdmc:/hbmenu.prev-%s.nro",
             b->stamp);
    if (strcmp(dir, b->kaihen_dir) != 0 || !path_is_dir(dir)) {
        snprintf(err, err_size, "refused: unexpected prev path %s",
                 b->kaihen_dir);
        return false;
    }
    log_line("delete prev backup: %s", dir);
    bool ok = delete_tree_scoped(dir, "sdmc:/kaihen.prev-");
    if (path_exists(hbmenu) && unlink(hbmenu) != 0)
        ok = false;
    if (!ok || path_exists(dir)) {
        snprintf(err, err_size, "delete failed (partial?): %s", dir);
        log_line("delete prev FAILED: %s", dir);
        return false;
    }
    log_line("delete prev complete: %s", b->stamp);
    return true;
}

// Family of a prev backup, for the per-family cap. Cheap and
// exact where possible: hash only bin/hen/main and match it
// against saved profiles' manifest entries (a fork's hen/main
// differs from the official one). nupvfs presence means okaihen;
// anything unmatched is "other" and gets its own cap bucket.
static HenFamily prev_family(const PrevBackup* b) {
    char hen_path[560];
    snprintf(hen_path, sizeof(hen_path), "%s/bin/hen/main",
             b->kaihen_dir);
    uint64_t hash;
    unsigned long long size;
    if (hash_file(hen_path, &hash, &size)) {
        for (int i = 0; i < g_profile_count; i++) {
            const ManifestEntry* e = manifest_find(
                &g_profiles[i].meta.manifest, "kaihen/bin/hen/main");
            if (e && e->hash == hash && e->size == size)
                return g_profiles[i].family;
        }
    }
    char plugin[560];
    snprintf(plugin, sizeof(plugin), "%s/plugins/nupvfs.nso",
             b->kaihen_dir);
    if (path_exists(plugin))
        return FAMILY_OKAIHEN;
    snprintf(plugin, sizeof(plugin), "%s/plugins/nupvfs/nupvfs.nso",
             b->kaihen_dir);
    if (path_exists(plugin))
        return FAMILY_OKAIHEN;
    return FAMILY_OTHER;
}

// Collect cap candidates from the current scan: prev backups
// (newest protected) and moved-aside profiles (live-matching
// protected). Fills items plus parallel indices: for prev items
// the index into prevs[], for old profiles into g_profiles[].
// Returns the item count. Caller must have rescanned recently.
#define CAP_MAX_ITEMS (MAX_PROFILES + MAX_PREV)
static int cap_collect(CapItem* items, int* index_out,
                       PrevBackup* prevs, int* prev_count_out) {
    int n = 0;
    int prev_count = prev_scan(prevs, MAX_PREV);
    *prev_count_out = prev_count;
    for (int i = 0; i < prev_count && n < CAP_MAX_ITEMS; i++) {
        items[n].kind = CAP_KIND_PREV;
        items[n].family = prev_family(&prevs[i]);
        snprintf(items[n].stamp, sizeof(items[n].stamp), "%s",
                 prevs[i].stamp);
        items[n].protected_ = (i == 0); // newest prev: rollback path
        index_out[n] = i;
        n++;
    }
    for (int i = 0; i < g_profile_count && n < CAP_MAX_ITEMS; i++) {
        char stamp[32];
        if (!profile_is_old_copy(g_profiles[i].id, stamp, sizeof(stamp)))
            continue;
        items[n].kind = CAP_KIND_OLD_PROFILE;
        items[n].family = g_profiles[i].family;
        snprintf(items[n].stamp, sizeof(items[n].stamp), "%s", stamp);
        items[n].protected_ = (i == g_current_match);
        index_out[n] = i;
        n++;
    }
    return n;
}

// How many old copies a cap would delete right now (dry run).
static int cap_prune_count(int cap) {
    if (cap <= 0)
        return 0;
    static CapItem items[CAP_MAX_ITEMS];
    static int index_out[CAP_MAX_ITEMS];
    static PrevBackup prevs[MAX_PREV];
    static bool flags[CAP_MAX_ITEMS];
    int prev_count = 0;
    int n = cap_collect(items, index_out, prevs, &prev_count);
    return cap_prune_select(items, n, cap, flags);
}

// Apply the configured cap. Assumes a fresh rescan; returns how
// many copies were deleted. Caller rescans again when > 0.
static int cap_prune_run(const char* why) {
    if (g_snapshot_cap <= 0)
        return 0;
    static CapItem items[CAP_MAX_ITEMS];
    static int index_out[CAP_MAX_ITEMS];
    static PrevBackup prevs[MAX_PREV];
    static bool flags[CAP_MAX_ITEMS];
    int prev_count = 0;
    int n = cap_collect(items, index_out, prevs, &prev_count);
    int want = cap_prune_select(items, n, g_snapshot_cap, flags);
    if (want == 0)
        return 0;
    log_line("cap prune (%s): cap=%d, deleting %d old cop%s", why,
             g_snapshot_cap, want, want == 1 ? "y" : "ies");
    int deleted = 0;
    char err[512];
    // Copy targets first: deleting does not rescan, but keep the
    // data stable regardless of later edits to this function.
    static Profile prof_copies[MAX_PROFILES];
    static PrevBackup prev_copies[MAX_PREV];
    int prof_n = 0, prev_n = 0;
    for (int i = 0; i < n; i++) {
        if (!flags[i])
            continue;
        if (items[i].kind == CAP_KIND_PREV)
            prev_copies[prev_n++] = prevs[index_out[i]];
        else
            prof_copies[prof_n++] = g_profiles[index_out[i]];
    }
    for (int i = 0; i < prev_n; i++)
        if (prev_delete(&prev_copies[i], err, sizeof(err)))
            deleted++;
        else
            log_line("cap prune: %s", err);
    for (int i = 0; i < prof_n; i++)
        if (profile_delete(&prof_copies[i], err, sizeof(err)))
            deleted++;
        else
            log_line("cap prune: %s", err);
    return deleted;
}

// --------------------------------------------------------------- plugins

#define MAX_PLUGINS 64
typedef struct {
    char name[128];
    PluginLayout layout;
    bool enabled;
    char rel[MANIFEST_PATH_MAX]; // path under kaihen/ (file or folder)
} PluginInfo;

// List plugins under <kaihen_dir>/plugins and plugins-disabled.
// kaihen_dir is e.g. "sdmc:/kaihen" or "<profile>/kaihen".
static int plugins_scan(const char* kaihen_dir, PluginInfo* out, int max_out) {
    int count = 0;
    static const struct {
        const char* sub;
        bool enabled;
    } roots[] = {{"plugins", true}, {"plugins-disabled", false}};
    for (size_t r = 0; r < sizeof(roots) / sizeof(roots[0]); r++) {
        char dir[512];
        snprintf(dir, sizeof(dir), "%s/%s", kaihen_dir, roots[r].sub);
        DIR* d = opendir(dir);
        if (!d)
            continue;
        struct dirent* e;
        while ((e = readdir(d)) != NULL && count < max_out) {
            if (e->d_name[0] == '.')
                continue;
            char full[512];
            snprintf(full, sizeof(full), "%s/%s", dir, e->d_name);
            bool is_dir = path_is_dir(full);
            char inner[256] = "";
            const char* inner_ptr = NULL;
            if (is_dir) {
                // Look for <dirname>.nso inside.
                DIR* sub = opendir(full);
                if (sub) {
                    struct dirent* se;
                    while ((se = readdir(sub)) != NULL) {
                        size_t len = strlen(se->d_name);
                        if (len > 4 &&
                            strcmp(se->d_name + len - 4, ".nso") == 0) {
                            snprintf(inner, sizeof(inner), "%s", se->d_name);
                            inner_ptr = inner;
                            break;
                        }
                    }
                    closedir(sub);
                }
            }
            PluginInfo* pi = &out[count];
            memset(pi, 0, sizeof(*pi));
            pi->layout = plugin_classify(e->d_name, is_dir, inner_ptr,
                                         pi->name, sizeof(pi->name));
            pi->enabled = roots[r].enabled;
            snprintf(pi->rel, sizeof(pi->rel), "%s/%s", roots[r].sub,
                     e->d_name);
            count++;
        }
        closedir(d);
    }
    // Enabled first, then by name.
    for (int i = 0; i < count; i++)
        for (int j = i + 1; j < count; j++) {
            bool swap = false;
            if (out[j].enabled != out[i].enabled)
                swap = out[j].enabled;
            else if (strcmp(out[j].name, out[i].name) < 0)
                swap = true;
            if (swap) {
                PluginInfo tmp = out[i];
                out[i] = out[j];
                out[j] = tmp;
            }
        }
    return count;
}

// Toggle one plugin in the live set by moving it between
// kaihen/plugins and kaihen/plugins-disabled, layout preserved.
static bool plugin_toggle(const PluginInfo* pi, char* err, size_t err_size) {
    if (pi->layout == PLUGIN_OTHER) {
        snprintf(err, err_size, "unknown layout; not toggling %s", pi->name);
        return false;
    }
    const char* leaf = strrchr(pi->rel, '/');
    leaf = leaf ? leaf + 1 : pi->rel;
    char src[512], dest[512];
    snprintf(src, sizeof(src), "%s/%s", LIVE_KAIHEN, pi->rel);
    snprintf(dest, sizeof(dest), "%s/%s/%s", LIVE_KAIHEN,
             pi->enabled ? "plugins-disabled" : "plugins", leaf);
    if (!path_exists(src)) {
        snprintf(err, err_size, "plugin vanished: %s", src);
        return false;
    }
    if (path_exists(dest)) {
        snprintf(err, err_size, "destination already exists: %s", dest);
        log_line("plugin toggle refused: %s", err);
        return false;
    }
    if (!mkdirs_for_file(dest)) {
        snprintf(err, err_size, "could not create folder for %s", dest);
        return false;
    }
    if (rename(src, dest) != 0) {
        snprintf(err, err_size, "rename failed: %s -> %s (%s)", src, dest,
                 strerror(errno));
        return false;
    }
    log_line("plugin %s: %s -> %s", pi->name, src, dest);
    return true;
}

// -------------------------------------------------------------- download

static bool g_net_ready = false;
static bool net_init(char* err, size_t err_size) {
    if (g_net_ready)
        return true;
    Result rc = socketInitializeDefault();
    if (R_FAILED(rc)) {
        snprintf(err, err_size, "socketInitialize failed (0x%x). Wi-Fi?", rc);
        return false;
    }
    rc = sslInitialize(1);
    if (R_FAILED(rc)) {
        snprintf(err, err_size, "sslInitialize failed (0x%x).", rc);
        socketExit();
        return false;
    }
    g_net_ready = true;
    log_line("network initialized (download screen)");
    return true;
}

typedef struct {
    const char* profile_id;
    const char* display_name;
    const char* base_repo;    // full-set zip repo
    const char* overlay_repo; // NULL for official
    ZipKind overlay_kind;
    const char* base_pin; // pinned base release tag, NULL = latest
    HenFamily family;     // color-coding in the download list
    // Fetched latest info:
    bool fetched;
    char base_tag[96];
    char base_date[32];
    char overlay_tag[96];
    char overlay_date[32];
    ReleaseAsset base_asset;
    ReleaseAsset overlay_asset;
    char fetch_err[256];
} HenSource;

// Download profile ids carry a -dl suffix, distinct from the
// snapshot slots {okaihen, official, nx2flow}, so downloading can
// never move aside / replace a snapshot (e.g. the golden okaihen).
// The official date-based line and 1.0.0 are separate entries,
// each pinned to its tag: 1.0.0 changed the asset naming
// (kaihen_1_0_0.zip) and, per its release notes, most autoloaders
// (including Civ VII) may need updates to load it, so it must
// never silently replace the known-good official-dl profile.
// okaihen's base is likewise pinned to the date-based official
// release it was built against, not 1.0.0.
static HenSource g_sources[] = {
    {"official-dl", "Official kaiHEN 20261201.1 (download)",
     "ouncebrew/kaihen", NULL, ZIP_KIND_BASE, "20261201.1",
     FAMILY_OFFICIAL},
    {"official100-dl", "Official kaiHEN 1.0.0 (download)",
     "ouncebrew/kaihen", NULL, ZIP_KIND_BASE, "1.0.0", FAMILY_OFFICIAL},
    {"seanheuc-dl", "SeanHeuc kaiHEN fork (download)", "SeanHeuc/kaihen",
     NULL, ZIP_KIND_BASE, NULL, FAMILY_SEANHEUC},
    {"okaihen-dl", "okaihen (download)", "ouncebrew/kaihen",
     "Doofenshmirtz-Homebrew-Incorporated/okaihen", ZIP_KIND_OKAIHEN,
     "20261201.1", FAMILY_OKAIHEN},
    {"nx2flow-dl", "nx2-flow modified HEN (download)", "SeanHeuc/kaihen",
     "Olmectron/nx2-flow", ZIP_KIND_FORK, NULL, FAMILY_NX2FLOW},
};
#define SOURCE_COUNT ((int)(sizeof(g_sources) / sizeof(g_sources[0])))

// Fetch one release for a repo (releases/latest, or the pinned
// tag via releases/tags/<tag>) and pick the asset for kind.
static bool fetch_release(const char* repo, ZipKind kind,
                          const char* pin_tag, char* tag,
                          size_t tag_size, char* date, size_t date_size,
                          ReleaseAsset* asset_out, char* err,
                          size_t err_size) {
    char url[256];
    if (pin_tag)
        snprintf(url, sizeof(url),
                 "https://api.github.com/repos/%s/releases/tags/%s", repo,
                 pin_tag);
    else
        snprintf(url, sizeof(url),
                 "https://api.github.com/repos/%s/releases/latest", repo);
    MemSink mem = {0};
    mem.max = MAX_API_SIZE;
    int status = 0;
    long long r = https_get_ex(url, "application/vnd.github+json", NULL, NULL,
                               0, &mem, NULL, NULL, &status, err, err_size);
    if (r < 0 || !mem.buf) {
        free(mem.buf);
        return false;
    }
    bool ok = json_string_field(mem.buf, "tag_name", tag, tag_size);
    json_string_field(mem.buf, "published_at", date, date_size);
    if (date_size > 10 && strlen(date) > 10)
        date[10] = '\0'; // keep YYYY-MM-DD
    static ReleaseAsset assets[32];
    int n = json_release_assets(mem.buf, assets, 32);
    if (ok && pin_tag && strcmp(tag, pin_tag) != 0)
        ok = false; // pinned fetch must return exactly that release
    const ReleaseAsset* picked = ok ? pick_asset(kind, tag, assets, n) : NULL;
    if (!picked) {
        snprintf(err, err_size,
                 "%s: no matching asset in release %s (%d assets)", repo,
                 tag, n);
        log_line("download: %s", err);
        free(mem.buf);
        return false;
    }
    *asset_out = *picked;
    log_line("download: %s release=%s asset=%s (%llu bytes)", repo, tag,
             picked->name, picked->size);
    free(mem.buf);
    return true;
}

static bool source_fetch(HenSource* s) {
    char err[256] = "";
    if (!net_init(err, sizeof(err))) {
        snprintf(s->fetch_err, sizeof(s->fetch_err), "%s", err);
        return false;
    }
    if (!fetch_release(s->base_repo, ZIP_KIND_BASE, s->base_pin,
                       s->base_tag,
                      sizeof(s->base_tag), s->base_date,
                      sizeof(s->base_date), &s->base_asset, err,
                      sizeof(err))) {
        snprintf(s->fetch_err, sizeof(s->fetch_err), "%s", err);
        return false;
    }
    if (s->overlay_repo &&
        !fetch_release(s->overlay_repo, s->overlay_kind, NULL,
                       s->overlay_tag,
                      sizeof(s->overlay_tag), s->overlay_date,
                      sizeof(s->overlay_date), &s->overlay_asset, err,
                      sizeof(err))) {
        snprintf(s->fetch_err, sizeof(s->fetch_err), "%s", err);
        return false;
    }
    s->fetched = true;
    s->fetch_err[0] = '\0';
    return true;
}

// Extract zip entries of the given kind into dest_root (profile temp
// dir). Unsafe entry paths abort. Unmapped entries are skipped and
// counted. Each extracted file is size-checked against the zip.
static bool extract_zip_kind(const char* zip_path, ZipKind kind,
                             const char* dest_root, int* extracted,
                             int* skipped, char* err, size_t err_size) {
    unzFile zip = unzOpen(zip_path);
    if (!zip) {
        snprintf(err, err_size, "could not open zip %s", zip_path);
        return false;
    }
    *extracted = 0;
    *skipped = 0;
    int rc = unzGoToFirstFile(zip);
    while (rc == UNZ_OK) {
        char name[512];
        unz_file_info info;
        if (unzGetCurrentFileInfo(zip, &info, name, sizeof(name), NULL, 0,
                                  NULL, 0) != UNZ_OK) {
            snprintf(err, err_size, "zip entry info failed");
            unzClose(zip);
            return false;
        }
        if (!zip_entry_safe(name)) {
            snprintf(err, err_size, "unsafe zip entry refused: %s", name);
            log_line("extract: %s", err);
            unzClose(zip);
            return false;
        }
        char dest_rel[MANIFEST_PATH_MAX];
        if (!zip_entry_dest(kind, name, dest_rel, sizeof(dest_rel))) {
            (*skipped)++;
            rc = unzGoToNextFile(zip);
            continue;
        }
        char dest[512];
        snprintf(dest, sizeof(dest), "%s/%s", dest_root, dest_rel);
        if (!mkdirs_for_file(dest) || unzOpenCurrentFile(zip) != UNZ_OK) {
            snprintf(err, err_size, "could not extract %s", name);
            unzClose(zip);
            return false;
        }
        char tmp[560];
        snprintf(tmp, sizeof(tmp), "%s.hstmp", dest);
        FILE* out = fopen(tmp, "wb");
        if (!out) {
            snprintf(err, err_size, "could not create %s", tmp);
            unzCloseCurrentFile(zip);
            unzClose(zip);
            return false;
        }
        static unsigned char buf[IO_BUF_SIZE];
        unsigned long long total = 0;
        bool ok = true;
        int n;
        while ((n = unzReadCurrentFile(zip, buf, sizeof(buf))) > 0) {
            if (fwrite(buf, 1, (size_t)n, out) != (size_t)n) {
                ok = false;
                break;
            }
            total += (unsigned long long)n;
        }
        if (n < 0)
            ok = false;
        if (fclose(out) != 0)
            ok = false;
        unzCloseCurrentFile(zip);
        if (!ok || total != info.uncompressed_size) {
            snprintf(err, err_size,
                     "extract size mismatch: %s (%llu/%lu)", name, total,
                     info.uncompressed_size);
            log_line("extract: %s", err);
            unlink(tmp);
            unzClose(zip);
            return false;
        }
        unlink(dest);
        if (rename(tmp, dest) != 0) {
            snprintf(err, err_size, "rename failed for %s", dest);
            unlink(tmp);
            unzClose(zip);
            return false;
        }
        log_line("extract: %s -> %s (%llu bytes)", name, dest_rel, total);
        (*extracted)++;
        rc = unzGoToNextFile(zip);
    }
    unzClose(zip);
    return true;
}

typedef struct {
    const char* label;
    unsigned long long base_done;
} DlProgressCtx;

// Download one asset zip to a temp file with progress.
static bool download_asset(const ReleaseAsset* asset, const char* dest_path,
                           ProgressFn progress, void* user, char* err,
                           size_t err_size) {
    if (asset->size == 0 || asset->size > MAX_DOWNLOAD_SIZE) {
        snprintf(err, err_size, "asset size out of range: %llu", asset->size);
        return false;
    }
    unsigned long long free_bytes = 0;
    if (free_space_bytes(&free_bytes) &&
        free_bytes < asset->size * 2 + 64ull * 1048576) {
        snprintf(err, err_size, "not enough free space for download");
        return false;
    }
    long long r = https_get_ex(asset->url, NULL, dest_path, NULL, 0, NULL,
                               progress, user, NULL, err, err_size);
    if (r < 0)
        return false;
    if ((unsigned long long)r != asset->size) {
        snprintf(err, err_size, "download size mismatch: %lld/%llu", r,
                 asset->size);
        unlink(dest_path);
        return false;
    }
    log_line("downloaded %s (%lld bytes)", asset->name, r);
    return true;
}

// Full download -> profile install for one source. Never touches
// the live set. progress is called with byte counts for the GUI.
static bool download_source_profile(HenSource* s, ProgressFn progress,
                                    void* user, char* err, size_t err_size) {
    if (!s->fetched && !source_fetch(s)) {
        snprintf(err, err_size, "%s", s->fetch_err);
        return false;
    }
    char ts[32], tmp_dir[512], zip_base[512], zip_overlay[512];
    timestamp_str(ts, sizeof(ts));
    snprintf(tmp_dir, sizeof(tmp_dir), "%s/.tmp-dl-%s", BASE_DIR, ts);
    snprintf(zip_base, sizeof(zip_base), "%s/.dl-base-%s.zip", BASE_DIR, ts);
    snprintf(zip_overlay, sizeof(zip_overlay), "%s/.dl-overlay-%s.zip",
             BASE_DIR, ts);
    mkdirs(tmp_dir);
    bool ok = false;
    int extracted = 0, skipped = 0;
    if (!download_asset(&s->base_asset, zip_base, progress, user, err,
                        err_size))
        goto done;
    if (!extract_zip_kind(zip_base, ZIP_KIND_BASE, tmp_dir, &extracted,
                          &skipped, err, err_size))
        goto done;
    log_line("base extracted: %d files, %d skipped", extracted, skipped);
    if (s->overlay_repo) {
        if (!download_asset(&s->overlay_asset, zip_overlay, progress, user,
                            err, err_size))
            goto done;
        if (!extract_zip_kind(zip_overlay, s->overlay_kind, tmp_dir,
                              &extracted, &skipped, err, err_size))
            goto done;
        log_line("overlay extracted: %d files, %d skipped", extracted,
                 skipped);
    }
    {
        static Manifest m;
        if (!set_manifest(tmp_dir, &m)) {
            snprintf(err, err_size, "downloaded set unreadable");
            goto done;
        }
        char missing[128];
        if (!manifest_has_required(&m, missing, sizeof(missing))) {
            snprintf(err, err_size,
                     "downloaded set missing required file: %s", missing);
            log_line("download: %s", err);
            goto done;
        }
        if (!manifest_find(&m, "hbmenu.nro")) {
            snprintf(err, err_size, "downloaded set missing hbmenu.nro");
            goto done;
        }
        ProfileMeta meta;
        profile_meta_init(&meta);
        snprintf(meta.name, sizeof(meta.name), "%s", s->display_name);
        snprintf(meta.id, sizeof(meta.id), "%s", s->profile_id);
        if (s->overlay_repo)
            snprintf(meta.base, sizeof(meta.base), "%s %s + %s %s",
                     s->base_repo, s->base_tag, s->overlay_repo,
                     s->overlay_tag);
        else
            snprintf(meta.base, sizeof(meta.base), "%s %s", s->base_repo,
                     s->base_tag);
        datetime_str(meta.created, sizeof(meta.created));
        snprintf(meta.source, sizeof(meta.source), "download:github.com/%s",
                 s->overlay_repo ? s->overlay_repo : s->base_repo);
        meta.manifest = m;
        if (!profile_write_meta(tmp_dir, &meta)) {
            snprintf(err, err_size, "could not write profile.txt");
            goto done;
        }
        if (!profile_install_tmp(tmp_dir, s->profile_id, err, err_size))
            goto done;
        ok = true;
        log_line("download profile complete: profiles/%s (%s)", s->profile_id,
                 meta.base);
    }
done:
    unlink(zip_base);
    unlink(zip_overlay);
    if (!ok)
        delete_tree_own_temp(tmp_dir);
    return ok;
}

// ------------------------------------------------------- plugin download
//
// Catalog verified 2026-12-18 (GitHub releases + zip listings):
//  - NerdsMcGee/kaihen-ftpd-plugin v1.1.1 asset
//    kaihen-ftpd-plugin-v1.1.1.zip: kaihen/plugins/ftpd.nso
//  - WeWaffles/ouncerpc v0.4.1 asset ouncerpc-v0.4.1.zip:
//    "SD Card/kaihen/plugins/ouncerpc.nso" (+ PC companion, skipped)
//  - WeWaffles/kai-menu-music v1.2.0 asset kai-menu-music-v1.2.0.zip:
//    kaihen/plugins/kai-menu-music.nso (+ selector .nro, skipped)
//  - seedswap-sig: no standalone asset (SeedSwap v1.11.0 release is
//    seedswap.nro only; the app places the plugin itself) -> manual
//  - nupvfs: no standalone asset or source tree -> unavailable
//  - Ultrahand/libinject: built into okaihen, no standalone plugin
// Downloads install into a chosen stored profile by default; the
// live set is an explicit target and then needs a re-snapshot.

typedef enum {
    PLUGIN_SRC_DOWNLOAD,
    PLUGIN_SRC_MANUAL,
    PLUGIN_SRC_UNAVAILABLE,
} PluginSrcKind;

typedef struct {
    const char* plugin_name;  // .nso base name, e.g. "ftpd"
    const char* display_name;
    int desc_id;
    PluginSrcKind kind;
    const char* repo;         // NULL unless downloadable
    const char* asset_prefix; // release zip name prefix
    bool fetched;
    char tag[96];
    char date[32];
    ReleaseAsset asset;
    char fetch_err[256];
} PluginSource;

static PluginSource g_plugin_sources[] = {
    {"ftpd", "ftpd", STR_PLUGIN_DESC_FTPD, PLUGIN_SRC_DOWNLOAD,
     "NerdsMcGee/kaihen-ftpd-plugin", "kaihen-ftpd-plugin-"},
    {"ouncerpc", "ouncerpc", STR_PLUGIN_DESC_OUNCERPC, PLUGIN_SRC_DOWNLOAD,
     "WeWaffles/ouncerpc", "ouncerpc-"},
    {"kai-menu-music", "kai-menu-music", STR_PLUGIN_DESC_MENUMUSIC,
     PLUGIN_SRC_DOWNLOAD, "WeWaffles/kai-menu-music", "kai-menu-music-"},
    {"seedswap-sig", "seedswap-sig", STR_PLUGIN_DESC_SEEDSWAP_SIG,
     PLUGIN_SRC_MANUAL, NULL, NULL},
    {"nupvfs", "nupvfs", STR_PLUGIN_DESC_NUPVFS, PLUGIN_SRC_UNAVAILABLE,
     NULL, NULL},
    {"ultrahand", "Ultrahand / libinject", STR_PLUGIN_DESC_ULTRAHAND,
     PLUGIN_SRC_UNAVAILABLE, NULL, NULL},
};
#define PLUGIN_SOURCE_COUNT \
    ((int)(sizeof(g_plugin_sources) / sizeof(g_plugin_sources[0])))

static bool plugin_source_fetch(PluginSource* s) {
    char err[256] = "";
    if (!net_init(err, sizeof(err))) {
        snprintf(s->fetch_err, sizeof(s->fetch_err), "%s", err);
        return false;
    }
    char url[256];
    snprintf(url, sizeof(url),
             "https://api.github.com/repos/%s/releases/latest", s->repo);
    MemSink mem = {0};
    mem.max = MAX_API_SIZE;
    int status = 0;
    long long r = https_get_ex(url, "application/vnd.github+json", NULL,
                               NULL, 0, &mem, NULL, NULL, &status, err,
                               sizeof(err));
    if (r < 0 || !mem.buf) {
        snprintf(s->fetch_err, sizeof(s->fetch_err), "%s", err);
        free(mem.buf);
        return false;
    }
    bool ok = json_string_field(mem.buf, "tag_name", s->tag, sizeof(s->tag));
    json_string_field(mem.buf, "published_at", s->date, sizeof(s->date));
    if (strlen(s->date) > 10)
        s->date[10] = '\0';
    static ReleaseAsset assets[32];
    int n = json_release_assets(mem.buf, assets, 32);
    const ReleaseAsset* picked =
        ok ? pick_plugin_asset(s->asset_prefix, assets, n) : NULL;
    if (!picked) {
        snprintf(s->fetch_err, sizeof(s->fetch_err),
                 "%s: no matching asset in latest release %s (%d assets)",
                 s->repo, s->tag, n);
        log_line("plugin download: %s", s->fetch_err);
        free(mem.buf);
        return false;
    }
    s->asset = *picked;
    s->fetched = true;
    s->fetch_err[0] = '\0';
    log_line("plugin download: %s latest=%s asset=%s (%llu bytes)",
             s->repo, s->tag, picked->name, picked->size);
    free(mem.buf);
    return true;
}

// Extract the single plugin .nso from a downloaded zip to dest_file.
// Validates entry safety, size and NSO magic before returning.
static bool extract_plugin_nso(const char* zip_path,
                               const char* plugin_name,
                               const char* dest_file, char* err,
                               size_t err_size) {
    unzFile zip = unzOpen(zip_path);
    if (!zip) {
        snprintf(err, err_size, "could not open zip %s", zip_path);
        return false;
    }
    bool found = false, ok = false;
    int rc = unzGoToFirstFile(zip);
    while (rc == UNZ_OK) {
        char name[512];
        unz_file_info info;
        if (unzGetCurrentFileInfo(zip, &info, name, sizeof(name), NULL, 0,
                                  NULL, 0) != UNZ_OK) {
            snprintf(err, err_size, "zip entry info failed");
            break;
        }
        if (!zip_entry_safe(name)) {
            snprintf(err, err_size, "unsafe zip entry refused: %s", name);
            log_line("plugin extract: %s", err);
            break;
        }
        if (plugin_zip_entry_match(name, plugin_name)) {
            found = true;
            if (info.uncompressed_size == 0 ||
                info.uncompressed_size > 64ul * 1048576) {
                snprintf(err, err_size, "plugin size out of range: %lu",
                         info.uncompressed_size);
                break;
            }
            if (unzOpenCurrentFile(zip) != UNZ_OK) {
                snprintf(err, err_size, "could not extract %s", name);
                break;
            }
            FILE* out = fopen(dest_file, "wb");
            if (!out) {
                snprintf(err, err_size, "could not create %s", dest_file);
                unzCloseCurrentFile(zip);
                break;
            }
            static unsigned char buf[IO_BUF_SIZE];
            unsigned long long total = 0;
            unsigned char head[4] = {0};
            bool wok = true;
            int n;
            while ((n = unzReadCurrentFile(zip, buf, sizeof(buf))) > 0) {
                if (total < 4) {
                    size_t take = 4 - (size_t)total;
                    if (take > (size_t)n)
                        take = (size_t)n;
                    memcpy(head + total, buf, take);
                }
                if (fwrite(buf, 1, (size_t)n, out) != (size_t)n) {
                    wok = false;
                    break;
                }
                total += (unsigned long long)n;
            }
            if (n < 0)
                wok = false;
            if (fclose(out) != 0)
                wok = false;
            unzCloseCurrentFile(zip);
            if (!wok || total != info.uncompressed_size) {
                snprintf(err, err_size,
                         "extract size mismatch: %s (%llu/%lu)", name,
                         total, info.uncompressed_size);
                unlink(dest_file);
                break;
            }
            if (!nso_magic_ok(head, 4)) {
                snprintf(err, err_size,
                         "%s is not an NSO (bad magic); refused", name);
                log_line("plugin extract: %s", err);
                unlink(dest_file);
                break;
            }
            uint64_t h;
            unsigned long long size;
            if (hash_file(dest_file, &h, &size))
                log_line("plugin extract: %s -> %s (%llu bytes, "
                         "fnv1a64 %016llx)",
                         name, dest_file, size, (unsigned long long)h);
            ok = true;
            break;
        }
        rc = unzGoToNextFile(zip);
    }
    unzClose(zip);
    if (!found && !err[0])
        snprintf(err, err_size, "no kaihen/plugins/%s.nso in zip",
                 plugin_name);
    return ok;
}

// Layout for a target set: folder form iff an existing plugin in
// that set already uses it.
static bool target_layout_folder(const char* kaihen_dir) {
    static PluginInfo plugins[MAX_PLUGINS];
    int count = plugins_scan(kaihen_dir, plugins, MAX_PLUGINS);
    PluginLayout layouts[MAX_PLUGINS];
    for (int i = 0; i < count; i++)
        layouts[i] = plugins[i].layout;
    return plugin_layout_is_folder(layouts, count);
}

// Move tmp_nso into <set_root>/kaihen/plugins/... honoring layout.
// An existing plugin of the same name is moved aside, never deleted.
static bool install_plugin_file(const char* tmp_nso, const char* set_root,
                                const char* plugin_name, bool folder,
                                char* err, size_t err_size) {
    char rel[MANIFEST_PATH_MAX];
    if (!plugin_install_rel(plugin_name, folder, rel, sizeof(rel))) {
        snprintf(err, err_size, "plugin path too long: %s", plugin_name);
        return false;
    }
    char dest[512];
    snprintf(dest, sizeof(dest), "%s/%s", set_root, rel);
    // Existing same-name plugin, either layout, is moved aside.
    char ts[32];
    timestamp_str(ts, sizeof(ts));
    const char* forms[2];
    char flat[512], fold[512];
    snprintf(flat, sizeof(flat), "%s/kaihen/plugins/%s.nso", set_root,
             plugin_name);
    snprintf(fold, sizeof(fold), "%s/kaihen/plugins/%s", set_root,
             plugin_name);
    forms[0] = flat;
    forms[1] = fold;
    for (int i = 0; i < 2; i++) {
        if (!path_exists(forms[i]))
            continue;
        char aside[560];
        snprintf(aside, sizeof(aside), "%s.old-%s", forms[i], ts);
        if (path_exists(aside) || rename(forms[i], aside) != 0) {
            snprintf(err, err_size, "could not move existing %s aside",
                     forms[i]);
            return false;
        }
        log_line("plugin install: existing moved aside %s -> %s", forms[i],
                 aside);
    }
    if (!mkdirs_for_file(dest)) {
        snprintf(err, err_size, "could not create folder for %s", dest);
        return false;
    }
    if (rename(tmp_nso, dest) != 0) {
        snprintf(err, err_size, "rename failed: %s -> %s (%s)", tmp_nso,
                 dest, strerror(errno));
        return false;
    }
    log_line("plugin installed: %s (%s layout)", dest,
             folder ? "folder" : "flat");
    return true;
}

// After installing into a stored profile, refresh its manifest in
// profile.txt so snapshot matching and switch verification stay
// exact.
static bool profile_refresh_manifest(Profile* p) {
    static Manifest m;
    if (!set_manifest(p->dir, &m))
        return false;
    p->meta.manifest = m;
    if (!profile_write_meta(p->dir, &p->meta))
        return false;
    log_line("profile %s manifest refreshed (%d files)", p->id, m.count);
    return true;
}

// Download one catalog plugin and install it. target == NULL means
// the live set; otherwise a stored profile. Progress via callback.
static bool download_plugin(PluginSource* s, Profile* target,
                            ProgressFn progress, void* user, char* err,
                            size_t err_size) {
    if (!s->fetched && !plugin_source_fetch(s)) {
        snprintf(err, err_size, "%s", s->fetch_err);
        return false;
    }
    char ts[32], zip_path[512], tmp_nso[512];
    timestamp_str(ts, sizeof(ts));
    snprintf(zip_path, sizeof(zip_path), "%s/.dl-plugin-%s.zip", BASE_DIR,
             ts);
    snprintf(tmp_nso, sizeof(tmp_nso), "%s/.dl-plugin-%s.nso", BASE_DIR,
             ts);
    bool ok = false;
    if (!download_asset(&s->asset, zip_path, progress, user, err, err_size))
        goto done;
    if (!extract_plugin_nso(zip_path, s->plugin_name, tmp_nso, err,
                            err_size))
        goto done;
    {
        const char* set_root = target ? target->dir : "sdmc:";
        char kaihen_dir[512];
        snprintf(kaihen_dir, sizeof(kaihen_dir), "%s/kaihen", set_root);
        bool folder = target_layout_folder(kaihen_dir);
        if (!install_plugin_file(tmp_nso, set_root, s->plugin_name, folder,
                                 err, err_size))
            goto done;
        if (target && !profile_refresh_manifest(target)) {
            snprintf(err, err_size,
                     "plugin installed but profile.txt update failed; "
                     "re-snapshot before switching");
            goto done;
        }
        log_line("plugin download complete: %s %s -> %s", s->plugin_name,
                 s->tag, target ? target->id : "(live)");
        ok = true;
    }
done:
    unlink(zip_path);
    unlink(tmp_nso);
    return ok;
}

// ------------------------------------------------------------------- GUI

static PadState g_pad;

typedef struct {
    u64 down;
    int nav_dir; // -1 up / +1 down: d-pad or stick, with hold repeat
    bool tapped;
    int tap_x, tap_y;
} GuiInput;

static GuiInput gui_poll(void) {
    GuiInput in = {0};
    padUpdate(&g_pad);
    in.down = padGetButtonsDown(&g_pad);
    // List navigation: d-pad held or either stick pushed past the
    // threshold moves once immediately, then repeats while held
    // (after a short delay), so long lists can be scrolled through.
    {
        u64 held = padGetButtons(&g_pad);
        int dir = 0;
        if (held & HidNpadButton_Up)
            dir = -1;
        else if (held & HidNpadButton_Down)
            dir = 1;
        if (dir == 0) {
            for (int i = 0; i < 2 && dir == 0; i++) {
                HidAnalogStickState st = padGetStickPos(&g_pad, i);
                if (st.y > 16000)
                    dir = -1;
                else if (st.y < -16000)
                    dir = 1;
            }
        }
        static int nav_prev_dir = 0;
        static int nav_held_frames = 0;
        if (dir == 0) {
            nav_prev_dir = 0;
            nav_held_frames = 0;
        } else if (dir != nav_prev_dir) {
            nav_prev_dir = dir;
            nav_held_frames = 0;
            in.nav_dir = dir;
        } else {
            nav_held_frames++;
            if (nav_held_frames >= 20 &&
                (nav_held_frames - 20) % 5 == 0)
                in.nav_dir = dir;
        }
    }
    static bool touch_active = false;
    static int touch_x = 0, touch_y = 0;
    HidTouchScreenState ts;
    if (hidGetTouchScreenStates(&ts, 1) > 0) {
        if (ts.count > 0) {
            if (!touch_active) {
                touch_active = true;
                touch_x = (int)ts.touches[0].x;
                touch_y = (int)ts.touches[0].y;
            }
        } else if (touch_active) {
            touch_active = false;
            in.tapped = true;
            in.tap_x = touch_x < 0 ? 0 : touch_x >= GUI_W ? GUI_W - 1 : touch_x;
            in.tap_y = touch_y < 0 ? 0 : touch_y >= GUI_H ? GUI_H - 1 : touch_y;
        }
    }
    return in;
}

static bool tap_in(const GuiInput* in, int x, int y, int w, int h) {
    return in->tapped && in->tap_x >= x && in->tap_x < x + w &&
           in->tap_y >= y && in->tap_y < y + h;
}

static void gui_background(void) {
    gui_fill_rect(0, 0, GUI_W, GUI_H, COL_BG);
    gui_fill_rect(0, 0, GUI_W, 150, COL_BG2);
    gui_fill_rect(0, 150, GUI_W, 2, COL_LINE);
    gui_text(120, 38, 48, COL_TEXT, T(STR_TITLE));
    char ver[64];
    snprintf(ver, sizeof(ver), "v%s", APP_VERSION);
    gui_text(120 + gui_text_width(T(STR_TITLE), 48) + 28, 58, 30, COL_FAINT,
             ver);
    gui_text(120, 102, 26, COL_SUB, T(STR_SUBTITLE));
}

// One static "Scanning..." frame, presented before any long hash
// walk (startup rescan, snapshot). Drawn into both framebuffers so
// the display never flips back to an untouched (black) buffer while
// the walk runs. No-op before GUI init.
static void gui_scanning_splash(void) {
    if (!g_gui)
        return;
    for (int i = 0; i < 2; i++) {
        if (!gui_begin())
            return;
        gui_background();
        int pw = 900, ph = 300, px = (GUI_W - pw) / 2, py = 390;
        gui_round_rect(px, py, pw, ph, 26, COL_CARD);
        gui_round_outline(px, py, pw, ph, 26, COL_LINE);
        const char* msg = T(STR_SCANNING);
        int tw = gui_text_width(msg, 44);
        gui_text(px + (pw - tw) / 2, py + (ph - 44) / 2, 44, COL_TEXT,
                 msg);
        gui_end();
    }
}

static void gui_footer(const char* hint) {
    gui_text(120, GUI_H - 64, 26, COL_FAINT, hint);
}

// HEN family colors/tags for profile and download rows:
// official blue, okaihen orange, SeanHeuc purple, nx2-flow green,
// other gray.
static uint32_t family_color(HenFamily f) {
    switch (f) {
    case FAMILY_OFFICIAL: return COL_BLUE;
    case FAMILY_OKAIHEN: return COL_ORANGE;
    case FAMILY_SEANHEUC: return COL_PURPLE;
    case FAMILY_NX2FLOW: return COL_GREEN;
    default: return COL_GRAY;
    }
}

static const char* family_tag(HenFamily f) {
    switch (f) {
    case FAMILY_OFFICIAL: return T(STR_FAMILY_OFFICIAL);
    case FAMILY_OKAIHEN: return T(STR_FAMILY_OKAIHEN);
    case FAMILY_SEANHEUC: return T(STR_FAMILY_SEANHEUC);
    case FAMILY_NX2FLOW: return T(STR_FAMILY_NX2FLOW);
    default: return T(STR_FAMILY_OTHER);
    }
}

// Marquee clock: elapsed ms since the selection settled on a
// row, identified by index + row key text (so a list whose
// contents change under the same index restarts the delay).
// Screens redraw and poll input every frame, so the marquee
// animates in the normal frame loop with no extra timer.
typedef struct {
    int sel;
    char key[1024];
    unsigned long long start_tick;
} MarqueeClock;

static void marquee_clock_reset(MarqueeClock* clock) {
    clock->sel = -1;
    clock->key[0] = '\0';
    clock->start_tick = armGetSystemTick();
}

static long long marquee_clock_ms(MarqueeClock* clock, int sel,
                                  const char* key) {
    if (clock->sel != sel ||
        strcmp(clock->key, key ? key : "") != 0) {
        clock->sel = sel;
        snprintf(clock->key, sizeof(clock->key), "%s",
                 key ? key : "");
        clock->start_tick = armGetSystemTick();
        return 0;
    }
    unsigned long long now = armGetSystemTick();
    unsigned long long freq = armGetSystemTickFreq();
    if (freq == 0)
        return 0;
    return (long long)((now - clock->start_tick) * 1000 / freq);
}

// One selectable row card. fam_color != 0 draws a family color bar
// at the left edge; fam_tag (if given) is a small family pill on
// the right, before the status badge.
static void gui_row_ex(int x, int y, int w, int h, bool selected,
                       const char* title, const char* sub,
                       const char* badge, uint32_t badge_color,
                       uint32_t fam_color, const char* fam_tag,
                       long long marquee_ms) {
    gui_round_rect(x, y, w, h, 18, selected ? COL_CARD_HI : COL_CARD);
    if (selected)
        gui_round_outline(x, y, w, h, 18, COL_ACCENT2);
    int tx = x + 36;
    if (fam_color) {
        gui_round_rect(x + 16, y + 14, 12, h - 28, 6, fam_color);
        tx = x + 52;
    }
    int badge_w = badge ? gui_text_width(badge, 26) + 36 : 0;
    int tag_w = fam_tag ? gui_text_width(fam_tag, 26) + 36 : 0;
    int reserve = 28 + (badge_w ? badge_w + 16 : 0) +
                  (tag_w ? tag_w + 12 : 0);
    if (reserve < 360)
        reserve = 360;
    // clip_w ends before the family tag / status badge (reserve
    // covers both plus gaps), so marquee text never slides
    // under them; the family bar is left of tx, outside the clip.
    int clip_w = x + w - reserve - tx;
    gui_text_marquee(tx, y + (sub ? 14 : (h - 34) / 2), 34, COL_TEXT,
                     title, clip_w, selected, marquee_ms);
    if (sub)
        gui_text_marquee(tx, y + 56, 26, COL_SUB, sub, clip_w,
                         selected, marquee_ms);
    int rx = x + w - 28;
    if (badge) {
        gui_badge(rx - badge_w, y + (h - 42) / 2, badge, badge_color,
                  COL_WHITE);
        rx -= badge_w + 12;
    }
    if (fam_tag)
        gui_badge(rx - tag_w, y + (h - 42) / 2, fam_tag, fam_color,
                  COL_WHITE);
}

static void gui_row(int x, int y, int w, int h, bool selected,
                    const char* title, const char* sub, const char* badge,
                    uint32_t badge_color, long long marquee_ms) {
    gui_row_ex(x, y, w, h, selected, title, sub, badge, badge_color, 0,
               NULL, marquee_ms);
}

// Scrollbar at the right of a list area (rows end at x=1800).
// Drawn only when the list overflows its page.
static void gui_list_scrollbar(int y, int h, int count, int page,
                               int top) {
    if (count <= page)
        return;
    int tx = 1824, tw = 10;
    gui_round_rect(tx, y, tw, h, tw / 2, COL_LINE);
    int thumb_y, thumb_h;
    list_scrollbar(count, page, top, h, &thumb_y, &thumb_h);
    gui_round_rect(tx, y + thumb_y, tw, thumb_h, tw / 2, COL_SUB);
}

// "3/12" position indicator, right-aligned on the title line.
static void gui_list_position(int count, int sel) {
    if (count <= 0)
        return;
    char buf[32];
    snprintf(buf, sizeof(buf), "%d/%d", sel + 1, count);
    int tw = gui_text_width(buf, 30);
    gui_text(1800 - tw, 194, 30, COL_FAINT, buf);
}

// Modal message; A/B/tap dismisses.
static void gui_message(const char* title, const char* body) {
    for (;;) {
        if (!appletMainLoop())
            return;
        GuiInput in = gui_poll();
        if (in.down & (HidNpadButton_A | HidNpadButton_B |
                       HidNpadButton_Plus) ||
            in.tapped)
            return;
        if (!gui_begin())
            continue;
        gui_background();
        int pw = 1320, ph = 560, px = (GUI_W - pw) / 2, py = 300;
        gui_round_rect(px, py, pw, ph, 26, COL_CARD);
        gui_round_outline(px, py, pw, ph, 26, COL_LINE);
        gui_text(px + 56, py + 44, 38, COL_TEXT, title);
        gui_text_wrap(px + 56, py + 130, 30, COL_SUB, body, pw - 112, 44, 8);
        gui_hint(px + 56, py + ph - 84, "A", T(STR_OK));
        gui_end();
    }
}

// Modal confirm; returns true on A (or tap on the A hint area).
static bool gui_confirm(const char* title, const char* body,
                        const char* yes_label) {
    for (;;) {
        if (!appletMainLoop())
            return false;
        GuiInput in = gui_poll();
        if (in.down & HidNpadButton_A)
            return true;
        if (in.down & (HidNpadButton_B | HidNpadButton_Plus))
            return false;
        if (!gui_begin())
            continue;
        gui_background();
        int pw = 1320, ph = 620, px = (GUI_W - pw) / 2, py = 270;
        gui_round_rect(px, py, pw, ph, 26, COL_CARD);
        gui_round_outline(px, py, pw, ph, 26, COL_AMBER);
        gui_text_wrap(px + 56, py + 44, 38, COL_TEXT, title, pw - 112, 48, 2);
        gui_text_wrap(px + 56, py + 160, 30, COL_SUB, body, pw - 112, 44, 7);
        int hx = gui_hint(px + 56, py + ph - 84, "A", yes_label);
        gui_hint(px + 56 + hx + 40, py + ph - 84, "B", T(STR_CANCEL));
        gui_end();
        if (tap_in(&in, px + 56, py + ph - 100, hx, 80))
            return true;
        if (in.tapped)
            return false;
    }
}

// Progress screen state, drawn from copy/download callbacks.
static char g_progress_label[256];
static void gui_progress_draw(unsigned long long done,
                              unsigned long long total) {
    if (!gui_begin())
        return;
    gui_background();
    int pw = 1320, ph = 420, px = (GUI_W - pw) / 2, py = 360;
    gui_round_rect(px, py, pw, ph, 26, COL_CARD);
    gui_round_outline(px, py, pw, ph, 26, COL_LINE);
    gui_text(px + 56, py + 48, 38, COL_TEXT, T(STR_WORKING));
    gui_text_clip(px + 56, py + 120, 30, COL_SUB, g_progress_label, pw - 112);
    int bx = px + 56, by = py + 210, bw = pw - 112, bh = 28;
    gui_round_rect(bx, by, bw, bh, 14, COL_BG2);
    if (total > 0) {
        int fill = (int)((long double)done / (long double)total * bw);
        if (fill > bw)
            fill = bw;
        if (fill > 0)
            gui_round_rect(bx, by, fill, bh, 14, COL_GREEN);
    }
    char line[128];
    snprintf(line, sizeof(line), "%.1f / %.1f MB", done / 1048576.0,
             total / 1048576.0);
    gui_text(px + 56, by + 52, 30, COL_SUB, line);
    gui_end();
}

static void copy_progress_cb(int files_done, int files_total,
                             unsigned long long bytes_done,
                             unsigned long long bytes_total, void* user) {
    (void)user;
    snprintf(g_progress_label, sizeof(g_progress_label), "%d / %d %s",
             files_done, files_total, T(STR_FILES));
    gui_progress_draw(bytes_done, bytes_total);
}

static void dl_progress_cb(unsigned long long done, long long total,
                           void* user) {
    (void)user;
    snprintf(g_progress_label, sizeof(g_progress_label), "%s",
             T(STR_DOWNLOADING));
    gui_progress_draw(done, total > 0 ? (unsigned long long)total : 0);
}


// --------------------------------------------------------- hot reload
// Issue #3. Protocol from ouncebrew/kaihen (libkaihen, ISC) as
// used by ouncebrew/kaihen-updater: open a HEN homebrew session
// through RO's ldr:ro override (command 65004), GetStatus (0),
// GetReloadStatus (105), CancelReload (106),
// ReloadHenFromApplication (107). The bundled libkaihen headers
// here predate reload, so the few definitions are spelled out.
// Support is probed with GetReloadStatus at startup; a HEN
// without it (date-based builds up to 20261201.1) answers an
// error and nothing changes. First release with hot reload is
// official kaiHEN 1.0.0 (PR #65).

// 1 makes exit close the whole program to HOME instead of
// returning to hbmenu (whose HEN sessions die in a reload).
u32 __nx_applet_exit_mode = 0;

#define HEN_CMD_GET_STATUS 0
#define HEN_CMD_GET_RELOAD_STATUS 105
#define HEN_CMD_CANCEL_RELOAD 106
#define HEN_CMD_RELOAD_FROM_APPLICATION 107
#define RO_CMD_GET_HOMEBREW_SESSION 65004
#define KAIHEN_RESULT_UNKNOWN_COMMAND 0x1ba0a

typedef struct {
    u64 process_id;
    u32 protocol_version;
    Result initialization_result;
} HenStatusLite;

typedef struct {
    u32 phase; // HenReloadPhase
    u32 stage; // HenReloadStage
    Result result;
    u32 reload_count;
    u32 plugins_started;
    u32 plugins_failed;
} HenReloadStatusLite;

static Service g_hen;
static bool g_hen_session_ok = false;
static int g_hen_protocol = -1;
static ReloadSupport g_reload_support = RELOAD_NO_SESSION;
static bool g_must_exit_home = false; // a reload replaced HEN/RO

static void hen_probe(void) {
    Handle ro_handle = smGetServiceOverride(smEncodeName("ldr:ro"));
    if (ro_handle == INVALID_HANDLE) {
        log_line("hen probe: no ldr:ro override (not via hbmenu?)");
        g_reload_support = reload_support_decide(false, 0);
        return;
    }
    Service ro;
    serviceCreate(&ro, ro_handle);
    ro.own_handle = 0;
    Handle session = INVALID_HANDLE;
    const u64 pid_placeholder = 0;
    Result rc = serviceDispatchIn(&ro, RO_CMD_GET_HOMEBREW_SESSION,
                                  pid_placeholder, .in_send_pid = true,
                                  .out_handle_attrs = {
                                      SfOutHandleAttr_HipcCopy},
                                  .out_handles = &session);
    if (R_FAILED(rc) || session == INVALID_HANDLE) {
        log_line("hen probe: open homebrew session failed rc=0x%x", rc);
        g_reload_support = reload_support_decide(false, rc);
        return;
    }
    serviceCreate(&g_hen, session);
    g_hen_session_ok = true;
    HenStatusLite status = {0};
    rc = serviceDispatchOut(&g_hen, HEN_CMD_GET_STATUS, status);
    if (R_SUCCEEDED(rc)) {
        g_hen_protocol = (int)status.protocol_version;
        log_line("hen probe: protocol %u, init rc=0x%x",
                 status.protocol_version, status.initialization_result);
    } else {
        log_line("hen probe: GetStatus failed rc=0x%x", rc);
    }
    HenReloadStatusLite reload_status = {0};
    rc = serviceDispatchOut(&g_hen, HEN_CMD_GET_RELOAD_STATUS,
                            reload_status);
    g_reload_support = reload_support_decide(true, rc);
    log_line("hen probe: GetReloadStatus rc=0x%x -> reload %s", rc,
             g_reload_support == RELOAD_SUPPORTED ? "supported"
                                                  : "unsupported");
}

static const char* reload_stage_text(u32 stage) {
    // HenReloadStage names, short forms for the progress card.
    static const char* const ja[] = {
        "準備中", "RO 確認中", "新しい HEN を起動中", "引き継ぎ中",
        "待機確認中", "LayeredFS を外しています", "プラグインを止めています",
        "RO を切り替えています", "仕上げ中", "RO を入れ替えています",
    };
    static const char* const en[] = {
        "Preparing", "Checking RO", "Starting the new kaiHEN",
        "Handing over", "Checking idle", "Taking out LayeredFS",
        "Closing the plugins", "Switching RO", "Finishing",
        "Replacing RO",
    };
    if (stage >= sizeof(ja) / sizeof(ja[0]))
        stage = 0;
    return g_lang ? en[stage] : ja[stage];
}

static void reload_progress_draw(const char* line) {
    if (!gui_begin())
        return;
    gui_background();
    int pw = 1320, ph = 420, px = (GUI_W - pw) / 2, py = 360;
    gui_round_rect(px, py, pw, ph, 26, COL_CARD);
    gui_round_outline(px, py, pw, ph, 26, COL_AMBER);
    gui_text(px + 56, py + 48, 38, COL_TEXT, T(STR_RELOAD_TITLE));
    gui_text_wrap(px + 56, py + 130, 30, COL_SUB, T(STR_RELOAD_WORKING),
                  pw - 112, 44, 2);
    gui_text_clip(px + 56, py + 250, 30, COL_TEXT, line, pw - 112);
    gui_end();
}

static void reload_block_home(bool block) {
    static bool blocked = false;
    if (block == blocked)
        return;
    blocked = block;
    if (block) {
        appletLockExit();
        appletBeginBlockingHomeButtonShortAndLongPressed(0);
        appletSetAutoSleepDisabled(true);
    } else {
        appletSetAutoSleepDisabled(false);
        appletEndBlockingHomeButtonShortAndLongPressed();
        appletUnlockExit();
    }
}

// Run a reload. Caller has confirmed with the user. Shows its own
// progress and result; sets g_must_exit_home when the new HEN
// took over (old sessions are gone, hbmenu cannot continue).
static void do_reload(void) {
    if (g_reload_support == RELOAD_NO_SESSION) {
        gui_message(T(STR_RELOAD_TITLE), T(STR_RELOAD_NO_SESSION));
        return;
    }
    if (g_reload_support != RELOAD_SUPPORTED) {
        gui_message(T(STR_RELOAD_TITLE), T(STR_RELOAD_UNSUPPORTED));
        return;
    }
    log_line("reload: starting (protocol %d)", g_hen_protocol);
    if (g_log)
        fflush(g_log);
    reload_block_home(true);
    reload_progress_draw(reload_stage_text(0));
    Service next = {0};
    Handle next_handle = INVALID_HANDLE;
    Result rc = serviceDispatch(&g_hen, HEN_CMD_RELOAD_FROM_APPLICATION,
                                .out_handle_attrs = {
                                    SfOutHandleAttr_HipcCopy},
                                .out_handles = &next_handle);
    if (R_FAILED(rc) || next_handle == INVALID_HANDLE) {
        reload_block_home(false);
        log_line("reload: command refused rc=0x%x", rc);
        char body[768];
        if (rc == KAIHEN_RESULT_UNKNOWN_COMMAND)
            snprintf(body, sizeof(body), "%s",
                     T(STR_RELOAD_UNSUPPORTED));
        else
            snprintf(body, sizeof(body), "%s\n(rc=0x%x)",
                     T(STR_RELOAD_FAILED), rc);
        gui_message(T(STR_RELOAD_TITLE), body);
        return;
    }
    // serviceCreate would ask for the pointer buffer size and wait
    // for the new HEN; set the session up directly (as upstream).
    next.session = next_handle;
    next.own_handle = 1;

    // Follow the old HEN until it exits or reports failure.
    bool old_gone = false;
    bool cancelled = false;
    HenReloadStatusLite status = {0};
    for (int i = 0; i < 2400; i++) { // up to ~120 s
        rc = serviceDispatchOut(&g_hen, HEN_CMD_GET_RELOAD_STATUS,
                                status);
        if (R_FAILED(rc)) {
            old_gone = true; // old HEN exited; new one answers next
            break;
        }
        if (status.phase == RELOAD_PHASE_FAILED) {
            cancelled =
                status.result == KERNELRESULT(Cancelled);
            break;
        }
        if (reload_phase_is_new_hen(status.phase)) {
            old_gone = true;
            break;
        }
        char line[256];
        snprintf(line, sizeof(line), "%s (phase %u, stage %u)",
                 reload_stage_text(status.stage), status.phase,
                 status.stage);
        reload_progress_draw(line);
        GuiInput in = gui_poll();
        if (in.down & HidNpadButton_B) {
            Result crc = serviceDispatch(&g_hen, HEN_CMD_CANCEL_RELOAD);
            log_line("reload: cancel requested rc=0x%x", crc);
        }
        svcSleepThread(50 * 1000 * 1000);
    }
    if (!old_gone) {
        // Failed/cancelled/timed out with the old HEN still in
        // charge: it keeps running, we can stay in the app.
        svcCloseHandle(next_handle);
        reload_block_home(false);
        log_line("reload: not completed phase=%u stage=%u rc=0x%x",
                 status.phase, status.stage, status.result);
        char body[768];
        if (cancelled)
            snprintf(body, sizeof(body), "%s", T(STR_RELOAD_FAILED));
        else if (status.result == KAIHEN_RESULT_UNKNOWN_COMMAND)
            snprintf(body, sizeof(body), "%s",
                     T(STR_RELOAD_UNSUPPORTED));
        else
            snprintf(body, sizeof(body),
                     "%s\n(stage %u, rc=0x%x)\n/kaihen/hen-reload.txt",
                     T(STR_RELOAD_FAILED), status.stage, status.result);
        gui_message(T(STR_RELOAD_TITLE), body);
        return;
    }

    // The new HEN is in charge; every session from the old one
    // (hbmenu's included) is gone. Poll the new session, then
    // this app must close to the HOME Menu.
    g_must_exit_home = true;
    bool finished = false;
    bool new_hen_no_status = false;
    for (int i = 0; i < 2400; i++) {
        rc = serviceDispatchOut(&next, HEN_CMD_GET_RELOAD_STATUS,
                                status);
        if (R_FAILED(rc)) {
            // Reloading into a pre-hot-reload HEN: it took over
            // but cannot answer GetReloadStatus.
            new_hen_no_status =
                rc == KAIHEN_RESULT_UNKNOWN_COMMAND;
            break;
        }
        if (status.phase == RELOAD_PHASE_FINISHED) {
            finished = true;
            break;
        }
        if (status.phase == RELOAD_PHASE_FAILED)
            break;
        char line[256];
        snprintf(line, sizeof(line), "%s (phase %u, stage %u)",
                 reload_stage_text(status.stage), status.phase,
                 status.stage);
        reload_progress_draw(line);
        svcSleepThread(50 * 1000 * 1000);
    }
    reload_block_home(false);
    svcCloseHandle(next_handle);
    char body[900];
    if (finished) {
        snprintf(body, sizeof(body),
                 "%s\nplugins: %u started, %u failed%s", T(STR_RELOAD_DONE),
                 status.plugins_started, status.plugins_failed,
                 status.stage == 9 && R_FAILED(status.result)
                     ? (g_lang ? "\nRO was not reloaded; restart the "
                                 "console."
                               : "\nRO は入れ替わりませんでした。"
                                 "本体を再起動してください。")
                     : "");
    } else if (new_hen_no_status) {
        snprintf(body, sizeof(body), "%s\n%s", T(STR_RELOAD_DONE),
                 g_lang ? "The new HEN has no reload status "
                          "(pre-1.0.0?); restart if anything "
                          "looks off."
                        : "新しい HEN はリロード状態を返しません"
                          "（1.0.0 より前？）。様子がおかしければ"
                          "再起動してください。");
    } else {
        snprintf(body, sizeof(body),
                 "%s\n(stage %u, rc=0x%x)\n%s", T(STR_RELOAD_FAILED),
                 status.stage, status.result,
                 g_lang ? "Restart the console."
                        : "本体を再起動してください。");
    }
    gui_message(T(STR_RELOAD_TITLE), body);
}

static void screen_reload(void) {
    MarqueeClock clock;
    marquee_clock_reset(&clock);
    for (;;) {
        if (!appletMainLoop() || g_must_exit_home)
            return;
        GuiInput in = gui_poll();
        if (in.down & HidNpadButton_B)
            return;
        bool go = (in.down & HidNpadButton_A) != 0;
        if (!gui_begin())
            continue;
        gui_background();
        gui_text(120, 190, 38, COL_TEXT, T(STR_RELOAD_TITLE));
        char proto[128];
        if (g_hen_protocol >= 0)
            snprintf(proto, sizeof(proto), "%s: %d",
                     T(STR_RELOAD_PROTOCOL), g_hen_protocol);
        else
            snprintf(proto, sizeof(proto), "%s: -",
                     T(STR_RELOAD_PROTOCOL));
        gui_text(120, 248, 28, COL_FAINT, proto);
        gui_text_wrap(120, 300, 30, COL_SUB, T(STR_RELOAD_BODY), 1680,
                      44, 6);
        if (g_reload_support != RELOAD_SUPPORTED)
            gui_text_wrap(120, 600, 30, COL_AMBER,
                          g_reload_support == RELOAD_NO_SESSION
                              ? T(STR_RELOAD_NO_SESSION)
                              : T(STR_RELOAD_UNSUPPORTED),
                          1680, 44, 4);
        else
            gui_row(120, 620, 1680, 92, true, T(STR_RELOAD_NOW), NULL,
                    NULL, COL_GREEN,
                    marquee_clock_ms(&clock, 0, T(STR_RELOAD_NOW)));
        gui_footer(T(STR_HINT_LIST));
        gui_end();
        if (go && g_reload_support == RELOAD_SUPPORTED) {
            if (gui_confirm(T(STR_RELOAD_TITLE),
                            T(STR_RELOAD_CONFIRM_BODY),
                            T(STR_RELOAD_NOW))) {
                do_reload();
                return;
            }
        }
    }
}

// -------------------------------------------------------------- screens

static const char* guess_text(EnvGuess g) {
    switch (g) {
    case GUESS_OKAIHEN_FOLDER: return T(STR_GUESS_OKAIHEN_FOLDER);
    case GUESS_OKAIHEN_FLAT: return T(STR_GUESS_OKAIHEN_FLAT);
    case GUESS_UNKNOWN: return T(STR_GUESS_UNKNOWN);
    default: return T(STR_GUESS_NONE);
    }
}

// Snapshot slot picker + run. Returns after showing the result.
static void screen_snapshot(void) {
    static const char* slots[] = {"okaihen", "official", "nx2flow"};
    int sel = 0;
    EnvGuess guess = guess_current_env();
    if (guess == GUESS_UNKNOWN)
        sel = 1;
    MarqueeClock clock;
    marquee_clock_reset(&clock);
    for (;;) {
        if (!appletMainLoop())
            return;
        GuiInput in = gui_poll();
        if (in.down & HidNpadButton_B)
            return;
        if (in.nav_dir)
            sel = (sel + in.nav_dir + 3) % 3;
        int chosen = -1;
        if (in.down & HidNpadButton_A)
            chosen = sel;
        if (!gui_begin())
            continue;
        gui_background();
        gui_text(120, 190, 38, COL_TEXT, T(STR_SNAPSHOT_PICK_TITLE));
        gui_text_wrap(120, 248, 28, COL_SUB, T(STR_SNAPSHOT_PICK_BODY), 1680,
                      40, 3);
        static const HenFamily slot_families[3] = {
            FAMILY_OKAIHEN, FAMILY_OFFICIAL, FAMILY_NX2FLOW};
        long long elapsed = marquee_clock_ms(&clock, sel, slots[sel]);
        for (int i = 0; i < 3; i++) {
            int y = 400 + i * 118;
            bool exists = false;
            for (int j = 0; j < g_profile_count; j++)
                if (strcmp(g_profiles[j].id, slots[i]) == 0)
                    exists = true;
            gui_row_ex(120, y, 1680, 100, i == sel, slots[i], NULL,
                       exists ? T(STR_SNAPSHOT_EXISTS) : NULL, COL_AMBER,
                       family_color(slot_families[i]),
                       family_tag(slot_families[i]), elapsed);
            if (tap_in(&in, 120, y, 1680, 100))
                chosen = i;
        }
        gui_footer(T(STR_HINT_LIST));
        gui_end();
        if (chosen >= 0) {
            char err[512] = "";
            char name[128];
            snprintf(name, sizeof(name), "%s (snapshot)", slots[chosen]);
            gui_progress_draw(0, 1);
            bool ok = snapshot_current(slots[chosen], name, copy_progress_cb,
                                       NULL, err, sizeof(err));
            rescan_all();
            if (ok && cap_prune_run("snapshot") > 0)
                rescan_all();
            if (ok)
                gui_message(T(STR_SNAPSHOT_PICK_TITLE), T(STR_SNAPSHOT_DONE));
            else
                gui_message(T(STR_ERROR_TITLE), err);
            return;
        }
    }
}

// After a successful switch/restore: reload (when the running
// HEN supports it), reboot, or exit later.
static void screen_switch_done(void) {
    const bool can_reload = g_reload_support == RELOAD_SUPPORTED;
    const int options = can_reload ? 3 : 2;
    int sel = 0;
    MarqueeClock clock;
    marquee_clock_reset(&clock);
    for (;;) {
        if (!appletMainLoop() || g_must_exit_home)
            return;
        GuiInput in = gui_poll();
        if (in.nav_dir)
            sel = (sel + in.nav_dir + options) % options;
        if (in.down & HidNpadButton_A) {
            if (can_reload && sel == 0) {
                if (gui_confirm(T(STR_RELOAD_TITLE),
                                T(STR_RELOAD_CONFIRM_BODY),
                                T(STR_RELOAD_NOW)))
                    do_reload();
                return;
            }
            if (sel == (can_reload ? 1 : 0)) {
                log_line("reboot requested via appletRequestToReboot");
                Result rc = appletRequestToReboot();
                log_line("appletRequestToReboot rc=0x%x", rc);
                if (R_FAILED(rc))
                    gui_message(T(STR_ERROR_TITLE),
                                g_lang ? "Reboot request failed. Power "
                                         "off/on manually, then Civ7 Load "
                                         "Game."
                                       : "再起動の要求に失敗しました。"
                                         "手動で電源を入れ直して Civ7 の "
                                         "Load Game から入ってください。");
            }
            return;
        }
        if (in.down & HidNpadButton_B)
            return;
        if (!gui_begin())
            continue;
        gui_background();
        int pw = 1320, ph = 640, px = (GUI_W - pw) / 2, py = 250;
        gui_round_rect(px, py, pw, ph, 26, COL_CARD);
        gui_round_outline(px, py, pw, ph, 26, COL_GREEN);
        gui_text(px + 56, py + 44, 38, COL_GREEN, T(STR_SWITCH_DONE_TITLE));
        gui_text_wrap(px + 56, py + 120, 30, COL_SUB, T(STR_SWITCH_DONE_BODY),
                      pw - 112, 44, 6);
        int row_y = py + ph - 130 - (options - 1) * 100;
        const char* sel_key =
            can_reload && sel == 0 ? T(STR_RELOAD_NOW)
            : sel == (can_reload ? 1 : 0) ? T(STR_REBOOT_NOW)
                                          : T(STR_EXIT_LATER);
        long long elapsed = marquee_clock_ms(&clock, sel, sel_key);
        if (can_reload) {
            gui_row(px + 56, row_y, pw - 112, 84, sel == 0,
                    T(STR_RELOAD_NOW), NULL, NULL, COL_GREEN, elapsed);
            row_y += 100;
        }
        gui_row(px + 56, row_y, pw - 112, 84,
                sel == (can_reload ? 1 : 0), T(STR_REBOOT_NOW), NULL,
                NULL, COL_GREEN, elapsed);
        gui_row(px + 56, row_y + 100, pw - 112, 84,
                sel == (can_reload ? 2 : 1), T(STR_EXIT_LATER), NULL,
                NULL, COL_GREEN, elapsed);
        gui_end();
    }
}

// Read-only plugin list of a profile (scrollable, no selection).
static void screen_profile_plugins(const Profile* p) {
    char kaihen_dir[512];
    snprintf(kaihen_dir, sizeof(kaihen_dir), "%s/kaihen", p->dir);
    static PluginInfo plugins[MAX_PLUGINS];
    int count = plugins_scan(kaihen_dir, plugins, MAX_PLUGINS);
    const int page = 8;
    int top = 0;
    for (;;) {
        if (!appletMainLoop())
            return;
        GuiInput in = gui_poll();
        if (in.down & (HidNpadButton_B | HidNpadButton_A) || in.tapped)
            return;
        int max_top = count > page ? count - page : 0;
        top += in.nav_dir;
        if (top < 0)
            top = 0;
        if (top > max_top)
            top = max_top;
        if (!gui_begin())
            continue;
        gui_background();
        char title[256];
        snprintf(title, sizeof(title), "%s: %s", T(STR_PROFILE_PLUGINS_TITLE),
                 p->id);
        gui_text(120, 190, 38, COL_TEXT, title);
        if (count > 0) {
            char pos[32];
            int last = top + page < count ? top + page : count;
            snprintf(pos, sizeof(pos), "%d-%d/%d", top + 1, last, count);
            gui_text(1800 - gui_text_width(pos, 30), 194, 30, COL_FAINT,
                     pos);
        }
        if (count == 0)
            gui_text(120, 280, 30, COL_SUB, T(STR_NO_PLUGINS));
        for (int i = top; i < count && i < top + page; i++) {
            char sub[320];
            snprintf(sub, sizeof(sub), "%s  %s",
                     plugins[i].layout == PLUGIN_FOLDER ? "folder" : "flat",
                     plugins[i].rel);
            // Read-only list with no selection: ellipsis only.
            gui_row(120, 270 + (i - top) * 96, 1680, 84, false,
                    plugins[i].name, sub,
                    plugins[i].enabled ? T(STR_PLUGIN_ON) : T(STR_PLUGIN_OFF),
                    plugins[i].enabled ? COL_GREEN : COL_FAINT, 0);
        }
        gui_list_scrollbar(270, page * 96 - 12, count, page, top);
        gui_footer(T(STR_HINT_BACK));
        gui_end();
    }
}

static void screen_profiles(void) {
    const int page = 6;
    ListView view;
    list_view_init(&view);
    // Start on the profile matching the live set, if any.
    if (g_current_match >= 0)
        view.sel = g_current_match;
    list_view_clamp(&view, g_profile_count, page);
    MarqueeClock clock;
    marquee_clock_reset(&clock);
    for (;;) {
        if (!appletMainLoop())
            return;
        GuiInput in = gui_poll();
        if (in.down & HidNpadButton_B)
            return;
        if (in.nav_dir)
            list_view_move(&view, g_profile_count, page, in.nav_dir);
        list_view_clamp(&view, g_profile_count, page);
        int sel = view.sel;
        int chosen = -1;
        bool view_plugins = false;
        bool delete_sel = false;
        if (in.down & HidNpadButton_A)
            chosen = sel;
        if (in.down & HidNpadButton_X)
            view_plugins = true;
        if (in.down & HidNpadButton_Minus)
            delete_sel = true;
        if (in.down & HidNpadButton_Y) {
            screen_snapshot();
            list_view_init(&view);
            if (g_current_match >= 0)
                view.sel = g_current_match;
            continue;
        }
        if (!gui_begin())
            continue;
        gui_background();
        gui_text(120, 190, 38, COL_TEXT, T(STR_PROFILES_TITLE));
        gui_list_position(g_profile_count, sel);
        long long elapsed =
            g_profile_count > 0
                ? marquee_clock_ms(&clock, sel, g_profiles[sel].id)
                : 0;
        char hint[256];
        snprintf(hint, sizeof(hint), "%s   X: %s   Y: %s   -: %s",
                 T(STR_HINT_LIST), T(STR_MENU_PLUGINS),
                 T(STR_SNAPSHOT_NOW), T(STR_DELETE));
        if (g_profile_count == 0) {
            gui_text_wrap(120, 280, 30, COL_AMBER, T(STR_NO_PROFILES), 1680,
                          44, 3);
        }
        for (int i = view.top;
             i < g_profile_count && i < view.top + page; i++) {
            const Profile* p = &g_profiles[i];
            char sub[512];
            snprintf(sub, sizeof(sub), "%s  /  %d %s  %.1f MB  %s: %s",
                     p->meta.base[0] ? p->meta.base : p->id,
                     p->meta.manifest.count, T(STR_FILES),
                     manifest_total_size(&p->meta.manifest) / 1048576.0,
                     T(STR_CREATED), p->meta.created);
            const char* badge = NULL;
            uint32_t badge_color = COL_GREEN;
            if (i == g_current_match) {
                badge = T(STR_MATCHES_CURRENT);
                badge_color = COL_BLUE;
            } else if (!p->switchable) {
                badge = T(STR_PROFILE_INCOMPLETE);
                badge_color = COL_ACCENT;
            } else {
                badge = T(STR_PROFILE_SWITCHABLE);
            }
            int y = 270 + (i - view.top) * 118;
            gui_row_ex(120, y, 1680, 102, i == sel, p->meta.name, sub,
                       badge, badge_color, family_color(p->family),
                       family_tag(p->family), elapsed);
            if (tap_in(&in, 120, y, 1680, 102))
                chosen = i;
        }
        gui_list_scrollbar(270, page * 118 - 16, g_profile_count, page,
                           view.top);
        gui_footer(hint);
        gui_end();

        if (view_plugins && g_profile_count > 0) {
            screen_profile_plugins(&g_profiles[sel]);
            continue;
        }
        if (delete_sel && g_profile_count > 0) {
            const Profile* p = &g_profiles[sel];
            if (sel == g_current_match) {
                gui_message(T(STR_DELETE_CONFIRM_TITLE),
                            T(STR_DELETE_REFUSED_LIVE));
                continue;
            }
            char title[256], body[1024];
            snprintf(title, sizeof(title), "%s: %s",
                     T(STR_DELETE_CONFIRM_TITLE), p->id);
            snprintf(body, sizeof(body),
                     "%s [%s] / %d %s / %.1f MB\n%s: %s\n\n%s",
                     p->meta.name, family_tag(p->family),
                     p->meta.manifest.count, T(STR_FILES),
                     manifest_total_size(&p->meta.manifest) / 1048576.0,
                     T(STR_CREATED), p->meta.created,
                     T(STR_DELETE_CONFIRM_BODY));
            if (!gui_confirm(title, body, T(STR_DELETE)))
                continue;
            static Profile del_copy;
            del_copy = *p;
            char err[512] = "";
            bool ok = profile_delete(&del_copy, err, sizeof(err));
            rescan_all();
            gui_message(ok ? T(STR_DELETE_CONFIRM_TITLE)
                           : T(STR_ERROR_TITLE),
                        ok ? T(STR_DELETE_DONE) : err);
            continue;
        }
        if (chosen >= 0 && g_profile_count > 0) {
            const Profile* p = &g_profiles[chosen];
            if (!p->switchable) {
                char body[512];
                snprintf(body, sizeof(body), "%s\n(%s)",
                         T(STR_SWITCH_REFUSED_INCOMPLETE), p->missing);
                gui_message(T(STR_ERROR_TITLE), body);
                continue;
            }
            if (g_current_match < 0) {
                gui_message(T(STR_SNAPSHOT_PICK_TITLE),
                            T(STR_SWITCH_REFUSED_NOSNAP));
                screen_snapshot();
                continue;
            }
            if (chosen == g_current_match) {
                gui_message(T(STR_PROFILES_TITLE), T(STR_SNAPSHOT_OK));
                continue;
            }
            char title[256];
            snprintf(title, sizeof(title), "%s: %s",
                     T(STR_SWITCH_CONFIRM_TITLE), p->meta.name);
            if (!gui_confirm(title, T(STR_SWITCH_CONFIRM_BODY),
                             T(STR_YES_SWITCH)))
                continue;
            char err[768] = "";
            gui_progress_draw(0, 1);
            bool ok = switch_to_profile(p, copy_progress_cb, NULL, err,
                                        sizeof(err));
            rescan_all();
            if (ok) {
                if (cap_prune_run("switch") > 0)
                    rescan_all();
                screen_switch_done();
                return;
            }
            gui_message(T(STR_ERROR_TITLE), err);
        }
    }
}

static void screen_plugins(void) {
    const int page = 5;
    ListView view;
    list_view_init(&view);
    MarqueeClock clock;
    marquee_clock_reset(&clock);
    for (;;) {
        static PluginInfo plugins[MAX_PLUGINS];
        int count = plugins_scan(LIVE_KAIHEN, plugins, MAX_PLUGINS);
        list_view_clamp(&view, count, page);
        if (!appletMainLoop())
            return;
        GuiInput in = gui_poll();
        if (in.down & HidNpadButton_B)
            return;
        if (in.nav_dir)
            list_view_move(&view, count, page, in.nav_dir);
        int sel = view.sel;
        int chosen = -1;
        if ((in.down & HidNpadButton_A) && count > 0)
            chosen = sel;
        if (!gui_begin())
            continue;
        gui_background();
        gui_text(120, 190, 38, COL_TEXT, T(STR_PLUGINS_TITLE));
        gui_list_position(count, sel);
        long long elapsed =
            count > 0 ? marquee_clock_ms(&clock, sel, plugins[sel].name)
                      : 0;
        gui_text_wrap(120, 246, 26, COL_AMBER, T(STR_PLUGINS_WARN), 1680, 36,
                      4);
        if (count == 0)
            gui_text(120, 420, 30, COL_SUB, T(STR_NO_PLUGINS));
        for (int i = view.top; i < count && i < view.top + page; i++) {
            char sub[320];
            snprintf(sub, sizeof(sub), "%s  kaihen/%s",
                     plugins[i].layout == PLUGIN_FOLDER
                         ? "folder"
                         : plugins[i].layout == PLUGIN_FLAT ? "flat" : "?",
                     plugins[i].rel);
            const char* badge = plugins[i].layout == PLUGIN_OTHER
                                    ? T(STR_PLUGIN_OTHER)
                                    : plugins[i].enabled ? T(STR_PLUGIN_ON)
                                                         : T(STR_PLUGIN_OFF);
            uint32_t color = plugins[i].layout == PLUGIN_OTHER
                                 ? COL_AMBER
                                 : plugins[i].enabled ? COL_GREEN : COL_FAINT;
            int y = 420 + (i - view.top) * 100;
            gui_row(120, y, 1680, 88, i == sel, plugins[i].name, sub, badge,
                    color, elapsed);
            if (tap_in(&in, 120, y, 1680, 88))
                chosen = i;
        }
        gui_list_scrollbar(420, page * 100 - 12, count, page, view.top);
        gui_footer(T(STR_HINT_LIST));
        gui_end();
        if (chosen >= 0) {
            char err[512] = "";
            if (plugin_toggle(&plugins[chosen], err, sizeof(err))) {
                rescan_all();
                gui_message(T(STR_PLUGINS_TITLE), T(STR_PLUGIN_TOGGLED));
            } else {
                gui_message(T(STR_ERROR_TITLE), err);
            }
        }
    }
}

static void screen_download(void) {
    const int page = 5;
    ListView view;
    list_view_init(&view);
    MarqueeClock clock;
    marquee_clock_reset(&clock);
    bool fetched_all = false;
    for (;;) {
        if (!appletMainLoop())
            return;
        if (!fetched_all) {
            // Fetch latest info once, showing a progress card.
            snprintf(g_progress_label, sizeof(g_progress_label), "%s",
                     T(STR_DOWNLOAD_CHECKING));
            gui_progress_draw(0, 1);
            for (int i = 0; i < SOURCE_COUNT; i++)
                source_fetch(&g_sources[i]);
            fetched_all = true;
        }
        GuiInput in = gui_poll();
        if (in.down & HidNpadButton_B)
            return;
        if (in.nav_dir)
            list_view_move(&view, SOURCE_COUNT, page, in.nav_dir);
        int sel = view.sel;
        int chosen = -1;
        if (in.down & HidNpadButton_A)
            chosen = sel;
        if (!gui_begin())
            continue;
        gui_background();
        gui_text(120, 190, 38, COL_TEXT, T(STR_DOWNLOAD_TITLE));
        gui_list_position(SOURCE_COUNT, sel);
        long long elapsed =
            marquee_clock_ms(&clock, sel, g_sources[sel].profile_id);
        gui_text_wrap(120, 246, 26, COL_AMBER, T(STR_DOWNLOAD_NOTE), 1680, 36,
                      3);
        static const int name_ids[5] = {STR_SRC_OFFICIAL,
                                        STR_SRC_OFFICIAL100,
                                        STR_SRC_SEANHEUC, STR_SRC_OKAIHEN,
                                        STR_SRC_NX2FLOW};
        static const int desc_ids[5] = {STR_SRC_OFFICIAL_DESC,
                                        STR_SRC_OFFICIAL100_DESC,
                                        STR_SRC_SEANHEUC_DESC,
                                        STR_SRC_OKAIHEN_DESC,
                                        STR_SRC_NX2FLOW_DESC};
        for (int i = view.top;
             i < SOURCE_COUNT && i < view.top + page; i++) {
            HenSource* s = &g_sources[i];
            char sub[640];
            if (s->fetched) {
                unsigned long long total = s->base_asset.size +
                                           s->overlay_asset.size;
                if (s->overlay_repo)
                    snprintf(sub, sizeof(sub),
                             "%s / %s %s (%s) + %s (%s) / %.1f MB",
                             T(desc_ids[i]), T(STR_DOWNLOAD_VERSION),
                             s->overlay_tag, s->overlay_date, s->base_tag,
                             s->base_date, total / 1048576.0);
                else
                    snprintf(sub, sizeof(sub), "%s / %s %s (%s) / %.1f MB",
                             T(desc_ids[i]), T(STR_DOWNLOAD_VERSION),
                             s->base_tag, s->base_date, total / 1048576.0);
            } else {
                snprintf(sub, sizeof(sub), "%s / %s", T(desc_ids[i]),
                         s->fetch_err);
            }
            int y = 370 + (i - view.top) * 122;
            gui_row_ex(120, y, 1680, 108, i == sel, T(name_ids[i]), sub,
                       s->fetched ? s->profile_id : NULL, COL_BLUE,
                       family_color(s->family), family_tag(s->family),
                       elapsed);
            if (tap_in(&in, 120, y, 1680, 108))
                chosen = i;
        }
        gui_list_scrollbar(370, page * 122 - 14, SOURCE_COUNT, page,
                           view.top);
        gui_footer(T(STR_HINT_LIST));
        gui_end();
        if (chosen >= 0) {
            HenSource* s = &g_sources[chosen];
            if (!s->fetched) {
                gui_message(T(STR_ERROR_TITLE), s->fetch_err);
                fetched_all = false; // retry fetch next loop
                continue;
            }
            char title[256], body[768];
            snprintf(title, sizeof(title), "%s: %s", T(STR_DOWNLOAD_TITLE),
                     T(name_ids[chosen]));
            snprintf(body, sizeof(body), "%s\n\n%s\n%s %s / %s",
                     T(STR_DOWNLOAD_CONFIRM_BODY), T(desc_ids[chosen]),
                     T(STR_DOWNLOAD_VERSION),
                     s->overlay_repo ? s->overlay_tag : s->base_tag,
                     s->overlay_repo ? s->overlay_date : s->base_date);
            if (!gui_confirm(title, body, T(STR_SELECT)))
                continue;
            char err[768] = "";
            gui_progress_draw(0, 1);
            bool ok = download_source_profile(s, dl_progress_cb, NULL, err,
                                              sizeof(err));
            rescan_all();
            if (ok && cap_prune_run("download") > 0)
                rescan_all();
            if (ok)
                gui_message(T(STR_DOWNLOAD_TITLE), T(STR_DOWNLOAD_DONE));
            else {
                char msg[1024];
                snprintf(msg, sizeof(msg), "%s\n%s", T(STR_DOWNLOAD_FAILED),
                         err);
                gui_message(T(STR_ERROR_TITLE), msg);
            }
        }
    }
}

// Target picker for a plugin download: stored profiles first
// (default), live set last. Returns profile index, -2 for live,
// -1 for cancel.
static int screen_plugin_target(void) {
    int total = g_profile_count + 1;
    const int page = 7;
    ListView view;
    list_view_init(&view);
    MarqueeClock clock;
    marquee_clock_reset(&clock);
    for (;;) {
        if (!appletMainLoop())
            return -1;
        GuiInput in = gui_poll();
        if (in.down & HidNpadButton_B)
            return -1;
        if (in.nav_dir)
            list_view_move(&view, total, page, in.nav_dir);
        list_view_clamp(&view, total, page);
        int sel = view.sel;
        int chosen = -1;
        if (in.down & HidNpadButton_A)
            chosen = sel;
        if (!gui_begin())
            continue;
        gui_background();
        gui_text(120, 190, 38, COL_TEXT, T(STR_PLUGIN_TARGET_TITLE));
        gui_list_position(total, sel);
        long long elapsed = marquee_clock_ms(
            &clock, sel,
            sel < g_profile_count ? g_profiles[sel].id : "live");
        for (int i = view.top; i < total && i < view.top + page; i++) {
            int y = 270 + (i - view.top) * 100;
            if (i < g_profile_count) {
                gui_row_ex(120, y, 1680, 88, i == sel,
                           g_profiles[i].meta.name, g_profiles[i].id,
                           i == g_current_match ? T(STR_MATCHES_CURRENT)
                                                : NULL,
                           COL_BLUE, family_color(g_profiles[i].family),
                           family_tag(g_profiles[i].family), elapsed);
            } else {
                // Live set: amber bar, no family tag (unknown mix).
                gui_row_ex(120, y, 1680, 88, i == sel,
                           T(STR_PLUGIN_TARGET_LIVE), NULL, NULL,
                           COL_AMBER, COL_AMBER, NULL, elapsed);
            }
            if (tap_in(&in, 120, y, 1680, 88))
                chosen = i;
        }
        gui_list_scrollbar(270, page * 100 - 12, total, page, view.top);
        gui_footer(T(STR_HINT_LIST));
        gui_end();
        if (chosen >= 0)
            return chosen < g_profile_count ? chosen : -2;
    }
}

static void screen_plugin_download(void) {
    const int page = 6;
    ListView view;
    list_view_init(&view);
    MarqueeClock clock;
    marquee_clock_reset(&clock);
    bool fetched_all = false;
    for (;;) {
        if (!appletMainLoop())
            return;
        if (!fetched_all) {
            snprintf(g_progress_label, sizeof(g_progress_label), "%s",
                     T(STR_DOWNLOAD_CHECKING));
            gui_progress_draw(0, 1);
            for (int i = 0; i < PLUGIN_SOURCE_COUNT; i++)
                if (g_plugin_sources[i].kind == PLUGIN_SRC_DOWNLOAD)
                    plugin_source_fetch(&g_plugin_sources[i]);
            fetched_all = true;
        }
        GuiInput in = gui_poll();
        if (in.down & HidNpadButton_B)
            return;
        if (in.nav_dir)
            list_view_move(&view, PLUGIN_SOURCE_COUNT, page, in.nav_dir);
        int sel = view.sel;
        int chosen = -1;
        if (in.down & HidNpadButton_A)
            chosen = sel;
        if (!gui_begin())
            continue;
        gui_background();
        gui_text(120, 190, 38, COL_TEXT, T(STR_PLUGIN_DL_TITLE));
        gui_list_position(PLUGIN_SOURCE_COUNT, sel);
        long long elapsed = marquee_clock_ms(
            &clock, sel, g_plugin_sources[sel].display_name);
        gui_text_wrap(120, 246, 26, COL_AMBER, T(STR_PLUGIN_DL_NOTE), 1680,
                      36, 3);
        for (int i = view.top;
             i < PLUGIN_SOURCE_COUNT && i < view.top + page; i++) {
            PluginSource* s = &g_plugin_sources[i];
            char sub[640];
            const char* badge = NULL;
            uint32_t badge_color = COL_BLUE;
            if (s->kind == PLUGIN_SRC_DOWNLOAD && s->fetched) {
                snprintf(sub, sizeof(sub), "%s / %s %s (%s) / %.1f MB",
                         T(s->desc_id), T(STR_DOWNLOAD_LATEST), s->tag,
                         s->date, s->asset.size / 1048576.0);
                badge = s->tag;
            } else if (s->kind == PLUGIN_SRC_DOWNLOAD) {
                snprintf(sub, sizeof(sub), "%s / %s", T(s->desc_id),
                         s->fetch_err);
            } else {
                snprintf(sub, sizeof(sub), "%s", T(s->desc_id));
                badge = s->kind == PLUGIN_SRC_MANUAL
                            ? T(STR_PLUGIN_MANUAL)
                            : T(STR_PLUGIN_UNAVAILABLE);
                badge_color = COL_AMBER;
            }
            int y = 380 + (i - view.top) * 100;
            gui_row(120, y, 1680, 88, i == sel, s->display_name, sub,
                    badge, badge_color, elapsed);
            if (tap_in(&in, 120, y, 1680, 88))
                chosen = i;
        }
        gui_list_scrollbar(380, page * 100 - 12, PLUGIN_SOURCE_COUNT,
                           page, view.top);
        gui_footer(T(STR_HINT_LIST));
        gui_end();
        if (chosen < 0)
            continue;
        PluginSource* s = &g_plugin_sources[chosen];
        if (s->kind != PLUGIN_SRC_DOWNLOAD) {
            gui_message(s->display_name, T(s->desc_id));
            continue;
        }
        if (!s->fetched) {
            gui_message(T(STR_ERROR_TITLE), s->fetch_err);
            fetched_all = false;
            continue;
        }
        int target_idx = screen_plugin_target();
        if (target_idx == -1)
            continue;
        Profile* target = target_idx >= 0 ? &g_profiles[target_idx] : NULL;
        char title[256], body[900];
        snprintf(title, sizeof(title), "%s: %s", T(STR_PLUGIN_DL_TITLE),
                 s->display_name);
        snprintf(body, sizeof(body), "%s\n\n%s\n%s %s (%s) / %s",
                 target ? T(STR_PLUGIN_DL_CONFIRM_BODY)
                        : T(STR_PLUGIN_DL_LIVE_DONE),
                 T(s->desc_id), T(STR_DOWNLOAD_LATEST), s->tag, s->date,
                 target ? target->id : "/kaihen");
        if (!gui_confirm(title, body, T(STR_SELECT)))
            continue;
        char err[768] = "";
        gui_progress_draw(0, 1);
        bool ok = download_plugin(s, target, dl_progress_cb, NULL, err,
                                  sizeof(err));
        rescan_all();
        if (!ok) {
            char msg[1024];
            snprintf(msg, sizeof(msg), "%s\n%s", T(STR_DOWNLOAD_FAILED),
                     err);
            gui_message(T(STR_ERROR_TITLE), msg);
            continue;
        }
        if (target) {
            gui_message(T(STR_PLUGIN_DL_TITLE), T(STR_PLUGIN_DL_DONE));
        } else {
            gui_message(T(STR_PLUGIN_DL_TITLE),
                        T(STR_PLUGIN_DL_LIVE_DONE));
            if (gui_confirm(T(STR_SNAPSHOT_PICK_TITLE),
                            T(STR_SNAPSHOT_PICK_BODY), T(STR_SNAPSHOT_NOW)))
                screen_snapshot();
            rescan_all();
        }
    }
}

static void screen_prev(void) {
    const int page = 6;
    ListView view;
    list_view_init(&view);
    MarqueeClock clock;
    marquee_clock_reset(&clock);
    for (;;) {
        static PrevBackup prevs[MAX_PREV];
        int count = prev_scan(prevs, MAX_PREV);
        list_view_clamp(&view, count, page);
        if (!appletMainLoop())
            return;
        GuiInput in = gui_poll();
        if (in.down & HidNpadButton_B)
            return;
        if (in.nav_dir)
            list_view_move(&view, count, page, in.nav_dir);
        int sel = view.sel;
        int chosen = -1;
        bool delete_sel = false;
        if ((in.down & HidNpadButton_A) && count > 0)
            chosen = sel;
        if ((in.down & HidNpadButton_Minus) && count > 0)
            delete_sel = true;
        if (!gui_begin())
            continue;
        gui_background();
        gui_text(120, 190, 38, COL_TEXT, T(STR_PREV_TITLE));
        gui_list_position(count, sel);
        long long elapsed =
            count > 0 ? marquee_clock_ms(&clock, sel, prevs[sel].stamp)
                      : 0;
        if (count == 0)
            gui_text(120, 280, 30, COL_SUB, T(STR_NO_PREV));
        for (int i = view.top; i < count && i < view.top + page; i++) {
            char sub[512];
            snprintf(sub, sizeof(sub), "kaihen.prev-%s%s", prevs[i].stamp,
                     prevs[i].hbmenu_file[0] ? "  + hbmenu" : "");
            int y = 270 + (i - view.top) * 118;
            gui_row(120, y, 1680, 102, i == sel, prevs[i].stamp, sub, NULL,
                    COL_BLUE, elapsed);
            if (tap_in(&in, 120, y, 1680, 102))
                chosen = i;
        }
        gui_list_scrollbar(270, page * 118 - 16, count, page, view.top);
        char hint[256];
        snprintf(hint, sizeof(hint), "%s   -: %s", T(STR_HINT_LIST),
                 T(STR_DELETE));
        gui_footer(hint);
        gui_end();
        if (delete_sel) {
            if (sel == 0) {
                gui_message(T(STR_DELETE_CONFIRM_TITLE),
                            T(STR_DELETE_REFUSED_NEWEST_PREV));
                continue;
            }
            char title[256], body[768];
            snprintf(title, sizeof(title), "%s: kaihen.prev-%s",
                     T(STR_DELETE_CONFIRM_TITLE), prevs[sel].stamp);
            snprintf(body, sizeof(body), "%s\n\n%s", prevs[sel].kaihen_dir,
                     T(STR_DELETE_CONFIRM_BODY));
            if (!gui_confirm(title, body, T(STR_DELETE)))
                continue;
            PrevBackup del_copy = prevs[sel];
            char err[512] = "";
            bool ok = prev_delete(&del_copy, err, sizeof(err));
            gui_message(ok ? T(STR_DELETE_CONFIRM_TITLE)
                           : T(STR_ERROR_TITLE),
                        ok ? T(STR_DELETE_DONE) : err);
            continue;
        }
        if (chosen >= 0) {
            if (g_current_match < 0) {
                gui_message(T(STR_SNAPSHOT_PICK_TITLE),
                            T(STR_SWITCH_REFUSED_NOSNAP));
                screen_snapshot();
                continue;
            }
            if (!gui_confirm(T(STR_PREV_TITLE),
                             T(STR_PREV_RESTORE_CONFIRM), T(STR_SELECT)))
                continue;
            char err[768] = "";
            bool ok = restore_prev(&prevs[chosen], err, sizeof(err));
            rescan_all();
            if (ok) {
                if (cap_prune_run("restore") > 0)
                    rescan_all();
                screen_switch_done();
                return;
            }
            gui_message(T(STR_ERROR_TITLE), err);
        }
    }
}


// Retention-cap setting (Issue #4): A cycles unlimited/3/5/10.
// Lowering to a finite cap that would delete copies now asks
// first, naming how many; cancelling leaves the setting alone.
#include "filer_part.h"

static void screen_cap(void) {
    MarqueeClock clock;
    marquee_clock_reset(&clock);
    for (;;) {
        if (!appletMainLoop())
            return;
        GuiInput in = gui_poll();
        if (in.down & HidNpadButton_B)
            return;
        bool go = (in.down & HidNpadButton_A) != 0;
        if (!gui_begin())
            continue;
        gui_background();
        gui_text(120, 190, 38, COL_TEXT, T(STR_CAP_TITLE));
        gui_text_wrap(120, 260, 30, COL_SUB, T(STR_CAP_BODY), 1680, 44,
                      6);
        char cur[128];
        if (g_snapshot_cap > 0)
            snprintf(cur, sizeof(cur), "%s: %d", T(STR_MENU_CAP),
                     g_snapshot_cap);
        else
            snprintf(cur, sizeof(cur), "%s: %s", T(STR_MENU_CAP),
                     T(STR_CAP_UNLIMITED));
        gui_row(120, 600, 1680, 92, true, cur, NULL, NULL, COL_BLUE,
                marquee_clock_ms(&clock, 0, cur));
        gui_footer(T(STR_HINT_LIST));
        gui_end();
        if (!go)
            continue;
        int next = cap_next_value(g_snapshot_cap);
        int would_delete = cap_prune_count(next);
        if (would_delete > 0) {
            char body[768];
            snprintf(body, sizeof(body), "%s (%d)\n\n%s",
                     T(STR_MENU_CAP), next, T(STR_CAP_CONFIRM_BODY));
            // Name the count plainly in the title line.
            char title[256];
            snprintf(title, sizeof(title), "%s: %d",
                     T(STR_DELETE_CONFIRM_TITLE), would_delete);
            if (!gui_confirm(title, body, T(STR_SELECT)))
                continue;
        }
        g_snapshot_cap = next;
        config_save();
        log_line("snapshot cap set to %d", g_snapshot_cap);
        if (cap_prune_run("cap setting") > 0)
            rescan_all();
    }
}

static void screen_home(void) {
    int sel = 0;
    static const int menu_ids[] = {STR_MENU_PROFILES, STR_MENU_PLUGINS,
                                   STR_MENU_DOWNLOAD, STR_MENU_PLUGIN_DL,
                                   STR_MENU_PREV, STR_SNAPSHOT_NOW,
                                   STR_MENU_RELOAD, STR_MENU_CAP,
                                   STR_MENU_FILER, STR_FILER_PROTECT,
                                   STR_MENU_LANG};
    const int menu_count = 11;
    MarqueeClock clock;
    marquee_clock_reset(&clock);
    for (;;) {
        if (!appletMainLoop() || g_must_exit_home)
            return;
        GuiInput in = gui_poll();
        if (in.down & HidNpadButton_Plus)
            return;
        if (in.nav_dir)
            sel = (sel + in.nav_dir + menu_count) % menu_count;
        int chosen = -1;
        if (in.down & HidNpadButton_A)
            chosen = sel;
        if (!gui_begin())
            continue;
        gui_background();
        // Current environment card.
        gui_round_rect(120, 178, 1680, 148, 20, COL_CARD);
        gui_round_outline(120, 178, 1680, 148, 20, COL_LINE);
        gui_text(156, 196, 28, COL_FAINT, T(STR_CURRENT));
        gui_text(156, 230, 38, COL_TEXT, guess_text(guess_current_env()));
        char detail[512];
        long long hen_size = path_size(LIVE_KAIHEN "/bin/hen/main");
        snprintf(detail, sizeof(detail),
                 "hen/main: %lld bytes / %d %s / %.1f MB / %s", hen_size,
                 g_current_manifest.count, T(STR_FILES),
                 manifest_total_size(&g_current_manifest) / 1048576.0,
                 g_current_match >= 0
                     ? g_profiles[g_current_match].id
                     : "-");
        gui_text(156, 284, 26, COL_SUB, detail);
        gui_text(120, 338, 28,
                 g_current_match >= 0 ? COL_GREEN : COL_AMBER,
                 g_current_match >= 0 ? T(STR_SNAPSHOT_OK)
                                      : T(STR_SNAPSHOT_MISSING));
        long long elapsed =
            marquee_clock_ms(&clock, sel, T(menu_ids[sel]));
        for (int i = 0; i < menu_count; i++) {
            int y = 376 + i * 56;
            const char* badge = NULL;
            static char badge_buf[48];
            if (i == 0) {
                snprintf(badge_buf, sizeof(badge_buf), "%d",
                         g_profile_count);
                badge = badge_buf;
            } else if (i == 6) {
                badge = g_reload_support == RELOAD_SUPPORTED
                            ? (g_lang ? "supported" : "対応")
                            : (g_lang ? "needs 1.0.0+" : "1.0.0以降");
            } else if (i == 9) {
                badge = g_filer_protect ? T(STR_FILER_PROTECT_ON)
                                        : T(STR_FILER_PROTECT_OFF);
            } else if (i == 7) {
                if (g_snapshot_cap > 0)
                    snprintf(badge_buf, sizeof(badge_buf), "%d",
                             g_snapshot_cap);
                else
                    snprintf(badge_buf, sizeof(badge_buf), "%s",
                             T(STR_CAP_UNLIMITED));
                badge = badge_buf;
            }
            gui_row(120, y, 1680, 48, i == sel, T(menu_ids[i]), NULL,
                    badge, COL_BLUE, elapsed);
            if (tap_in(&in, 120, y, 1680, 48))
                chosen = i;
        }
        gui_footer(T(STR_HINT_HOME));
        gui_end();
        if (chosen >= 0) {
            switch (chosen) {
            case 0: screen_profiles(); break;
            case 1: screen_plugins(); break;
            case 2: screen_download(); break;
            case 3: screen_plugin_download(); break;
            case 4: screen_prev(); break;
            case 5: screen_snapshot(); break;
            case 6: screen_reload(); break;
            case 7: screen_cap(); break;
            case 8: screen_filer(); break;
            case 9: screen_filer_protect(); break;
            case 10:
                g_lang = 1 - g_lang;
                config_save();
                log_line("language set to %s", g_lang ? "en" : "ja");
                break;
            }
            if (g_must_exit_home)
                return;
            rescan_all();
        }
    }
}

int main(void) {
    padConfigureInput(1, HidNpadStyleSet_NpadStandard);
    padInitializeDefault(&g_pad);
    mkdir("sdmc:/switch", 0777);
    mkdirs(BASE_DIR);
    mkdirs(PROFILES_DIR);
    g_log = fopen(LOG_PATH, "a");
    log_line("==== hen-switcher %s started ====", APP_VERSION);
    config_load();
    log_line("language: %s, snapshot cap: %d", g_lang ? "en" : "ja",
             g_snapshot_cap);
    // Open the HEN session first: after a hot reload, sessions
    // from the old HEN (hbmenu's included) are gone.
    hen_probe();

    if (!gui_init() || !gui_font_load()) {
        // Text fallback: explain and wait for exit. (GUI is expected
        // to work; this path only avoids a black screen.)
        log_line("GUI init failed");
        consoleInit(NULL);
        printf("hen-switcher %s\nGUI init failed. See %s\nPress + to exit.\n",
               APP_VERSION, LOG_PATH);
        while (appletMainLoop()) {
            padUpdate(&g_pad);
            if (padGetButtonsDown(&g_pad) & HidNpadButton_Plus)
                break;
            consoleUpdate(NULL);
            svcSleepThread(16 * 1000 * 1000);
        }
        consoleExit(NULL);
        if (g_log)
            fclose(g_log);
        return 1;
    }

    rescan_all();
    log_line("profiles: %d, guess: %s", g_profile_count,
             guess_text(guess_current_env()));
    screen_home();
    if (g_must_exit_home) {
        // A reload replaced HEN/RO: close the whole program to
        // HOME instead of returning to hbmenu.
        __nx_applet_exit_mode = 1;
        if (g_hen.session)
            svcCloseHandle(g_hen.session);
        gui_exit();
        return 0;
    }
    log_line("exited");
    if (g_net_ready) {
        sslExit();
        socketExit();
    }
    if (g_hen.session)
        svcCloseHandle(g_hen.session);
    gui_exit();
    if (g_log)
        fclose(g_log);
    return 0;
}
