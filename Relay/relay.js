require('dotenv').config();

const dgram = require('dgram');
const { Client, GatewayIntentBits, Partials } = require('discord.js');

const udpPort = Number(process.env.RELAY_UDP_PORT || 7789);
const sharedSecret = process.env.SHARED_SECRET || 'CHANGE_THIS_SECRET';
const gameChannelId = process.env.DISCORD_GAME_CHANNEL_ID;
const adminChannelId = process.env.DISCORD_ADMIN_CHANNEL_ID;
const discordPrefix = process.env.DISCORD_TO_GAME_PREFIX || '[Discord]';

const server = dgram.createSocket('udp4');
const peers = new Map();

function peerKey(rinfo) {
  return `${rinfo.address}:${rinfo.port}`;
}

function sendUdp(peer, payload) {
  const buffer = Buffer.from(JSON.stringify(payload), 'utf8');
  server.send(buffer, peer.port, peer.address);
}

function broadcastToPeers(payload, exceptKey = null) {
  for (const [key, peer] of peers.entries()) {
    if (key === exceptKey) continue;
    sendUdp(peer, payload);
  }
}

function validPacket(packet) {
  return packet && packet.secret === sharedSecret && packet.type;
}

const client = new Client({
  intents: [
    GatewayIntentBits.Guilds,
    GatewayIntentBits.GuildMessages,
    GatewayIntentBits.MessageContent
  ],
  partials: [Partials.Channel]
});

client.once('ready', () => {
  console.log(`[MayhemChatRelay] Discord logged in as ${client.user.tag}`);
});

client.on('messageCreate', async (message) => {
  if (message.author.bot) return;

  const isGame = message.channelId === gameChannelId;
  const isAdmin = message.channelId === adminChannelId;
  if (!isGame && !isAdmin) return;

  const payload = {
    type: isAdmin ? 'discord_admin_chat' : 'discord_chat',
    secret: sharedSecret,
    source: 'discord',
    serverId: 'discord',
    serverName: 'Discord',
    playerName: message.member?.displayName || message.author.username,
    playerId: message.author.id,
    message: `${discordPrefix} ${message.member?.displayName || message.author.username}: ${message.content}`,
    timestamp: Date.now()
  };

  broadcastToPeers(payload);
});

server.on('message', async (msg, rinfo) => {
  let packet;
  try {
    packet = JSON.parse(msg.toString('utf8'));
  } catch {
    return;
  }

  if (!validPacket(packet)) return;

  const key = peerKey(rinfo);
  peers.set(key, { address: rinfo.address, port: rinfo.port, lastSeen: Date.now(), serverId: packet.serverId, serverName: packet.serverName });

  if (packet.type === 'hello') {
    sendUdp(peers.get(key), { type: 'hello_ack', secret: sharedSecret, timestamp: Date.now() });
    return;
  }

  if (packet.type === 'game_chat') {
    broadcastToPeers(packet, key);
    if (gameChannelId) {
      const channel = await client.channels.fetch(gameChannelId).catch(() => null);
      if (channel) channel.send(`**[${packet.serverName}] ${packet.playerName}:** ${packet.message}`);
    }
    return;
  }

  if (packet.type === 'admin_chat') {
    broadcastToPeers(packet, key);
    if (adminChannelId) {
      const channel = await client.channels.fetch(adminChannelId).catch(() => null);
      if (channel) channel.send(`**[ADMIN:${packet.serverName}] ${packet.playerName}:** ${packet.message}`);
    }
    return;
  }

  if (packet.type === 'join_leave') {
    broadcastToPeers(packet, key);
    if (gameChannelId) {
      const channel = await client.channels.fetch(gameChannelId).catch(() => null);
      if (channel) channel.send(`**[${packet.serverName}]** ${packet.message}`);
    }
  }
});

server.on('listening', () => {
  console.log(`[MayhemChatRelay] UDP relay listening on ${udpPort}`);
});

setInterval(() => {
  const now = Date.now();
  for (const [key, peer] of peers.entries()) {
    if (now - peer.lastSeen > 120000) peers.delete(key);
  }
}, 30000);

server.bind(udpPort);

if (process.env.DISCORD_BOT_TOKEN) {
  client.login(process.env.DISCORD_BOT_TOKEN);
} else {
  console.warn('[MayhemChatRelay] DISCORD_BOT_TOKEN missing. Discord bridge disabled.');
}
