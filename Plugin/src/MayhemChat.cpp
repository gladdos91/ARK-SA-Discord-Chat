#include "MayhemChat.h"

#include <fstream>
#include <sstream>
#include <iostream>
#include <algorithm>

// Add nlohmann/json.hpp to external/json/include before building.
#include <nlohmann/json.hpp>

using json = nlohmann::json;

MayhemChat g_MayhemChat;

static std::string PluginDir() {
    return "ArkApi/Plugins/MayhemChatASA/";
}

bool MayhemChat::Load() {
    if (!LoadConfig()) return false;
    if (!OpenSocket()) return false;
    SendRelayPacket("hello", "server", config_.serverName, "online");
    return true;
}

void MayhemChat::Unload() {
    SendRelayPacket("join_leave", "server", config_.serverName, config_.serverName + " relay offline");
    CloseSocket();
}

void MayhemChat::Reload() {
    LoadConfig();
}

bool MayhemChat::LoadConfig() {
    try {
        std::ifstream cfg(PluginDir() + "config.json");
        std::ifstream relay(PluginDir() + "relay.json");
        if (!cfg || !relay) return false;

        json c; cfg >> c;
        json r; relay >> r;

        config_.pluginEnabled = c.value("PluginEnabled", true);
        config_.serverId = c.value("ServerId", "unknown");
        config_.serverName = c.value("ServerName", "Unknown Server");
        config_.clusterName = c.value("ClusterName", "Mayhem ASA Cluster");
        config_.enableCrossServerChat = c.value("EnableCrossServerChat", true);
        config_.enableDiscordRelay = c.value("EnableDiscordRelay", true);
        config_.enableAdminChat = c.value("EnableAdminChat", true);
        config_.enableAntiSpam = c.value("EnableAntiSpam", true);
        config_.antiSpamSeconds = c.value("AntiSpamSeconds", 3);

        config_.relayHost = r.value("RelayHost", "127.0.0.1");
        config_.relayUdpPort = r.value("RelayUdpPort", 7789);
        config_.sharedSecret = r.value("SharedSecret", "CHANGE_THIS_SECRET");
        return true;
    } catch (...) {
        return false;
    }
}

bool MayhemChat::OpenSocket() {
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) return false;

    socket_ = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (socket_ == INVALID_SOCKET) return false;

    u_long mode = 1;
    ioctlsocket(socket_, FIONBIO, &mode);

    relayAddr_.sin_family = AF_INET;
    relayAddr_.sin_port = htons(static_cast<u_short>(config_.relayUdpPort));
    relayAddr_.sin_addr.s_addr = inet_addr(config_.relayHost.c_str());

    sockaddr_in local{};
    local.sin_family = AF_INET;
    local.sin_addr.s_addr = INADDR_ANY;
    local.sin_port = 0;
    bind(socket_, reinterpret_cast<sockaddr*>(&local), sizeof(local));
    return true;
}

void MayhemChat::CloseSocket() {
    if (socket_ != INVALID_SOCKET) {
        closesocket(socket_);
        socket_ = INVALID_SOCKET;
    }
    WSACleanup();
}

bool MayhemChat::IsSpam(const std::string& playerId) {
    if (!config_.enableAntiSpam) return false;
    const auto now = std::chrono::steady_clock::now();
    auto it = lastChat_.find(playerId);
    if (it != lastChat_.end()) {
        auto seconds = std::chrono::duration_cast<std::chrono::seconds>(now - it->second).count();
        if (seconds < config_.antiSpamSeconds) return true;
    }
    lastChat_[playerId] = now;
    return false;
}

bool MayhemChat::IsFiltered(const std::string& message) {
    std::ifstream file(PluginDir() + "filters.json");
    if (!file) return false;
    try {
        json f; file >> f;
        if (!f.value("Enabled", true)) return false;
        std::string lower = message;
        std::transform(lower.begin(), lower.end(), lower.begin(), ::tolower);
        for (const auto& w : f["BadWords"]) {
            std::string bad = w.get<std::string>();
            std::transform(bad.begin(), bad.end(), bad.begin(), ::tolower);
            if (!bad.empty() && lower.find(bad) != std::string::npos) return true;
        }
        for (const auto& p : f["BlockedPhrases"]) {
            std::string bad = p.get<std::string>();
            std::transform(bad.begin(), bad.end(), bad.begin(), ::tolower);
            if (!bad.empty() && lower.find(bad) != std::string::npos) return true;
        }
    } catch (...) {}
    return false;
}

void MayhemChat::OnPlayerChat(const std::string& playerId, const std::string& playerName, const std::string& message) {
    if (!config_.pluginEnabled) return;
    if (IsSpam(playerId)) return;
    if (IsFiltered(message)) return;

    if (message.rfind("/ac ", 0) == 0) {
        OnAdminChat(playerId, playerName, message.substr(4));
        return;
    }
    if (message.rfind("/adminchat ", 0) == 0) {
        OnAdminChat(playerId, playerName, message.substr(11));
        return;
    }
    if (message == "/mc reload") {
        Reload();
        SendGameMessage("[MayhemChat] Config reloaded.");
        return;
    }

    SendRelayPacket("game_chat", playerId, playerName, message);
}

void MayhemChat::OnAdminChat(const std::string& playerId, const std::string& playerName, const std::string& message) {
    if (!config_.enableAdminChat) return;
    SendRelayPacket("admin_chat", playerId, playerName, message);
}

void MayhemChat::OnPlayerJoinLeave(const std::string& playerId, const std::string& playerName, bool joined) {
    SendRelayPacket("join_leave", playerId, playerName, playerName + (joined ? " joined the cluster." : " left the cluster."));
}

void MayhemChat::SendRelayPacket(const std::string& type, const std::string& playerId, const std::string& playerName, const std::string& message) {
    if (socket_ == INVALID_SOCKET) return;
    json packet = {
        {"type", type},
        {"secret", config_.sharedSecret},
        {"serverId", config_.serverId},
        {"serverName", config_.serverName},
        {"playerId", playerId},
        {"playerName", playerName},
        {"message", message},
        {"timestamp", static_cast<long long>(time(nullptr))}
    };
    std::string data = packet.dump();
    sendto(socket_, data.c_str(), static_cast<int>(data.size()), 0, reinterpret_cast<sockaddr*>(&relayAddr_), sizeof(relayAddr_));
}

void MayhemChat::TickRelayReceive() {
    if (socket_ == INVALID_SOCKET) return;
    char buffer[8192];
    sockaddr_in from{};
    int fromLen = sizeof(from);
    int len = recvfrom(socket_, buffer, sizeof(buffer) - 1, 0, reinterpret_cast<sockaddr*>(&from), &fromLen);
    while (len > 0) {
        buffer[len] = 0;
        HandleRelayPacket(buffer);
        len = recvfrom(socket_, buffer, sizeof(buffer) - 1, 0, reinterpret_cast<sockaddr*>(&from), &fromLen);
    }
}

void MayhemChat::HandleRelayPacket(const std::string& raw) {
    try {
        json p = json::parse(raw);
        if (p.value("secret", "") != config_.sharedSecret) return;
        std::string type = p.value("type", "");
        std::string server = p.value("serverName", "Unknown");
        std::string player = p.value("playerName", "Unknown");
        std::string msg = p.value("message", "");

        if (type == "game_chat") SendGameMessage("[" + server + "] " + player + ": " + msg);
        else if (type == "admin_chat") SendGameMessage("[ADMIN:" + server + "] " + player + ": " + msg);
        else if (type == "discord_chat" || type == "discord_admin_chat" || type == "join_leave") SendGameMessage(msg);
    } catch (...) {}
}

void MayhemChat::SendGameMessage(const std::string& text) {
    // TODO: Wire this to your ASA Server API broadcast function.
    // Keep this wrapper isolated so ASA updates only require changes here.
    OutputDebugStringA(("[MayhemChatASA] " + text + "\n").c_str());
}
