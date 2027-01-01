// filer_part.h - SD file manager (v0.1.8), included once from
// main.c after the GUI helpers. Browse sdmc:/, rename / copy /
// move / delete / create folder.
//
// Safety: paths are confined to sdmc:/ (logic.h filer_* checks).
// The live /kaihen tree, /hbmenu.nro and /switch/hen-switcher
// itself are protected: with protection ON (default, config
// filer_protect=on) delete/move/rename of those is refused;
// with it OFF each operation still needs a strong confirmation
// naming the path. /switch and kaihen-adjacent paths always
// warn. Overwrites always confirm. Copy checks free space.
#ifndef HEN_SWITCHER_FILER_PART_H
#define HEN_SWITCHER_FILER_PART_H

#define FILER_MAX_ENTRIES 2048
#define FILER_PATH_MAX 512

typedef struct {
    char name[256];
    bool is_dir;
    unsigned long long size;
    time_t mtime;
} FilerEntry;

static int filer_entry_cmp(const void* a, const void* b) {
    const FilerEntry* ea = (const FilerEntry*)a;
    const FilerEntry* eb = (const FilerEntry*)b;
    return filer_sort_cmp(ea->is_dir, ea->name, eb->is_dir, eb->name);
}

// List one folder, folders first then name. Returns count, or -1
// when the folder cannot be opened. *truncated: more entries
// existed than FILER_MAX_ENTRIES.
static int filer_scan(const char* dir, FilerEntry* out, bool* truncated) {
    *truncated = false;
    DIR* d = opendir(dir);
    if (!d)
        return -1;
    int count = 0;
    struct dirent* e;
    while ((e = readdir(d)) != NULL) {
        if (strcmp(e->d_name, ".") == 0 || strcmp(e->d_name, "..") == 0)
            continue;
        if (count >= FILER_MAX_ENTRIES) {
            *truncated = true;
            break;
        }
        char full[FILER_PATH_MAX];
        if (snprintf(full, sizeof(full), "%s%s%s", dir,
                     strcmp(dir, "sdmc:/") == 0 ? "" : "/",
                     e->d_name) >= (int)sizeof(full))
            continue;
        struct stat st;
        if (stat(full, &st) != 0)
            continue;
        FilerEntry* fe = &out[count];
        memset(fe, 0, sizeof(*fe));
        snprintf(fe->name, sizeof(fe->name), "%s", e->d_name);
        fe->is_dir = S_ISDIR(st.st_mode);
        fe->size = fe->is_dir ? 0 : (unsigned long long)st.st_size;
        fe->mtime = st.st_mtime;
        count++;
    }
    closedir(d);
    qsort(out, (size_t)count, sizeof(FilerEntry), filer_entry_cmp);
    return count;
}

static void filer_join(char* out, size_t out_size, const char* dir,
                       const char* name) {
    int n = snprintf(out, out_size, "%s%s%s", dir,
                     strcmp(dir, "sdmc:/") == 0 ? "" : "/", name);
    if (n < 0 || n >= (int)out_size)
        out[0] = '\0'; // too long: fails every later path check
}

static void filer_parent(char* out, size_t out_size, const char* dir) {
    snprintf(out, out_size, "%s", dir);
    if (strcmp(out, "sdmc:/") == 0)
        return;
    char* slash = strrchr(out, '/');
    if (!slash || slash == out + 5) // "sdmc:/x" -> root
        snprintf(out, out_size, "sdmc:/");
    else
        *slash = '\0';
}

static void filer_format_size(char* out, size_t out_size,
                              unsigned long long size) {
    if (size < 1024)
        snprintf(out, out_size, "%llu B", size);
    else if (size < 1024ull * 1024)
        snprintf(out, out_size, "%.1f KB", size / 1024.0);
    else if (size < 1024ull * 1024 * 1024)
        snprintf(out, out_size, "%.1f MB", size / 1048576.0);
    else
        snprintf(out, out_size, "%.2f GB", size / 1073741824.0);
}

// Total size + file count under a path (file or folder).
static void filer_tree_stats(const char* path,
                             unsigned long long* bytes, int* files) {
    struct stat st;
    if (stat(path, &st) != 0)
        return;
    if (!S_ISDIR(st.st_mode)) {
        *bytes += (unsigned long long)st.st_size;
        (*files)++;
        return;
    }
    DIR* d = opendir(path);
    if (!d)
        return;
    struct dirent* e;
    while ((e = readdir(d)) != NULL) {
        if (strcmp(e->d_name, ".") == 0 || strcmp(e->d_name, "..") == 0)
            continue;
        char full[FILER_PATH_MAX];
        filer_join(full, sizeof(full), path, e->d_name);
        filer_tree_stats(full, bytes, files);
    }
    closedir(d);
}

// Recursive delete confined to sdmc:/; refuses the root itself.
// Caller has already done protection/warn/confirm checks.
static bool filer_delete_tree(const char* path) {
    if (!filer_path_ok(path) || strcmp(path, "sdmc:/") == 0)
        return false;
    struct stat st;
    if (stat(path, &st) != 0)
        return false;
    if (!S_ISDIR(st.st_mode))
        return unlink(path) == 0;
    DIR* d = opendir(path);
    if (!d)
        return false;
    bool ok = true;
    struct dirent* e;
    while ((e = readdir(d)) != NULL) {
        if (strcmp(e->d_name, ".") == 0 || strcmp(e->d_name, "..") == 0)
            continue;
        if (strchr(e->d_name, '/') || strchr(e->d_name, '\\')) {
            ok = false;
            continue;
        }
        char full[FILER_PATH_MAX];
        filer_join(full, sizeof(full), path, e->d_name);
        if (!filer_delete_tree(full))
            ok = false;
    }
    closedir(d);
    if (rmdir(path) != 0)
        ok = false;
    return ok;
}

static unsigned long long g_filer_copy_done, g_filer_copy_total;

static bool filer_copy_file(const char* src, const char* dest) {
    FILE* in = fopen(src, "rb");
    if (!in)
        return false;
    char tmp[FILER_PATH_MAX + 16];
    snprintf(tmp, sizeof(tmp), "%s.hstmp", dest);
    FILE* out = fopen(tmp, "wb");
    if (!out) {
        fclose(in);
        return false;
    }
    static unsigned char buf[IO_BUF_SIZE];
    size_t n;
    bool ok = true;
    unsigned long long last_draw = 0;
    while ((n = fread(buf, 1, sizeof(buf), in)) > 0) {
        if (fwrite(buf, 1, n, out) != n) {
            ok = false;
            break;
        }
        g_filer_copy_done += n;
        if (g_filer_copy_done - last_draw >= 4ull * 1024 * 1024) {
            last_draw = g_filer_copy_done;
            gui_progress_draw(g_filer_copy_done, g_filer_copy_total);
        }
    }
    if (ferror(in))
        ok = false;
    fclose(in);
    if (fclose(out) != 0)
        ok = false;
    if (!ok) {
        unlink(tmp);
        return false;
    }
    // Destination existence was confirmed by the caller.
    if (path_exists(dest) && !filer_delete_tree(dest)) {
        unlink(tmp);
        return false;
    }
    if (rename(tmp, dest) != 0) {
        unlink(tmp);
        return false;
    }
    return true;
}

static bool filer_copy_tree(const char* src, const char* dest) {
    struct stat st;
    if (stat(src, &st) != 0)
        return false;
    if (!S_ISDIR(st.st_mode))
        return filer_copy_file(src, dest);
    if (mkdir(dest, 0777) != 0 && errno != EEXIST)
        return false;
    DIR* d = opendir(src);
    if (!d)
        return false;
    bool ok = true;
    struct dirent* e;
    while ((e = readdir(d)) != NULL) {
        if (strcmp(e->d_name, ".") == 0 || strcmp(e->d_name, "..") == 0)
            continue;
        char s[FILER_PATH_MAX], t[FILER_PATH_MAX];
        filer_join(s, sizeof(s), src, e->d_name);
        filer_join(t, sizeof(t), dest, e->d_name);
        if (!filer_copy_tree(s, t))
            ok = false;
    }
    closedir(d);
    return ok;
}

// Gate for delete/move/rename of `path`. Returns true when the
// operation may proceed (after any needed confirmation).
static bool filer_gate(const char* path) {
    if (!filer_path_ok(path) || strcmp(path, "sdmc:/") == 0)
        return false;
    if (filer_protected(path)) {
        if (g_filer_protect) {
            gui_message(T(STR_FILER_TITLE), T(STR_FILER_PROTECTED));
            return false;
        }
        char body[1024];
        snprintf(body, sizeof(body), "%s\n\n%s", path,
                 T(STR_FILER_PROTECTED_OFF_CONFIRM));
        return gui_confirm(T(STR_FILER_TITLE), body, T(STR_SELECT));
    }
    if (filer_warn_path(path)) {
        char body[1024];
        snprintf(body, sizeof(body), "%s\n\n%s", path,
                 T(STR_FILER_WARN));
        return gui_confirm(T(STR_FILER_TITLE), body, T(STR_SELECT));
    }
    return true;
}

// System keyboard text input. Returns false on cancel/failure.
static bool filer_keyboard(const char* header, const char* initial,
                           char* out, size_t out_size) {
    SwkbdConfig kbd;
    Result rc = swkbdCreate(&kbd, 0);
    if (R_FAILED(rc)) {
        log_line("filer: swkbdCreate failed 0x%x", rc);
        return false;
    }
    swkbdConfigMakePresetDefault(&kbd);
    swkbdConfigSetHeaderText(&kbd, header);
    if (initial)
        swkbdConfigSetInitialText(&kbd, initial);
    rc = swkbdShow(&kbd, out, out_size);
    swkbdClose(&kbd);
    if (R_FAILED(rc)) {
        log_line("filer: swkbdShow rc=0x%x (cancel?)", rc);
        return false;
    }
    return true;
}

// Family color for known HEN folders at the SD root (display
// only; everything else gets no bar).
static uint32_t filer_family_color(const char* dir, const FilerEntry* e,
                                   const char** tag) {
    *tag = NULL;
    if (strcmp(dir, "sdmc:/") != 0)
        return 0;
    HenFamily fam;
    bool known = true;
    if (strcmp(e->name, "kaihen") == 0)
        fam = FAMILY_OFFICIAL;
    else if (strncmp(e->name, "kaihen.prev-", 12) == 0 ||
             strncmp(e->name, "hbmenu.prev-", 12) == 0)
        fam = FAMILY_OTHER;
    else
        known = false;
    if (!known)
        return 0;
    *tag = family_tag(fam);
    return family_color(fam);
}

// Destination folder picker for copy/move. Starts at `start`;
// A opens a folder, X chooses the current folder, B goes up /
// cancels at the root. Returns false on cancel.
static bool filer_pick_dest(const char* start, char* out,
                            size_t out_size) {
    static FilerEntry entries[FILER_MAX_ENTRIES];
    char dir[FILER_PATH_MAX];
    snprintf(dir, sizeof(dir), "%s", start);
    ListView view;
    list_view_init(&view);
    MarqueeClock clock;
    marquee_clock_reset(&clock);
    for (;;) {
        if (!appletMainLoop())
            return false;
        bool truncated = false;
        int count = filer_scan(dir, entries, &truncated);
        if (count < 0)
            count = 0;
        // Folders only in the picker.
        int dirs = 0;
        for (int i = 0; i < count; i++)
            if (entries[i].is_dir)
                entries[dirs++] = entries[i];
        count = dirs;
        list_view_clamp(&view, count, 8);
        GuiInput in = gui_poll();
        if (in.down & HidNpadButton_B) {
            if (strcmp(dir, "sdmc:/") == 0)
                return false;
            char parent[FILER_PATH_MAX];
            filer_parent(parent, sizeof(parent), dir);
            snprintf(dir, sizeof(dir), "%s", parent);
            list_view_init(&view);
            continue;
        }
        if (in.nav_dir)
            list_view_move(&view, count, 8, in.nav_dir);
        if (in.down & HidNpadButton_X) {
            snprintf(out, out_size, "%s", dir);
            return true;
        }
        int chosen = -1;
        if ((in.down & HidNpadButton_A) && count > 0)
            chosen = view.sel;
        if (!gui_begin())
            continue;
        gui_background();
        gui_text(120, 190, 38, COL_TEXT, T(STR_FILER_PICK_DEST));
        gui_text_clip(120, 238, 30, COL_SUB, dir, 1680);
        gui_list_position(count, view.sel);
        char mkey[FILER_PATH_MAX + 256];
        snprintf(mkey, sizeof(mkey), "%s/%s", dir,
                 count > 0 ? entries[view.sel].name : "");
        long long elapsed =
            count > 0 ? marquee_clock_ms(&clock, view.sel, mkey) : 0;
        for (int i = view.top; i < count && i < view.top + 8; i++) {
            int y = 290 + (i - view.top) * 84;
            gui_row(120, y, 1680, 72, i == view.sel, entries[i].name,
                    NULL, T(STR_FILER_FOLDER), COL_BLUE, elapsed);
            if (tap_in(&in, 120, y, 1680, 72))
                chosen = i;
        }
        gui_list_scrollbar(290, 8 * 84 - 12, count, 8, view.top);
        char hint[256];
        snprintf(hint, sizeof(hint), "X: %s   B: %s",
                 T(STR_FILER_PASTE_HERE), T(STR_BACK));
        gui_footer(hint);
        gui_end();
        if (chosen >= 0 && chosen < count) {
            char next[FILER_PATH_MAX];
            filer_join(next, sizeof(next), dir, entries[chosen].name);
            snprintf(dir, sizeof(dir), "%s", next);
            list_view_init(&view);
        }
    }
}

// Copy or move src (file or folder) into dest_dir. Handles
// overwrite confirm, free-space check (copy), progress, and
// same-folder / into-itself refusals.
static bool filer_copy_or_move(const char* src, const char* name,
                               const char* dest_dir, bool move) {
    char dest[FILER_PATH_MAX];
    filer_join(dest, sizeof(dest), dest_dir, name);
    if (strcmp(dest, src) == 0) {
        gui_message(T(STR_FILER_TITLE), T(STR_FILER_EXISTS));
        return false;
    }
    if (path_is_dir(src) && filer_within(src, dest)) {
        gui_message(T(STR_FILER_TITLE), T(STR_FILER_FAILED));
        log_line("filer: refused move/copy into itself: %s -> %s", src,
                 dest);
        return false;
    }
    if (filer_protected(dest) && g_filer_protect) {
        gui_message(T(STR_FILER_TITLE), T(STR_FILER_PROTECTED));
        return false;
    }
    if (path_exists(dest)) {
        char body[1024];
        snprintf(body, sizeof(body), "%s\n\n%s", dest,
                 T(STR_FILER_OVERWRITE));
        if (!gui_confirm(T(STR_FILER_TITLE), body, T(STR_SELECT)))
            return false;
    }
    unsigned long long bytes = 0;
    int files = 0;
    filer_tree_stats(src, &bytes, &files);
    if (!move) {
        unsigned long long free_bytes = 0;
        if (free_space_bytes(&free_bytes) && bytes > free_bytes) {
            char body[512], need[64], have[64];
            filer_format_size(need, sizeof(need), bytes);
            filer_format_size(have, sizeof(have), free_bytes);
            snprintf(body, sizeof(body), "%s: %s / %s: %s", need,
                     T(STR_FILER_FOLDER), have, T(STR_FILER_FREE));
            gui_message(T(STR_FILER_TITLE), body);
            return false;
        }
    }
    log_line("filer: %s %s -> %s (%llu bytes, %d files)",
             move ? "move" : "copy", src, dest, bytes, files);
    // Fast path: rename within the card.
    if (move && !path_exists(dest) && rename(src, dest) == 0)
        return true;
    snprintf(g_progress_label, sizeof(g_progress_label), "%s", name);
    g_filer_copy_done = 0;
    g_filer_copy_total = bytes;
    gui_progress_draw(0, bytes);
    bool ok = filer_copy_tree(src, dest);
    if (ok && move)
        ok = filer_delete_tree(src);
    log_line("filer: %s %s", move ? "move" : "copy",
             ok ? "complete" : "FAILED");
    return ok;
}

// Operations menu for one entry. Returns true when the listing
// should be refreshed.
static bool filer_ops(const char* dir, const FilerEntry* e) {
    char path[FILER_PATH_MAX];
    filer_join(path, sizeof(path), dir, e->name);
    static const int op_ids[] = {STR_FILER_RENAME, STR_FILER_COPY,
                                 STR_FILER_MOVE, STR_FILER_DELETE};
    int sel = 0;
    MarqueeClock clock;
    marquee_clock_reset(&clock);
    for (;;) {
        if (!appletMainLoop())
            return false;
        GuiInput in = gui_poll();
        if (in.down & HidNpadButton_B)
            return false;
        if (in.nav_dir)
            sel = (sel + in.nav_dir + 4) % 4;
        int chosen = -1;
        if (in.down & HidNpadButton_A)
            chosen = sel;
        if (!gui_begin())
            continue;
        gui_background();
        gui_text(120, 190, 38, COL_TEXT, T(STR_FILER_OPS_TITLE));
        gui_text_clip(120, 238, 30, COL_SUB, path, 1680);
        long long elapsed =
            marquee_clock_ms(&clock, sel, T(op_ids[sel]));
        for (int i = 0; i < 4; i++) {
            int y = 320 + i * 96;
            gui_row(120, y, 1680, 84, i == sel, T(op_ids[i]), NULL,
                    NULL, i == 3 ? COL_ACCENT : COL_BLUE, elapsed);
            if (tap_in(&in, 120, y, 1680, 84))
                chosen = i;
        }
        gui_footer(T(STR_HINT_LIST));
        gui_end();
        if (chosen < 0)
            continue;
        if (!filer_gate(path))
            return false;
        bool ok = false;
        if (chosen == 0) { // rename
            char new_name[256];
            if (!filer_keyboard(T(STR_FILER_NAME_PROMPT), e->name,
                                new_name, sizeof(new_name)))
                return false;
            if (!filer_name_ok(new_name) ||
                strcmp(new_name, e->name) == 0) {
                gui_message(T(STR_FILER_TITLE), T(STR_FILER_FAILED));
                return false;
            }
            char dest[FILER_PATH_MAX];
            filer_join(dest, sizeof(dest), dir, new_name);
            if (path_exists(dest)) {
                gui_message(T(STR_FILER_TITLE), T(STR_FILER_EXISTS));
                return false;
            }
            log_line("filer: rename %s -> %s", path, dest);
            ok = rename(path, dest) == 0;
        } else if (chosen == 1 || chosen == 2) { // copy / move
            char dest_dir[FILER_PATH_MAX];
            if (!filer_pick_dest(dir, dest_dir, sizeof(dest_dir)))
                return false;
            ok = filer_copy_or_move(path, e->name, dest_dir,
                                    chosen == 2);
        } else { // delete
            unsigned long long bytes = 0;
            int files = 0;
            filer_tree_stats(path, &bytes, &files);
            char size[64], body[1200];
            filer_format_size(size, sizeof(size), bytes);
            snprintf(body, sizeof(body),
                     "%s\n%s / %d %s\n\n%s", path, size, files,
                     T(STR_FILES), T(STR_DELETE_CONFIRM_BODY));
            if (!gui_confirm(T(STR_DELETE_CONFIRM_TITLE), body,
                             T(STR_FILER_DELETE)))
                return false;
            log_line("filer: delete %s (%llu bytes)", path, bytes);
            ok = filer_delete_tree(path);
        }
        gui_message(T(STR_FILER_TITLE),
                    ok ? T(STR_FILER_DONE) : T(STR_FILER_FAILED));
        return true;
    }
}

static void screen_filer(void) {
    static FilerEntry entries[FILER_MAX_ENTRIES];
    char dir[FILER_PATH_MAX] = "sdmc:/";
    ListView view;
    list_view_init(&view);
    MarqueeClock clock;
    marquee_clock_reset(&clock);
    const int page = 7;
    for (;;) {
        if (!appletMainLoop() || g_must_exit_home)
            return;
        bool truncated = false;
        int count = filer_scan(dir, entries, &truncated);
        if (count < 0)
            count = 0;
        list_view_clamp(&view, count, page);
        GuiInput in = gui_poll();
        if (in.down & HidNpadButton_B) {
            if (strcmp(dir, "sdmc:/") == 0)
                return;
            char parent[FILER_PATH_MAX];
            filer_parent(parent, sizeof(parent), dir);
            snprintf(dir, sizeof(dir), "%s", parent);
            list_view_init(&view);
            continue;
        }
        if (in.nav_dir)
            list_view_move(&view, count, page, in.nav_dir);
        int chosen = -1;
        bool ops = false, new_folder = false;
        if ((in.down & HidNpadButton_A) && count > 0)
            chosen = view.sel;
        if ((in.down & HidNpadButton_X) && count > 0)
            ops = true;
        if (in.down & HidNpadButton_Y)
            new_folder = true;
        if (!gui_begin())
            continue;
        gui_background();
        gui_text(120, 186, 38, COL_TEXT, T(STR_FILER_TITLE));
        gui_text_clip(120, 232, 30, COL_SUB, dir, 1100);
        unsigned long long free_bytes = 0;
        if (free_space_bytes(&free_bytes)) {
            char fbuf[128], fsize[64];
            filer_format_size(fsize, sizeof(fsize), free_bytes);
            snprintf(fbuf, sizeof(fbuf), "%s: %s", T(STR_FILER_FREE),
                     fsize);
            gui_text(1800 - gui_text_width(fbuf, 26), 236, 26,
                     COL_FAINT, fbuf);
        }
        gui_list_position(count, view.sel);
        char mkey[FILER_PATH_MAX + 256];
        snprintf(mkey, sizeof(mkey), "%s/%s", dir,
                 count > 0 ? entries[view.sel].name : "");
        long long elapsed =
            count > 0 ? marquee_clock_ms(&clock, view.sel, mkey) : 0;
        if (count == 0)
            gui_text(120, 320, 30, COL_AMBER, T(STR_FILER_EMPTY));
        for (int i = view.top; i < count && i < view.top + page; i++) {
            const FilerEntry* e = &entries[i];
            char sub[256], size[64], date[64] = "";
            if (e->is_dir)
                snprintf(sub, sizeof(sub), "%s", T(STR_FILER_FOLDER));
            else {
                filer_format_size(size, sizeof(size), e->size);
                struct tm tmv;
                localtime_r(&e->mtime, &tmv);
                snprintf(date, sizeof(date), "%04d-%02d-%02d %02d:%02d",
                         tmv.tm_year + 1900, tmv.tm_mon + 1,
                         tmv.tm_mday, tmv.tm_hour, tmv.tm_min);
                snprintf(sub, sizeof(sub), "%s  %s", size, date);
            }
            const char* tag = NULL;
            uint32_t fam = filer_family_color(dir, e, &tag);
            int y = 284 + (i - view.top) * 100;
            gui_row_ex(120, y, 1680, 88, i == view.sel, e->name, sub,
                       NULL, COL_BLUE, fam, tag, elapsed);
            if (tap_in(&in, 120, y, 1680, 88))
                chosen = i;
        }
        gui_list_scrollbar(284, page * 100 - 12, count, page, view.top);
        char hint[384];
        snprintf(hint, sizeof(hint), "%s   %s", T(STR_FILER_HINT),
                 g_filer_protect ? T(STR_FILER_PROTECT_ON)
                                 : T(STR_FILER_PROTECT_OFF));
        gui_footer(hint);
        gui_end();

        if (new_folder) {
            char name[256];
            if (filer_keyboard(T(STR_FILER_FOLDER_PROMPT), "",
                               name, sizeof(name))) {
                if (!filer_name_ok(name)) {
                    gui_message(T(STR_FILER_TITLE),
                                T(STR_FILER_FAILED));
                } else {
                    char dest[FILER_PATH_MAX];
                    filer_join(dest, sizeof(dest), dir, name);
                    if (path_exists(dest))
                        gui_message(T(STR_FILER_TITLE),
                                    T(STR_FILER_EXISTS));
                    else if (mkdir(dest, 0777) == 0) {
                        log_line("filer: mkdir %s", dest);
                        gui_message(T(STR_FILER_TITLE),
                                    T(STR_FILER_DONE));
                    } else
                        gui_message(T(STR_FILER_TITLE),
                                    T(STR_FILER_FAILED));
                }
            }
            continue;
        }
        if (ops && count > 0) {
            static FilerEntry entry_copy;
            entry_copy = entries[view.sel];
            filer_ops(dir, &entry_copy);
            continue;
        }
        if (chosen >= 0 && chosen < count && entries[chosen].is_dir) {
            char next[FILER_PATH_MAX];
            filer_join(next, sizeof(next), dir, entries[chosen].name);
            if (filer_path_ok(next)) {
                snprintf(dir, sizeof(dir), "%s", next);
                list_view_init(&view);
            }
        }
    }
}

// Protection toggle screen (settings). Default ON.
static void screen_filer_protect(void) {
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
        gui_text(120, 190, 38, COL_TEXT, T(STR_FILER_PROTECT));
        gui_text_wrap(120, 260, 30, COL_SUB,
                      T(STR_FILER_PROTECT_BODY), 1680, 44, 6);
        gui_row(120, 600, 1680, 92, true,
                g_filer_protect ? T(STR_FILER_PROTECT_ON)
                                : T(STR_FILER_PROTECT_OFF),
                NULL, NULL, g_filer_protect ? COL_GREEN : COL_ACCENT,
                marquee_clock_ms(&clock, 0,
                                 g_filer_protect
                                     ? T(STR_FILER_PROTECT_ON)
                                     : T(STR_FILER_PROTECT_OFF)));
        gui_footer(T(STR_HINT_LIST));
        gui_end();
        if (!go)
            continue;
        if (g_filer_protect) {
            // Turning protection OFF needs a strong confirm.
            if (!gui_confirm(T(STR_FILER_PROTECT),
                             T(STR_FILER_PROTECT_BODY),
                             T(STR_SELECT)))
                continue;
        }
        g_filer_protect = !g_filer_protect;
        config_save();
        log_line("filer protection set to %s",
                 g_filer_protect ? "on" : "off");
    }
}

#endif // HEN_SWITCHER_FILER_PART_H
