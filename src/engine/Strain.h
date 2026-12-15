#pragma once

// Mental strain: deciphering a tome tires the mind. Each attempt (Enter) adds a stack; each stack
// lowers magicka regeneration (MagickaRateMult) by fStrainStep percent. At 100% the mind is exhausted:
// no regeneration at all for fStrainLockSeconds, then every stack clears. Below that, one stack fades
// after fStrainFadeSeconds without an attempt. All in [Strain] of SpellScribe.ini and the menu.
// The penalty is the "Mental Strain" ability of SpellScribe.esp (shown under Active Effects), its
// magnitude set to the percent taken; the stacks and timers are kept in the co-save.
// docs/Design.md "Mental strain".
namespace engine::Strain
{
    void Start();                                          // at kDataLoaded: the timer (real time, not while paused)
    void OnAttemptTyped(std::uint32_t a_book, std::int32_t a_letters);  // the attempt filter: how many letters were typed
    void OnAttemptJudged(std::uint32_t a_book, std::uint32_t a_right);  // kAttempt: how many were right
    void OnSolved();                                       // a tome deciphered (bStrainClearOnSolve)
    void Clear();                                          // all stacks gone, regeneration restored
    void OnGameLoaded();                                   // the ability back at the loaded strain (its magnitude is not saved)
    [[nodiscard]] float Penalty();                         // percent of regeneration taken now (0..100)

    void Save(SKSE::SerializationInterface* a_intfc);
    void Load(SKSE::SerializationInterface* a_intfc, std::uint32_t a_type, std::uint32_t a_version, std::uint32_t a_length);
    void Revert();
}
