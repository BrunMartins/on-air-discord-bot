// Copy this file to secrets.h (in this folder) and fill it in.
// secrets.h is gitignored, so your credentials stay out of the repo.
#pragma once

#define WIFI_SSID "your-wifi-name"
#define WIFI_PASSWORD "your-wifi-password"

// Shared with the Discord bot (LIGHT_CONTROLLER_TOKEN in its .env).
// Generate one with: openssl rand -hex 16
#define ON_AIR_TOKEN "a-long-random-string"
