#pragma once

#include <string>
#include <unordered_map>
#include <chrono>
#include <winsock2.h>

struct MayhemChatConfig {
    bool pluginEnabled = true;
    bool enableCrossServerChat = true;
    bool enableDiscordRelay = true;
    bool enableAdminChat = true;
    bool enableAntiSpam = true;
    int antiSpamSeconds = 3;
    std::string serverId = "unknown";
    std::string serverName = "Unknown Server";
    std::string clusterName = "Mayhem ASA Cluster";
    std::string relayHost = "127.0.0.1";
    int relayUdpPort = 7789;
    std::string sharedSecret = "CHANGE_THIS_SECRET";
};

class MayhemChat {
public:
    bool Load();
    void Unload();
    void Reload();

    void OnPlayerChat(const std::string& playerId, const std::string& playerName, const std::string& message);
    void OnAdminChat(const std::string& playerId, const std::string& playerName, const std::string& message);
    void OnPlayerJoinLeave(const std::string& playerId, const std::string& playerName, bool joined);
    void TickRelayReceive();

private:
    MayhemChatConfig config_;
    SOCKET socket_ = INVALID_SOCKET;
    sockaddr_in relayAddr_{};
    std::unordered_map<std::string, std::chrono::steady_clock::time_point> lastChat_;

    bool LoadConfig();
    bool OpenSocket();
    void CloseSocket();
    bool IsSpam(const std::string& playerId);
    bool IsFiltered(const std::string& message);
    void SendRelayPacket(const std::string& type, const std::string& playerId, const std::string& playerName, const std::string& message);
    void HandleRelayPacket(const std::string& json);
    void SendGameMessage(const std::string& text);
};

extern MayhemChat g_MayhemChat;
