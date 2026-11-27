import * as Discord from "discord.js";
import * as dotenv from "dotenv";

dotenv.config();

function requireEnv(name: string): string {
  const value = process.env[name];
  if (!value) throw new Error(`Missing environment variable: ${name}`);
  return value;
}

const LIGHT_CONTROLLER_TOKEN = requireEnv("LIGHT_CONTROLLER_TOKEN");
const LIGHT_CONTROLLER_URL = requireEnv("LIGHT_CONTROLLER_URL");
const DISCORD_TOKEN = requireEnv("DISCORD_TOKEN");
const TARGET_USER_ID = requireEnv("TARGET_USER_ID");

const client = new Discord.Client({
  intents: [
    Discord.GatewayIntentBits.Guilds,
    Discord.GatewayIntentBits.GuildVoiceStates,
    Discord.GatewayIntentBits.GuildMembers,
  ],
});

// The state last confirmed by the light controller, so voice changes that
// don't flip it (switching channels, starting a stream) don't send a request.
let lightIsOn: boolean | null = null;

async function syncOnAirState(voice: Discord.VoiceState) {
  const inChannel = voice.channelId !== null;
  const unmuted = !voice.selfMute && !voice.selfDeaf;
  const turnOn = inChannel && unmuted;
  if (turnOn === lightIsOn) return;

  const action = turnOn ? "on" : "off";
  try {
    const response = await fetch(new URL(`${LIGHT_CONTROLLER_URL}/${action}`), {
      method: "POST",
      headers: { "X-On-Air-Token": LIGHT_CONTROLLER_TOKEN },
      signal: AbortSignal.timeout(5000),
    });

    if (!response.ok) {
      throw new Error(
        `Light controller responded with ${response.status} ${response.statusText} when switching ${action}`,
      );
    }

    lightIsOn = turnOn;
    console.log(`Light switched ${action}`);
  } catch (error) {
    console.log(error);
  }
}

client.on("ready", async () => {
  console.log("Logged in as ", client.user?.tag ?? "N/A");

  for (const [, guild] of client.guilds.cache) {
    const member = await guild.members.fetch(TARGET_USER_ID).catch(() => null);
    if (!member) continue;
    console.log("Boot voice state: ", {
      channelId: member.voice.channelId,
      selfMute: member.voice.selfMute,
      selfDeaf: member.voice.selfDeaf,
    });
    await syncOnAirState(member.voice);
    break;
  }
});

client.on("voiceStateUpdate", async (_oldState, newState) => {
  if (newState.id !== TARGET_USER_ID) return;

  console.log("Voice state changed: ", {
    channelId: newState.channelId,
    selfMute: newState.selfMute,
    selfDeaf: newState.selfDeaf,
  });

  await syncOnAirState(newState);
});

client.login(DISCORD_TOKEN);
