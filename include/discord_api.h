#ifndef DISCORD_API_H
#define DISCORD_API_H

#include <stdbool.h>

typedef struct {
    char relay_ip[64];
    int relay_port;
    char game_title[128];
    char title_id[16];
    bool connected;
} RpcConfig;

void loadConfig(const char* path, RpcConfig* cfg);
void saveConfig(const char* path, const RpcConfig* cfg);
bool sendPresenceToRelay(const RpcConfig* cfg);

#endif

