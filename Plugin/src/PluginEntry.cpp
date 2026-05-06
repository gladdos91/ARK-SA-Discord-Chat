#include "MayhemChat.h"

// ASA Server API loader exports.
// Depending on your installed ASA API template, these names may be Load/Unload or Plugin_Init/Plugin_Unload.
// Keep the entry thin and call into MayhemChat.

extern "C" __declspec(dllexport) void Load() {
    g_MayhemChat.Load();

    // TODO: Register ASA chat hooks here.
    // Example pseudo-flow:
    // ArkApi::GetCommands().AddChatCommand("/g", &OnChatCommandGlobal);
    // ArkApi::GetHooks().SetHook("AShooterPlayerController.ServerSendChatMessage", &Hook_Chat, &Original_Chat);
}

extern "C" __declspec(dllexport) void Unload() {
    // TODO: Remove ASA hooks and chat commands here.
    g_MayhemChat.Unload();
}
