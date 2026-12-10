#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include "discord_api.h"

void loadConfig(const char* path, RpcConfig* cfg) {
    snprintf(cfg->relay_ip, sizeof(cfg->relay_ip), "192.168.1.100");
    cfg->relay_port = 8765;
    snprintf(cfg->game_title, sizeof(cfg->game_title), "PS3 XMB Dashboard");
    snprintf(cfg->title_id, sizeof(cfg->title_id), "XMB000000");
    cfg->connected = false;

    FILE* f = fopen(path, "r");
    if (!f) return;

    char line[256];
    while (fgets(line, sizeof(line), f)) {
        line[strcspn(line, "\r\n")] = 0;
        if (strncmp(line, "IP=", 3) == 0) {
            snprintf(cfg->relay_ip, sizeof(cfg->relay_ip), "%s", line + 3);
        } else if (strncmp(line, "PORT=", 5) == 0) {
            cfg->relay_port = atoi(line + 5);
        } else if (strncmp(line, "GAME=", 5) == 0) {
            snprintf(cfg->game_title, sizeof(cfg->game_title), "%s", line + 5);
        } else if (strncmp(line, "TITLE_ID=", 9) == 0) {
            snprintf(cfg->title_id, sizeof(cfg->title_id), "%s", line + 9);
        }
    }
    fclose(f);
}

void saveConfig(const char* path, const RpcConfig* cfg) {
    FILE* f = fopen(path, "w");
    if (!f) return;
    fprintf(f, "IP=%s\nPORT=%d\nGAME=%s\nTITLE_ID=%s\n",
            cfg->relay_ip, cfg->relay_port, cfg->game_title, cfg->title_id);
    fclose(f);
}

bool sendPresenceToRelay(const RpcConfig* cfg) {
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) return false;

    struct sockaddr_in serv_addr;
    memset(&serv_addr, 0, sizeof(serv_addr));
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(cfg->relay_port);

    if (inet_pton(AF_INET, cfg->relay_ip, &serv_addr.sin_addr) <= 0) {
        close(sock);
        return false;
    }

    if (connect(sock, (struct sockaddr*)&serv_addr, sizeof(serv_addr)) < 0) {
        close(sock);
        return false;
    }

    char body[512];
    snprintf(body, sizeof(body),
             "{\"platform\":\"PlayStation 3\",\"title_id\":\"%s\",\"game\":\"%s\"}",
             cfg->title_id, cfg->game_title);

    char request[1024];
    snprintf(request, sizeof(request),
             "POST /presence HTTP/1.1\r\n"
             "Host: %s:%d\r\n"
             "Content-Type: application/json\r\n"
             "Content-Length: %d\r\n"
             "Connection: close\r\n\r\n%s",
             cfg->relay_ip, cfg->relay_port, (int)strlen(body), body);

    send(sock, request, strlen(request), 0);
    close(sock);
    return true;
}
