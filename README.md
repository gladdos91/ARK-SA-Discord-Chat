# MayhemChat ASA

Private clustered chat + Discord relay starter for ARK: Survival Ascended on Windows Server.

This package is built around two parts:

1. `MayhemChatASA` plugin skeleton for ASA Server API.
2. `MayhemChatRelay` Node.js relay service for cluster chat and Discord integration.

The relay service is usable immediately. The plugin skeleton is organized so the ASA chat hook can be wired to your installed ASA Server API headers/version without rewriting the Discord or cluster relay logic.

## Install overview

1. Install ASA Server API on each ARK server.
2. Build `Plugin` with Visual Studio 2022 as x64 Release.
3. Put the compiled plugin folder here on each ARK server:

```txt
ARK\ShooterGame\Binaries\Win64\ArkApi\Plugins\MayhemChatASA\
```

4. Run the relay service on the machine that can be reached by all clustered servers.
5. Copy the config files into the plugin folder on every server.
6. Set a unique `ServerId` and `ServerName` per ARK server.

## Relay install

```bat
cd Relay
npm install
copy .env.example .env
notepad .env
node relay.js
```

## Game chat flow

```txt
ARK Server 1 -> MayhemChatASA.dll -> UDP/TCP relay -> Discord + other ARK servers
ARK Server 2 -> MayhemChatASA.dll -> UDP/TCP relay -> Discord + other ARK servers
Discord -> relay -> all ARK servers
```

## Security

Change `SharedSecret` in every config and `.env`. All servers must match.
