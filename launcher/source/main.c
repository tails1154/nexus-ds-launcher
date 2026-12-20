#include <nds.h>
#include <fat.h>
#include <dirent.h>
#include <stdio.h>
#include <string.h>

#define MAX_VIDEOS 32
#define WHITE RGB15(31,31,31)
#define MUTED RGB15(15,18,27)
#define BG RGB15(3,5,12)
#define CYAN RGB15(0,25,31)
#define PINK RGB15(31,5,20)

static PrintConsole bottom;
static char videos[MAX_VIDEOS][128];
static int video_count, selected;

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
    for (int i = 0; i < video_count && i < 4; i++) {
        int y = 72 + i * 25;
        u16 color = i == selected ? PINK : RGB15(8,11,22);
        rect(12, y, 232, 20, color);
        rect(17, y + 4, 12, 12, i == selected ? WHITE : CYAN);
        line(38, y + 6, 170, i == selected ? WHITE : MUTED);
        line(38, y + 12, 110, i == selected ? RGB15(24,24,24) : MUTED);
    }
    if (!video_count) {
        rect(12, 78, 232, 28, RGB15(8,11,22));
        line(24, 88, 145, MUTED);
        line(24, 96, 92, MUTED);
    }
}

static int is_dpg(const char *name) {
    size_t n = strlen(name);
    return n > 4 && (name[n-4] == '.' || name[n-4] == '.') &&
        (name[n-3] == 'd' || name[n-3] == 'D') &&
        (name[n-2] == 'p' || name[n-2] == 'P') &&
        (name[n-1] == 'g' || name[n-1] == 'G');
}

static void scan_videos(void) {
    video_count = 0;
    DIR *dir = opendir("/Videos");
    if (!dir) dir = opendir("/");
    if (!dir) return;
    struct dirent *entry;
    while ((entry = readdir(dir)) && video_count < MAX_VIDEOS) {
        if (entry->d_name[0] == '.' || !is_dpg(entry->d_name)) continue;
        snprintf(videos[video_count++], sizeof(videos[0]), "/Videos/%s", entry->d_name);
    }
    closedir(dir);
}

int main(void) {
    videoSetMode(MODE_5_2D | DISPLAY_BG3_ACTIVE);
    vramSetBankA(VRAM_A_MAIN_BG);
    REG_BG3CNT = BG_BMP16_256x256 | BG_PRIORITY_0;
    videoSetModeSub(MODE_0_2D);
    consoleInit(&bottom, 0, BgType_Text4bpp, BgSize_T_256x256, 31, 0, false, true);
    consoleSelect(&bottom);
    fatInitDefault();
    scan_videos();

    while (1) {
        draw_ui();
        consoleSelect(&bottom);
        consoleClear();
        printf("NEXUS // MEDIA SHELL\n\n");
        printf("DPG LIBRARY   %02d FILE%s\n\n", video_count, video_count == 1 ? "" : "S");
        for (int i = 0; i < video_count && i < 4; i++)
            printf("%c %d  %.27s\n", i == selected ? '>' : ' ', i + 1, videos[i] + (strncmp(videos[i], "/Videos/", 8) == 0 ? 8 : 1));
        printf("\nA  OPEN IN MOONSHELL\nB  RESCAN SD\nSTART  EXIT\n");
        scanKeys();
        int keys = keysDown();
        if (keys & KEY_UP) { if (video_count) selected = (selected + video_count - 1) % video_count; }
        if (keys & KEY_DOWN) { if (video_count) selected = (selected + 1) % video_count; }
        if (keys & KEY_B) { scan_videos(); selected = 0; }
        if (keys & KEY_A) {
            consoleClear();
            printf("MOONSHELL HANDOFF\n\nSelected:\n%s\n\n", video_count ? videos[selected] : "(none)");
            printf("MoonShell 2.10 is the DPG player.\nLaunch moonshl2.nds from your\nflashcart menu, then open this file.\n\nB returns to NEXUS.\n");
            while (1) { scanKeys(); if (keysDown() & KEY_B) break; swiWaitForVBlank(); }
        }
        if (keys & KEY_START) break;
        swiWaitForVBlank();
    }
    return 0;
}
