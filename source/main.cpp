#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sysmodule/sysmodule.h>
#include <io/pad.h>
#include <net/net.h>
#include "discord_api.h"

#define CONFIG_PATH "/dev_hdd0/game/PS3DRPC01/USRDIR/config.txt"

static const char* PRESET_GAMES[][2] = {
    {"Test Drive Unlimited 2", "BLUS30562"},
    {"L.A. Noire", "BLUS30554"},
    {"Grand Theft Auto V", "BLES01807"},
    {"Red Dead Redemption", "BLUS30418"},
    {"PS3 XMB Dashboard", "XMB000000"}
};

static void printStatus(const RpcConfig* cfg, const char* statusMsg) {
    printf("\n=== PS3 Discord RPC ===\n");
    printf("Game     : %s (%s)\n", cfg->game_title, cfg->title_id);
    printf("Phone IP : %s:%d\n", cfg->relay_ip, cfg->relay_port);
    printf("Status   : %s\n", statusMsg);
    printf("LEFT/RIGHT: Game | X: Send | START: Exit\n");
    fflush(stdout);
}

int main(int argc, char *argv[]) {
    sysModuleLoad(SYSMODULE_NET);
    netInitialize();
    ioPadInit(7);

    RpcConfig cfg;
    loadConfig(CONFIG_PATH, &cfg);

    int presetIndex = 0;
    int numPresets = sizeof(PRESET_GAMES) / sizeof(PRESET_GAMES[0]);
    char statusMsg[128] = "Ready";

    printStatus(&cfg, statusMsg);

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
                printStatus(&cfg, statusMsg);
                usleep(200000);
            }

            if (paddata.BTN_CROSS) {
                cfg.connected = sendPresenceToRelay(&cfg);
                snprintf(statusMsg, sizeof(statusMsg),
                         cfg.connected ? "Sent to phone (OK)" : "Failed to connect to phone");
                printStatus(&cfg, statusMsg);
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
    return 0;
}
