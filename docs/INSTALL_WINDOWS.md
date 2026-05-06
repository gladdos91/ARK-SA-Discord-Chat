# Windows install

## Requirements

1. Windows Server 2019 or newer.
2. ASA Server API installed on every ARK: Survival Ascended server.
3. Microsoft Visual C++ Redistributable.
4. Node.js 20 or newer for the relay.
5. Discord bot token with Message Content Intent enabled.

## Relay setup

Run this once on the box that all ARK servers can reach.

```bat
cd MayhemChatASA\Relay
npm install
copy .env.example .env
notepad .env
node relay.js
```

Open UDP port `7789` in Windows Firewall if the servers are on different machines.

## Plugin setup per ARK server

Create this folder:

```txt
ARK\ShooterGame\Binaries\Win64\ArkApi\Plugins\MayhemChatASA\
```

Copy these files into it:

```txt
config.json
relay.json
discord.json
ranks.json
filters.json
MayhemChatASA.dll
```

Set these differently on each server:

```json
"ServerId": "island",
"ServerName": "The Island"
```

Use the same shared secret on every server and on the relay.

## Build notes

This package includes a Visual Studio project skeleton. You need your local ASA Server API headers/libs and `nlohmann/json.hpp` placed in the expected include path or update the project include directories.

The Discord and cluster relay code is ready. The remaining ASA-specific task is wiring these wrappers:

```cpp
MayhemChat::OnPlayerChat(...)
MayhemChat::OnAdminChat(...)
MayhemChat::OnPlayerJoinLeave(...)
MayhemChat::SendGameMessage(...)
MayhemChat::TickRelayReceive()
```

Different ASA API builds expose slightly different hook names, so this package keeps that layer isolated in `PluginEntry.cpp` and `SendGameMessage()`.
