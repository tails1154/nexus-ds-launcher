#include <nds.h>
#include <fat.h>
#include <dirent.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#define MAX_ENTRIES 64
#define WHITE RGB15(31,31,31)
#define MUTED RGB15(15,18,27)
#define BG RGB15(3,5,12)
#define CYAN RGB15(0,25,31)
#define PINK RGB15(31,5,20)

static PrintConsole bottom;
static char entries[MAX_ENTRIES][256];
static int entry_count, selected;

static void rect(int x, int y, int w, int h, u16 color) {
    u16 *vram = BG_GFX;
    for (int yy = y; yy < y + h; yy++)
        for (int xx = x; xx < x + w; xx++) vram[yy * 256 + xx] = color;
}

static void line(int x, int y, int w, u16 color) { rect(x, y, w, 2, color); }

static void draw_ui(void) {
    rect(0, 0, 256, 192, BG);
    rect(0, 0, 256, 7, CYAN);
    rect(0, 185, 256, 7, PINK);
    rect(12, 19, 232, 42, RGB15(7,12,27));
    rect(12, 19, 5, 42, CYAN);
    rect(23, 30, 10, 10, CYAN);
    rect(27, 26, 3, 18, WHITE);
    rect(23, 33, 11, 3, WHITE);
    rect(42, 27, 190, 2, CYAN);
    rect(42, 33, 145, 2, WHITE);
    rect(42, 41, 175, 2, MUTED);
    for (int i = 0; i < entry_count && i < 4; i++) {
        int y = 72 + i * 25;
        u16 color = i == selected ? PINK : RGB15(8,11,22);
        rect(12, y, 232, 20, color);
        rect(17, y + 4, 12, 12, i == selected ? WHITE : CYAN);
        line(38, y + 6, 170, i == selected ? WHITE : MUTED);
        line(38, y + 12, 110, i == selected ? RGB15(24,24,24) : MUTED);
    }
    if (!entry_count) {
        rect(12, 78, 232, 28, RGB15(8,11,22));
        line(24, 88, 145, MUTED);
        line(24, 96, 92, MUTED);
    }
}

static int is_supported(const char *name) {
    size_t n = strlen(name);
    if (n < 4 || name[n-4] != '.') return 0;
    return (((name[n-3] == 'd' || name[n-3] == 'D') &&
        (name[n-2] == 'p' || name[n-2] == 'P') &&
        (name[n-1] == 'g' || name[n-1] == 'G')) ||
        ((name[n-3] == 'n' || name[n-3] == 'N') &&
         (name[n-2] == 'd' || name[n-2] == 'D') &&
         (name[n-1] == 's' || name[n-1] == 'S')));
}

static void scan_folder(const char *path, int depth) {
    if (depth > 8 || entry_count >= MAX_ENTRIES) return;
    DIR *dir = opendir(path);
    if (!dir) return;
    struct dirent *entry;
    while ((entry = readdir(dir)) && entry_count < MAX_ENTRIES) {
        if (entry->d_name[0] == '.') continue;
        char full[256];
        snprintf(full, sizeof(full), "%s/%s", path, entry->d_name);
        DIR *child = opendir(full);
        if (child) {
            closedir(child);
            scan_folder(full, depth + 1);
        } else if (is_supported(entry->d_name)) {
            strncpy(entries[entry_count], full, sizeof(entries[0]) - 1);
            entries[entry_count][sizeof(entries[0]) - 1] = 0;
            entry_count++;
        }
    }
    closedir(dir);
}

static void scan_entries(void) {
    entry_count = 0;
    scan_folder("/roms", 0);
    scan_folder("/Videos", 0);
}

static int is_nds_path(const char *path) {
    size_t n = strlen(path);
    return n > 4 && path[n-4] == '.' && path[n-3] == 'n' && path[n-2] == 'd' && path[n-1] == 's';
}

static int prepare_bootstrap(const char *rom) {
    mkdir("/_nds", 0777);
    FILE *cfg = fopen("/_nds/nds-bootstrap.ini", "wb");
    if (!cfg) return 0;
    fprintf(cfg, "[NDS-BOOTSTRAP]\nNDS_PATH = fat:%s\nSAV_PATH = fat:%s.sav\nDEBUG = 0\n", rom, rom);
    fclose(cfg);
    return 1;
}

int main(void) {
    videoSetMode(MODE_5_2D | DISPLAY_BG3_ACTIVE);
    vramSetBankA(VRAM_A_MAIN_BG);
    REG_BG3CNT = BG_BMP16_256x256 | BG_PRIORITY_0;
    videoSetModeSub(MODE_0_2D);
    consoleInit(&bottom, 0, BgType_Text4bpp, BgSize_T_256x256, 31, 0, false, true);
    consoleSelect(&bottom);
    fatInitDefault();
    scan_entries();

    while (1) {
        draw_ui();
        consoleSelect(&bottom);
        consoleClear();
        printf("NEXUS // MEDIA SHELL\n\n");
        printf("ROM / DPG LIBRARY   %02d FILE%s\n\n", entry_count, entry_count == 1 ? "" : "S");
        for (int i = 0; i < entry_count && i < 4; i++)
            printf("%c %d  %.27s\n", i == selected ? '>' : ' ', i + 1, entries[i]);
        printf("\nA  OPEN / LOAD\nB  RESCAN SD\nSTART  EXIT\n");
        scanKeys();
        int keys = keysDown();
        if (keys & KEY_UP) { if (entry_count) selected = (selected + entry_count - 1) % entry_count; }
        if (keys & KEY_DOWN) { if (entry_count) selected = (selected + 1) % entry_count; }
        if (keys & KEY_B) { scan_entries(); selected = 0; }
        if (keys & KEY_A) {
            consoleClear();
            printf("LOAD HANDOFF\n\nSelected:\n%s\n\n", entry_count ? entries[selected] : "(none)");
            if (entry_count && is_nds_path(entries[selected])) {
                printf("Preparing nds-bootstrap...\n\n");
                if (prepare_bootstrap(entries[selected])) printf("Config written to:\n/_nds/nds-bootstrap.ini\n\nPlace nds-bootstrap-hb-release.nds\nin /_nds/ and launch it.\n");
                else printf("Could not write bootstrap config.\n");
            } else {
                printf("MoonShell 2.10 is the DPG player.\nLaunch moonshl2.nds from your\nflashcart menu, then open this file.\n");
            }
            printf("\nB returns to NEXUS.\n");
            while (1) { scanKeys(); if (keysDown() & KEY_B) break; swiWaitForVBlank(); }
        }
        if (keys & KEY_START) break;
        swiWaitForVBlank();
    }
    return 0;
}
