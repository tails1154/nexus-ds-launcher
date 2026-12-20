#include <nds.h>
#include <dswifi9.h>
#include <fat.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <stdio.h>
#include <string.h>

#define HOST "tails1154.com"
#define PORT 9782
#define PATH "/nexus.nds"
#define CHUNK 4096

static PrintConsole top, bottom;

static void screen(const char *title, const char *detail) {
    consoleSelect(&top); consoleClear(); printf("NEXUS UPDATE\n\n%s\n\n%s\n", title, detail);
    consoleSelect(&bottom); consoleClear();
}

static int recv_some(int fd, char *buf, int cap) { return recv(fd, buf, cap, 0); }

static int download_file(const char *path, const char *output) {
    struct sockaddr_in addr;
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) return 0;
    memset(&addr, 0, sizeof(addr)); addr.sin_family = AF_INET; addr.sin_port = htons(PORT);
    if (!inet_aton("104.56.60.214", &addr.sin_addr) || connect(fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) { closesocket(fd); return 0; }
    char request[256];
    snprintf(request, sizeof(request), "GET %s HTTP/1.1\r\nHost: tails1154.com\r\nConnection: close\r\nUser-Agent: NEXUS-DS\r\n\r\n", path);
    if (send(fd, request, strlen(request), 0) < 0) { closesocket(fd); return 0; }
    char header[8192]; int used = 0, body_offset = -1, content_length = -1;
    while (used < (int)sizeof(header) - 1 && body_offset < 0) {
        int n = recv_some(fd, header + used, sizeof(header) - 1 - used);
        if (n <= 0) { closesocket(fd); return 0; }
        used += n; header[used] = 0;
        char *end = strstr(header, "\r\n\r\n");
        if (end) body_offset = (int)(end - header) + 4;
    }
    if (strncmp(header, "HTTP/1.1 200", 12) && strncmp(header, "HTTP/1.0 200", 12)) { closesocket(fd); return 0; }
    char *length = strstr(header, "Content-Length:");
    if (length) sscanf(length + 15, "%d", &content_length);
    FILE *out = fopen(output, "wb");
    if (!out) { closesocket(fd); return 0; }
    int received = 0, last_percent = -1;
    if (used > body_offset) { int n = used - body_offset; fwrite(header + body_offset, 1, n, out); received += n; }
    char buffer[CHUNK];
    while (1) {
        int n = recv_some(fd, buffer, sizeof(buffer));
        if (n == 0) break;
        if (n < 0) { fclose(out); closesocket(fd); remove(output); return 0; }
        fwrite(buffer, 1, n, out); received += n;
        char progress[64];
        int percent = content_length > 0 ? received * 100 / content_length : -1;
        if (content_length > 0 && percent == last_percent) { swiWaitForVBlank(); continue; }
        last_percent = percent;
        if (content_length > 0) snprintf(progress, sizeof(progress), "%d%%  %d / %d KB", percent, received / 1024, content_length / 1024);
        else snprintf(progress, sizeof(progress), "%d KB received", received / 1024);
        consoleSelect(&top);
        top.cursorX = 0;
        top.cursorY = 5;
        printf("%-31s", progress);
        swiWaitForVBlank();
    }
    fclose(out); closesocket(fd); return received > 0;
}

int main(void) {
    videoSetMode(MODE_0_2D); videoSetModeSub(MODE_0_2D);
    consoleInit(&top, 0, BgType_Text4bpp, BgSize_T_256x256, 31, 0, false, true);
    consoleInit(&bottom, 0, BgType_Text4bpp, BgSize_T_256x256, 31, 0, false, true);
    screen("STARTING", "Initializing SD and Wi-Fi...");
    if (!fatInitDefault()) { screen("ERROR", "SD card filesystem unavailable."); while (1) swiWaitForVBlank(); }
    if (!Wifi_InitDefault(WFC_CONNECT)) { screen("ERROR", "Wi-Fi initialization failed.\nCheck firmware settings."); while (1) swiWaitForVBlank(); }
    screen("CONNECTING", "tails1154.com:9782");
    screen("DOWNLOADING FILE 1/3", "Fetching /nexus.nds...");
    int ok = download_file("/nexus.nds", "/nexus.nds");
    if (ok) {
        screen("DOWNLOADING FILE 2/3", "Fetching /moonshl2.nds...");
        ok = download_file("/moonshl2.nds", "/moonshl2.nds");
    }
    if (ok) {
        screen("DOWNLOADING FILE 3/3", "Fetching nds-bootstrap...");
        ok = download_file("/nds-bootstrap-hb-release.nds", "/_nds/nds-bootstrap-hb-release.nds");
    }
    screen(ok ? "UPDATE COMPLETE" : "UPDATE FAILED", ok ? "NEXUS, MoonShell, and nds-bootstrap\nsaved to the SD card.\nPress START to exit." : "A required file failed.\nPress START to exit.");
    while (1) { scanKeys(); if (keysDown() & KEY_START) return 0; swiWaitForVBlank(); }
}
