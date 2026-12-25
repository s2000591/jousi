#pragma once
#include "jousi/Engine.hpp"
#include <array>
#include <string_view>

namespace jousi {
struct Preset { std::string_view name; Parameters parameters; };
// Values are unchanged since 0.1.0 / 0.2.0. The engine of 0.3.0 reads them
// differently: brighter and velocity sensitive, grain audible, ensemble up to
// four players. They are starting points measured in docs/mittaukset.md,
// not yet finished by ear.
inline constexpr std::array<Preset,9> presets{{
    // body, pressure, speed, position, grain, wildness, life, vibrato,
    // ensemble, width, attack seconds, release seconds, gain
    {"Rosin Close", {.12f,.58f,.39f,.48f,.65f,.24f,.47f,.18f,.15f,.27f,.16f,.60f,.70f}},
    {"Silk Tasto", {.68f,.27f,.55f,.08f,.13f,.06f,.54f,.30f,.65f,.90f,1.30f,2.50f,.68f}},
    {"Cello Choir", {.05f,.47f,.44f,.31f,.29f,.12f,.80f,.37f,.87f,.95f,1.30f,3.00f,.72f}},
    {"Glass Bridge", {.92f,.71f,.51f,.91f,.38f,.31f,.63f,.28f,.61f,.80f,.80f,2.10f,.58f}},
    {"Warm Quartet", {.52f,.42f,.43f,.36f,.25f,.10f,.72f,.42f,.93f,.88f,.65f,1.90f,.64f}},
    {"Fraying Hair", {.28f,.84f,.22f,.77f,.95f,.84f,.78f,.15f,.42f,.64f,.35f,1.50f,.56f}},
    {"Frozen Lake", {.75f,.30f,.32f,.22f,.42f,.36f,.88f,.11f,.86f,1.0f,2.80f,4.50f,.65f}},
    // A/B matches for Rosin Close and Fraying Hair. Only bite and bowChange differ.
    {"Rosin Contact", {.12f,.58f,.39f,.48f,.65f,.24f,.47f,.18f,.15f,.27f,.16f,.60f,.70f,.85f,.80f}},
    {"Fraying Contact", {.28f,.84f,.22f,.77f,.95f,.84f,.78f,.15f,.42f,.64f,.35f,1.50f,.56f,.85f,.80f}},
}};
} // namespace jousi
