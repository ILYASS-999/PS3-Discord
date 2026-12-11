#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sysmodule/sysmodule.h>
#include <sysutil/video.h>
#include <rsx/gcm_sys.h>
#include <rsx/rsx.h>
#include <io/pad.h>
#include <net/net.h>
#include <debug.h>
#include "discord_api.h"

#define CONFIG_PATH "/dev_hdd0/game/PS3DRPC01/USRDIR/config.txt"
#define HOST_ADDR_SIZE (1024 * 1024)

static const char* PRESET_GAMES[][2] = {
    {"Test Drive Unlimited 2", "BLUS30562"},
    {"L.A. Noire", "BLUS30554"},
    {"Grand Theft Auto V", "BLES01807"},
    {"Red Dead Redemption", "BLUS30418"},
    {"PS3 XMB Dashboard", "XMB000000"}
};

static void drawScreen(const RpcConfig* cfg, const char* statusMsg) {
    dbgClearScreen();
    dbgFontDrawString(40, 60, "=== PS3 Discord RPC ===");
    dbgFontDrawString(40, 100, "LEFT / RIGHT : Change Game");
    dbgFontDrawString(40, 130, "CROSS (X)    : Send Presence to Phone");
    dbgFontDrawString(40, 160, "START        : Exit");

    char line1[200];
    snprintf(line1, sizeof(line1), "Game     : %s (%s)", cfg->game_title, cfg->title_id);
    dbgFontDrawString(40, 220, line1);

    char line2[160];
    snprintf(line2, sizeof(line2), "Phone IP : %s:%d", cfg->relay_ip, cfg->relay_port);
    dbgFontDrawString(40, 250, line2);

    char line3[160];
    snprintf(line3, sizeof(line3), "Status   : %s", statusMsg);
    dbgFontDrawString(40, 280, line3);

    dbgFontFlush();
}

int main(int argc, char *argv[]) {
    void *host_addr = memalign(1024 * 1024, HOST_ADDR_SIZE);
    gcmContextData *context = NULL;
    videoState state;

    if (host_addr) {
        context = rsxInit(context, 64 * 1024, HOST_ADDR_SIZE, host_addr);
        if (videoGetState(0, 0, &state) == 0) {
            videoConfiguration vconfig;
            memset(&vconfig, 0, sizeof(vconfig));
            vconfig.resolution = state.preferred.resolution;
            vconfig.format = VIDEO_BUFFER_FORMAT_XRGB;
            vconfig.pitch = videoGetPitch(vconfig.resolution, vconfig.format);
            videoConfigure(0, &vconfig, NULL, 0);
            dbgInit(context, vconfig.pitch * 480);
        }
    }

    sysModuleLoad(SYSMODULE_NET);
    netInitialize();
    ioPadInit(7);

    RpcConfig cfg;
    loadConfig(CONFIG_PATH, &cfg);

    int presetIndex = 0;
    int numPresets = sizeof(PRESET_GAMES) / sizeof(PRESET_GAMES[0]);
    char statusMsg[128] = "Ready";

    drawScreen(&cfg, statusMsg);

    padInfo padinfo;
    padData paddata;

    while (1) {
        ioPadGetInfo(&padinfo);
        if (padinfo.status[0]) {
            ioPadGetData(0, &paddata);

            if (paddata.BTN_RIGHT || paddata.BTN_LEFT) {
                if (paddata.BTN_RIGHT) presetIndex = (presetIndex + 1) % numPresets;
                if (paddata.BTN_LEFT) presetIndex = (presetIndex - 1 + numPresets) % numPresets;

                snprintf(cfg.game_title, sizeof(cfg.game_title), "%s", PRESET_GAMES[presetIndex][0]);
                snprintf(cfg.title_id, sizeof(cfg.title_id), "%s", PRESET_GAMES[presetIndex][1]);
                saveConfig(CONFIG_PATH, &cfg);
                snprintf(statusMsg, sizeof(statusMsg), "Saved game selection");
                drawScreen(&cfg, statusMsg);
                usleep(200000);
            }

            if (paddata.BTN_CROSS) {
                cfg.connected = sendPresenceToRelay(&cfg);
                snprintf(statusMsg, sizeof(statusMsg),
                         cfg.connected ? "Sent to phone (OK)" : "Failed to connect to phone");
                drawScreen(&cfg, statusMsg);
                usleep(300000);
            }

            if (paddata.BTN_START) {
                break;
            }
        }
        usleep(50000);
    }

    ioPadEnd();
    netDeinitialize();
    if (host_addr) free(host_addr);
    return 0;
}
