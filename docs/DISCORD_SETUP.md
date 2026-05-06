# Discord setup

1. Create a Discord application.
2. Add a bot.
3. Enable Message Content Intent.
4. Invite bot to your Discord server with permissions:
   - View Channels
   - Send Messages
   - Read Message History
5. Copy the bot token into `Relay/.env`.
6. Copy your game chat channel ID into `DISCORD_GAME_CHANNEL_ID`.
7. Copy your staff/admin channel ID into `DISCORD_ADMIN_CHANNEL_ID`.

The relay listens for Discord messages in those channels and broadcasts them to every connected ARK server.
