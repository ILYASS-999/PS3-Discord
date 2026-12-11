#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sysmodule/sysmodule.h>
#include <sysutil/msg.h>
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

static volatile int dialog_action = 0; // 0 = waiting, 1 = yes/send, 2 = next/change, -1 = exit/cancel

static void dialogCallback(msgButton button, void *userdata) {
    switch (button) {
        case MSG_DIALOG_BUTTON_OK:
        case MSG_DIALOG_BUTTON_YES:
            dialog_action = 1;
            break;
        case MSG_DIALOG_BUTTON_NO:
            dialog_action = 2;
            break;
        case MSG_DIALOG_BUTTON_ESCAPE:
        case MSG_DIALOG_BUTTON_NONE:
        default:
            dialog_action = -1;
            break;
    }
    msgDialogAbort();
}

static int showChoiceDialog(const char* message) {
    dialog_action = 0;
    msgType type = (msgType)(MSG_DIALOG_NORMAL | MSG_DIALOG_BTN_TYPE_YESNO | MSG_DIALOG_DISABLE_CANCEL_ON);

    if (msgDialogOpen2(type, message, dialogCallback, NULL, NULL) != 0) {
        return -1;
    }

    while (dialog_action == 0) {
        sysUtilCheckCallback();
        usleep(50000);
    }

    return dialog_action;
}

static void showInfoDialog(const char* message) {
    dialog_action = 0;
    msgType type = (msgType)(MSG_DIALOG_NORMAL | MSG_DIALOG_BTN_TYPE_OK | MSG_DIALOG_DISABLE_CANCEL_ON);

    if (msgDialogOpen2(type, message, dialogCallback, NULL, NULL) != 0) {
        return;
    }

    while (dialog_action == 0) {
        sysUtilCheckCallback();
        usleep(50000);
    }
}

int main(int argc, char *argv[]) {
    sysModuleLoad(SYSMODULE_NET);
    netInitialize();
    ioPadInit(7);

    RpcConfig cfg;
    loadConfig(CONFIG_PATH, &cfg);

    int presetIndex = 0;
    int numPresets = sizeof(PRESET_GAMES) / sizeof(PRESET_GAMES[0]);

    // مزامنة الفهرس الأولي إذا كان عنوان اللعبة محفوظاً مسبقاً
    for (int i = 0; i < numPresets; i++) {
        if (strcmp(cfg.game_title, PRESET_GAMES[i][0]) == 0) {
            presetIndex = i;
            break;
        }
    }

    while (1) {
        char prompt[512];
        snprintf(prompt, sizeof(prompt),
                 "PS3 Discord RPC\n\n"
                 "Game: %s (%s)\n"
                 "Phone Relay: %s:%d\n\n"
                 "YES (X) = Send presence to phone\n"
                 "NO (O)  = Switch to next game",
                 cfg.game_title, cfg.title_id, cfg.relay_ip, cfg.relay_port);

        int res = showChoiceDialog(prompt);

        if (res == 1) {
            // إرسال الحالة إلى الهاتف
            cfg.connected = sendPresenceToRelay(&cfg);
            char statusBox[256];
            if (cfg.connected) {
                snprintf(statusBox, sizeof(statusBox),
                         "Sent successfully!\n\nGame: %s\nPhone: %s:%d",
                         cfg.game_title, cfg.relay_ip, cfg.relay_port);
            } else {
                snprintf(statusBox, sizeof(statusBox),
                         "Connection failed!\n\nCheck Wi-Fi and Phone IP:\n%s:%d",
                         cfg.relay_ip, cfg.relay_port);
            }
            showInfoDialog(statusBox);
        } else if (res == 2) {
            // التبديل إلى اللعبة التالية وحفظها
            presetIndex = (presetIndex + 1) % numPresets;
            snprintf(cfg.game_title, sizeof(cfg.game_title), "%s", PRESET_GAMES[presetIndex][0]);
            snprintf(cfg.title_id, sizeof(cfg.title_id), "%s", PRESET_GAMES[presetIndex][1]);
            saveConfig(CONFIG_PATH, &cfg);
        } else {
            // خروج نظيف عند الضغط على Circle/Escape أو إغلاق النافذة
            break;
        }
    }

    ioPadEnd();
    netDeinitialize();
    return 0;
}
