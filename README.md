# On Air Discord bot

Turns an "On Air" sign on when I'm in a Discord voice channel with my mic live, and off when I leave, mute or deafen, so people at home know I'm in a meeting.

The sign is an off-the-shelf On Air light that I retrofitted with an ESP32. The ESP32 runs a small web server on the local network that switches the light, and this bot tells it when to do that. The sign's own button still works too.

## Repository layout

- `src/`: the Discord bot (TypeScript, discord.js)
- `firmware/`: the ESP32 firmware for the sign (PlatformIO, Arduino framework)

## How it works

- Listens for voice state changes for one Discord user.
- **On** when that user is in a voice channel and neither muted nor deafened. **Off** otherwise.
- Sends `POST /on` or `POST /off` to the light controller, with a shared token in the `X-On-Air-Token` header.
- Syncs once at startup, so the light is right even if the bot restarts mid-call.
- Logs the status code if the controller rejects a request, e.g. `401` for a wrong token.

## Requirements

- Node.js 18 or newer (the bot uses the built-in `fetch`)
- Yarn
- The sign's controller running the firmware in `firmware/` (or anything else on the network that accepts `POST /on` and `POST /off` and checks the `X-On-Air-Token` header)

## Bot setup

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
   - `LIGHT_CONTROLLER_TOKEN`: any long random string, e.g. from `openssl rand -hex 16`. The firmware's `token` must be the same.

   The bot checks all four at startup and stops with an error naming any that are missing.
4. Install and run:
   ```
   yarn install
   yarn start
   ```

## Firmware

The firmware in `firmware/` runs on an ESP32 DevKit v1 inside the sign.

### Wiring

![Wiring diagram](docs/wiring.svg)

Everything is powered from the sign's USB-C port (5 V), which also feeds the ESP32's VIN pin.

| Pin | Connected to | Use |
| --- | --- | --- |
| GPIO 26 | Gate of an IRLR2905 logic-level N-channel MOSFET | Switches the sign's LEDs on the low side: their + side is on 5 V and the MOSFET connects their − side to ground |
| GPIO 21 | Momentary push button from 5 V, with a 1.6 kΩ pull-down to ground | Toggles the light on each press |
| GPIO 25 | Green LED with a 1.6 kΩ resistor to ground | Status LED, blinks while Wi-Fi isn't connected |

The sign's LEDs have their own current limiting, so the 220 Ω resistor in parallel with them doesn't limit their current; it just draws about 23 mA while the light is on.

### HTTP API

| Request | Token | Result |
| --- | --- | --- |
| `POST /on` | required | Turns the light on, returns `{"on":true}` |
| `POST /off` | required | Turns the light off, returns `{"on":false}` |
| `GET /status` | not needed | Returns the current state |

A missing or wrong `X-On-Air-Token` header gets `401`. If no token is configured, `/on` and `/off` are refused with `503`, so a missing setting never leaves them open.

### Flashing

1. Install [PlatformIO](https://platformio.org/) (the VS Code extension is the easiest way) and open the `firmware/` folder.
2. Copy `data/secrets.example.txt` to `data/secrets.txt` and fill in your Wi-Fi details and the token. `secrets.txt` is gitignored.
3. Build and upload the firmware, then run **Upload Filesystem Image** so the ESP32 gets `secrets.txt`.
4. Open the serial monitor (115200 baud) to see the IP address it gets. Use that address for `LIGHT_CONTROLLER_URL`, ideally with a DHCP reservation on your router so it doesn't change.
5. Test it:
   ```
   curl -X POST -H "X-On-Air-Token: your-token" http://192.168.1.50/on
   ```

## Security

The controller only listens on the local network and every switch request needs the shared token. Requests go over plain HTTP, so don't expose the controller to the internet.

Built with TypeScript and discord.js 14 for the bot, and C++ on the Arduino framework with [JLed](https://github.com/jandelgado/jled) for the firmware.
