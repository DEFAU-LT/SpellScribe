#pragma once

// Mental strain: deciphering a tome tires the mind. Each attempt (Enter) strains it by the share of the
// player's magicka it cost (times fPerMagickaSpent): together they lower magicka regeneration
// (MagickaRateMult), up to 90%. Only an attempt that takes the last of the magicka exhausts the mind:
// no regeneration at all for fExhaustedSeconds, then all clears. Not exhausted, the oldest attempt's
// strain fades after fFadeSeconds without an attempt. All in [Strain] of SpellScribe.ini and the menu.
// The penalty is the "Mental Strain" ability of SpellScribe.esp (shown under Active Effects), its
// magnitude set to the percent taken; each attempt's strain and the timers are kept in the co-save.
// docs/Design.md "Mental strain".
namespace engine::Strain
{
    void Start();                                          // at kDataLoaded: the timer (real time, not while paused)
    // the attempt filter, its magicka paid: how many letters were typed, its cost, the player's maximum and what is left
    void OnAttemptTyped(std::uint32_t a_book, std::int32_t a_letters, float a_cost, float a_maxMagicka, float a_magickaLeft);
    void OnAttemptJudged(std::uint32_t a_book, std::uint32_t a_right);  // kAttempt: how many were right
    void OnSolved();                                       // a tome deciphered (bStrainClearOnSolve)
    void Clear();                                          // all strain gone, regeneration restored
    void OnGameLoaded();                                   // the ability back at the loaded strain (its magnitude is not saved)
    [[nodiscard]] float Penalty();                         // percent of regeneration taken now (0..100)

    void Save(SKSE::SerializationInterface* a_intfc);
    void Load(SKSE::SerializationInterface* a_intfc, std::uint32_t a_type, std::uint32_t a_version, std::uint32_t a_length);
    void Revert();
}
