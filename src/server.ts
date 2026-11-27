import * as Discord from "discord.js";
import * as dotenv from "dotenv";

dotenv.config();

const client = new Discord.Client({
  intents: [
    Discord.GatewayIntentBits.Guilds,
    Discord.GatewayIntentBits.GuildVoiceStates,
    Discord.GatewayIntentBits.GuildMembers,
  ],
});

async function syncOnAirState(voice: Discord.VoiceState) {
  const inChannel = voice.channelId !== null;
  const unmuted = !voice.selfMute && !voice.selfDeaf;
  const turnOn = inChannel && unmuted;
  console.log(turnOn ? "on" : "off");
  try {
    fetch(
      new URL(turnOn ? "http://192.168.1.142/on" : "http://192.168.1.142/off"),
      { method: "GET" },
    );
  } catch (error) {
    console.log(error);
  }
}

client.on("ready", async () => {
  console.log("Logged in as ", client.user?.tag ?? "N/A");

  for (const [, guild] of client.guilds.cache) {
    const member = await guild.members
      .fetch(process.env.TARGET_USER_ID!)
      .catch(() => null);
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

client.on("voiceStateUpdate", async (vcState) => {
  if (vcState.id !== process.env.TARGET_USER_ID) return;

  const member = await vcState.guild.members.fetch(vcState.id);
  const voice = member.voice;

  console.log("Voice state changed. Live state: ", {
    channelId: voice.channelId,
    selfMute: voice.selfMute,
    selfDeaf: voice.selfDeaf,
  });

  await syncOnAirState(voice);
});

client.login(process.env.DISCORD_TOKEN);
