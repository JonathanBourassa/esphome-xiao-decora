#pragma once
#include <lvgl.h>

namespace decora {
// Keep the table in the same order as ui_language in decora.yaml.
// Use ASCII for the built-in display fonts. The dropdown itself supports UTF-8.
struct Labels {
  const char *online;
  const char *waiting;
  const char *when_offline;
  const char *close;
  const char *music_button;
  const char *computer;
  const char *pairing;
  const char *listening;
  const char *processing;
  const char *responding;
  const char *offline;
  const char *muted;
  const char *ready;
  const char *tap;
  const char *music;
  const char *playing;
  const char *paused;
  const char *unavailable;
  const char *idle;
};

inline constexpr Labels languages[] = {
    {  // French
        .online = "Wi-Fi en ligne",
        .waiting = "Patientez...",
        .when_offline = "Si hors ligne",
        .close = "FERMER",
        .music_button = LV_SYMBOL_AUDIO "  SON",
        .computer = "ORDINATEUR",
        .pairing = "Jumelage",
        .listening = "Parlez",
        .processing = "Analyse",
        .responding = "En cours",
        .offline = "Hors ligne",
        .muted = "Micro muet",
        .ready = "Disponible",
        .tap = "TOUCHEZ ICI",
        .music = "Musique",
        .playing = "LECTURE",
        .paused = "PAUSE",
        .unavailable = "HORS LIGNE",
        .idle = "EN ATTENTE",
    },
    {  // English
        .online = "Wi-Fi connected",
        .waiting = "Please wait...",
        .when_offline = "When offline",
        .close = "CLOSE",
        .music_button = "MUSIC",
        .computer = "COMPUTER",
        .pairing = "Pairing",
        .listening = "Listening",
        .processing = "Thinking",
        .responding = "Speaking",
        .offline = "Offline",
        .muted = "Mic muted",
        .ready = "Ready",
        .tap = "TAP HERE",
        .music = "Music",
        .playing = "PLAYING",
        .paused = "PAUSED",
        .unavailable = "OFFLINE",
        .idle = "IDLE",
    },
};
}  // namespace decora
