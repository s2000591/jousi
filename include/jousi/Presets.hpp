#pragma once
#include "jousi/Engine.hpp"
#include <array>
#include <string_view>

namespace jousi {
struct Preset { std::string_view name; Parameters parameters; };
// First nine presets retain their 0.1.0 / 0.2.0 values. Since 0.3.0 they sound
// brighter and velocity sensitive, with audible grain and an ensemble up to
// four players. The two solo presets below are listening tests,
// not yet finished by ear.
inline constexpr std::array<Preset,13> originalPresets{{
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
    // Matched solo strokes. Only the balance of the low body modes changes.
    {"Cello Dark", {0.f,.44f,.46f,.28f,.22f,.12f,.53f,.68f,0.f,0.f,.15f,.46f,.65f,.72f,.4f,1.f,.04f}},
    {"Cello Carry", {0.f,.44f,.46f,.28f,.22f,.12f,.53f,.68f,0.f,0.f,.15f,.46f,.65f,.72f,.4f,1.f,.96f}},
    // Measured modal body (resonance = 1). Solo: one player; Section: four desks.
    {"Cello Solo", {0.f,.46f,.46f,.48f,.25f,.10f,.50f,.55f,0.f,.50f,.09f,.30f,.65f,.72f,.4f,0.f,.5f,1.f}},
    {"Cello Section", {.0f,.47f,.44f,.31f,.29f,.12f,.80f,.37f,.87f,.95f,1.30f,3.00f,.72f,0.f,0.f,0.f,.5f,1.f}},
}};
constexpr Preset dream(std::string_view name, int base, float glass, float throat,
                       float shimmer, float scatter, float floatiness, float swarm, float rear) {
    auto p=originalPresets[base].parameters;
    p.glass=glass; p.throat=throat; p.shimmer=shimmer; p.scatter=scatter;
    p.floatiness=floatiness; p.swarm=swarm; p.rear=rear;
    return {name,p};
}
inline constexpr auto presets=[]{
    std::array<Preset,19> result{};
    for (unsigned i=0; i<originalPresets.size(); ++i) result[i]=originalPresets[i];
    result[13]=dream("Jäätynyt katedraali",1,.86f,.1f,.68f,.65f,.45f,.08f,.75f);
    result[14]=dream("Hylätty avaruusasema",12,.42f,.34f,.48f,.80f,.93f,.25f,.82f);
    result[15]=dream("Kuolleiden kuoro",11,.14f,1.f,.32f,.33f,.34f,.22f,.80f);
    result[16]=dream("Hyönteisparvi",3,.13f,.31f,.10f,.93f,.08f,1.f,.36f);
    result[17]=dream("Meri Titanilla",2,.22f,.46f,.58f,.78f,.82f,.42f,1.f);
    result[18]=dream("Epävakaa todellisuus",4,.58f,.77f,.60f,1.f,.57f,.94f,.65f);
    return result;
}();
} // namespace jousi
