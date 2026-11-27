# On Air Discord bot

Turns an "On Air" light on when I'm in a Discord voice channel with my mic live, and off when I leave, mute or deafen. Handy for letting people at home know I'm in a meeting.

## How it works

- Listens for voice state changes for one Discord user.
- **On** when that user is in a voice channel and neither muted nor deafened. **Off** otherwise.
- Switches the light by calling `GET /on` or `GET /off` on a device on the local network.
- Syncs once at startup, so the light is right even if the bot restarts mid-call.

## Setup

1. Create a Discord bot and enable the **Server Members** intent in the Developer Portal.
2. Invite it to a server you're in.
3. Create a `.env` file:
   ```
   DISCORD_TOKEN=your-bot-token
   TARGET_USER_ID=your-discord-user-id
   ```
4. Install and run:
   ```
   yarn install
   yarn start
   ```

Built with TypeScript and discord.js 14.
