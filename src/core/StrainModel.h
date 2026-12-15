#pragma once

#include <algorithm>
#include <cstdint>

// The mental strain rules, without the game (engine/Strain applies them). Tested in tests/.
namespace core
{
    struct StrainRules
    {
        float step = 15.0f;         // percent of magicka regeneration each stack takes
        float lockSeconds = 60.0f;  // exhausted (100%): no regeneration this long, then all clears
        float fadeSeconds = 30.0f;  // below 100%: one stack fades after this long without an attempt
    };

    class StrainModel
    {
    public:
        enum class Change
        {
            kNone,
            kStronger,   // a stack added
            kExhausted,  // reached 100%: locked
            kWeaker,     // a stack faded
            kCleared     // nothing left (after the lock, or the last stack faded)
        };

        // One attempt.
        Change Add(const StrainRules& a_rules)
        {
            if (lockLeft > 0.0f) {
                lockLeft = std::max(lockLeft, a_rules.lockSeconds);  // still exhausted: the rest starts over
                return Change::kNone;
            }
            ++stacks;
            fadeLeft = a_rules.fadeSeconds;
            if (Penalty(a_rules) >= 100.0f) {
                lockLeft = a_rules.lockSeconds;
                return Change::kExhausted;
            }
            return Change::kStronger;
        }

        // Time passing (seconds of play).
        Change Tick(const StrainRules& a_rules, float a_seconds)
        {
            if (stacks == 0) {
                return Change::kNone;
            }
            if (lockLeft > 0.0f) {
                lockLeft -= a_seconds;
                if (lockLeft <= 0.0f) {
                    Reset();
                    return Change::kCleared;
                }
                return Change::kNone;
            }
            fadeLeft -= a_seconds;
            if (fadeLeft > 0.0f) {
                return Change::kNone;
            }
            --stacks;
            fadeLeft = a_rules.fadeSeconds;
            return stacks == 0 ? Change::kCleared : Change::kWeaker;
        }

        [[nodiscard]] float Penalty(const StrainRules& a_rules) const
        {
            if (lockLeft > 0.0f) {
                return 100.0f;
            }
            return std::clamp(static_cast<float>(stacks) * a_rules.step, 0.0f, 100.0f);
        }

        void Reset()
        {
            stacks = 0;
            lockLeft = 0.0f;
            fadeLeft = 0.0f;
        }

        std::uint32_t stacks = 0;
        float         lockLeft = 0.0f;
        float         fadeLeft = 0.0f;
    };
}
