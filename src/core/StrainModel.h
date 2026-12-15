#pragma once

#include <algorithm>
#include <cstdint>
#include <numeric>
#include <vector>

// The mental strain rules, without the game (engine/Strain applies them). Tested in tests/.
// Each attempt adds its own strain (the engine sizes it by the magicka it cost); together they lower
// magicka regeneration up to a cap, never to 100%: only running out of magicka exhausts the mind
// (100% for a while, then all clears). Below that, the oldest attempt's strain fades after a while
// without another attempt.
namespace core
{
    struct StrainRules
    {
        float lockSeconds = 60.0f;  // exhausted (100%): no regeneration this long, then all clears
        float fadeSeconds = 30.0f;  // not exhausted: the oldest attempt's strain fades after this long without an attempt
        float cap = 90.0f;          // attempts alone never take more than this (exhaustion is 100%)
    };

    class StrainModel
    {
    public:
        enum class Change
        {
            kNone,
            kStronger,   // an attempt's strain added
            kExhausted,  // magicka ran out: locked at 100%
            kWeaker,     // an attempt's strain faded
            kCleared     // nothing left (after the lock, or the last strain faded)
        };

        // One attempt, straining the mind by a_percent (of regeneration).
        Change Add(const StrainRules& a_rules, float a_percent)
        {
            if (lockLeft > 0.0f) {
                lockLeft = std::max(lockLeft, a_rules.lockSeconds);  // still exhausted: the rest starts over
                return Change::kNone;
            }
            amounts.push_back(std::clamp(a_percent, 0.0f, 100.0f));
            fadeLeft = a_rules.fadeSeconds;
            return Change::kStronger;
        }

        // Magicka ran out: exhausted.
        Change Exhaust(const StrainRules& a_rules)
        {
            const bool already = lockLeft > 0.0f;
            lockLeft = std::max(lockLeft, a_rules.lockSeconds);
            return already ? Change::kNone : Change::kExhausted;
        }

        // Time passing (seconds of play).
        Change Tick(const StrainRules& a_rules, float a_seconds)
        {
            if (lockLeft > 0.0f) {
                lockLeft -= a_seconds;
                if (lockLeft <= 0.0f) {
                    Reset();
                    return Change::kCleared;
                }
                return Change::kNone;
            }
            if (amounts.empty()) {
                return Change::kNone;
            }
            fadeLeft -= a_seconds;
            if (fadeLeft > 0.0f) {
                return Change::kNone;
            }
            amounts.erase(amounts.begin());
            fadeLeft = a_rules.fadeSeconds;
            return amounts.empty() ? Change::kCleared : Change::kWeaker;
        }

        [[nodiscard]] float Penalty(const StrainRules& a_rules) const
        {
            if (lockLeft > 0.0f) {
                return 100.0f;
            }
            return std::clamp(std::accumulate(amounts.begin(), amounts.end(), 0.0f), 0.0f, std::clamp(a_rules.cap, 0.0f, 99.0f));
        }

        void Reset()
        {
            amounts.clear();
            lockLeft = 0.0f;
            fadeLeft = 0.0f;
        }

        std::vector<float> amounts;  // each attempt's strain, oldest first
        float              lockLeft = 0.0f;
        float              fadeLeft = 0.0f;
    };
}
