#pragma once

// Parameter IDs. Every parameter is registered with the APVTS, so the host
// (FL Studio) sees it as automatable.
namespace ParamID
{
    // Stab
    inline constexpr auto chord       = "chord";
    inline constexpr auto tone        = "tone";
    inline constexpr auto reso        = "reso";
    inline constexpr auto decay       = "decay";

    // Melody
    inline constexpr auto autoMelody  = "autoMelody";
    inline constexpr auto genSeed     = "genSeed";
    inline constexpr auto mutate      = "mutate";
    inline constexpr auto scale       = "scale";
    inline constexpr auto rate        = "rate";

    // FX
    inline constexpr auto echo        = "echo";
    inline constexpr auto space       = "space";
    inline constexpr auto pump        = "pump";
    inline constexpr auto volume      = "volume";

    // Sync
    inline constexpr auto tempo       = "tempo";
    inline constexpr auto midiChannel = "midiChannel";
}
