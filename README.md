# On Air Discord bot

Turns an "On Air" sign on when I'm in a Discord voice channel with my mic live, and off when I leave, mute or deafen, so people at home know I'm in a meeting.

The sign is an off-the-shelf On Air light that I retrofitted with an ESP32. The ESP32 runs a small web server on the local network that switches the light, and this bot tells it when to do that.

## How it works

- Listens for voice state changes for one Discord user.
- **On** when that user is in a voice channel and neither muted nor deafened. **Off** otherwise.
- Sends `POST /on` or `POST /off` to the light controller, with a shared token in the `X-On-Air-Token` header.
- Syncs once at startup, so the light is right even if the bot restarts mid-call.
- Logs the status code if the controller rejects a request, e.g. `401` for a wrong token.

## Requirements

- Node.js 18 or newer (the bot uses the built-in `fetch`)
- Yarn
- A light controller on the same network that accepts `POST /on` and `POST /off` and checks the `X-On-Air-Token` header

## Setup

1. Create a Discord bot in the [Developer Portal](https://discord.com/developers/applications) and enable the **Server Members** intent.
2. Invite it to a server you're in.
3. Create a `.env` file in the project root:
   ```
   DISCORD_TOKEN=your-bot-token
   TARGET_USER_ID=your-discord-user-id
   LIGHT_CONTROLLER_URL=http://192.168.1.50
   LIGHT_CONTROLLER_TOKEN=a-long-random-string
   ```
   - `TARGET_USER_ID`: right-click your name in Discord → **Copy User ID** (needs Developer Mode, under Settings → Advanced).
   - `LIGHT_CONTROLLER_URL`: the controller's address, **without a trailing slash**.
   - `LIGHT_CONTROLLER_TOKEN`: any long random string, e.g. from `openssl rand -hex 16`. The controller must use the same one.

   The bot checks all four at startup and stops with an error naming any that are missing.
4. Install and run:
   ```
   yarn install
   yarn start
   ```

## Security

The controller only listens on the local network and every request needs the shared token. Requests go over plain HTTP, so don't expose the controller to the internet.

Built with TypeScript and discord.js 14.
