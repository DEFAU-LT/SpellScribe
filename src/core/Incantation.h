#pragma once

#include <cstdint>
#include <string>
#include <string_view>

// Incantations for spell tomes (docs/Design.md 3): the words the tome is written in, deciphered by
// the player. Generated from what the spell does, lore-flavoured and deterministic (the same spell
// always reads the same), longer for higher levels, short enough for one book page. Every phrase
// says what the spell does (no figures of speech that name another magic: a ward speaks of no storm).
namespace core
{
    enum class School : std::uint8_t
    {
        kAlteration,
        kConjuration,
        kDestruction,
        kIllusion,
        kRestoration,
        kOther,
    };

    enum class Element : std::uint8_t
    {
        kNone,
        kFire,
        kFrost,
        kShock,
    };

    enum class Theme : std::uint8_t
    {
        kGeneric,  // the school's own words
        kDamage,   // destruction (element gives the flavour)
        kHeal,
        kWard,
        kTurnUndead,
        kArmor,
        kDetect,
        kLight,
        kTelekinesis,
        kParalysis,
        kSummon,
        kReanimate,
        kBoundWeapon,
        kSoulTrap,
        kCommand,
        kBanish,
        kCalm,
        kFear,
        kFrenzy,
        kCourage,
        kInvisibility,
        kNightEye,
        kGuide,
        kCure,
        kCloak,
        kRune,
        kWall,
        kSlowTime,
        kEtherealize,
        kMuffle,
        kWaterBreathing,
        kCount
    };

    enum class Delivery : std::uint8_t
    {
        kSelf,
        kTouch,
        kAimed,
        kTargetActor,
        kTargetLocation,
    };

    struct SpellTraits
    {
        School        school{ School::kOther };
        Element       element{ Element::kNone };
        Theme         theme{ Theme::kGeneric };
        Delivery      delivery{ Delivery::kAimed };
        int           level{ 0 };  // 0 novice, 1 apprentice, 2 adept, 3 expert, 4 master
        bool          area{ false };
        std::uint32_t seed{ 0 };   // picks the variants: a stable hash of the spell
        std::string   name;        // the spell's name: vanilla names pick exact words (Oakflesh, Bound Bow...)
    };

    // Skill level (0-100) of the spell's main effect -> 0..4.
    [[nodiscard]] int LevelFromSkill(int a_minimumSkill);

    // The first, simple generator: kept as the last resort behind core::Scribe (which writes the
    // incantations). At most a_maxChars characters.
    [[nodiscard]] std::string Generate(const SpellTraits& a_spell, std::size_t a_maxChars = 60);

    // A command wrapped like Generate does: invocation (apprentice+), how it reaches (adept+),
    // closing (expert+); parts dropped to fit a_maxChars.
    [[nodiscard]] std::string Compose(const SpellTraits& a_spell, std::string_view a_command, std::size_t a_maxChars = 60);


    // A stable seed from text (the spell's plugin and its id in it).
    [[nodiscard]] std::uint32_t Seed(std::string_view a_text);
}
