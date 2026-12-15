#include "core/Incantation.h"

#include <array>
#include <optional>
#include <span>

namespace core
{
    namespace
    {
        using Bank = std::span<const std::string_view>;

        // ---- the command: what the spell does (always present) ----------------------------------
        constexpr std::string_view kFire[] = { "Burn and be ash", "Kindle the red flame", "Let the ember wake", "Fire, answer my call",
            "Blaze through the dark", "Flame, devour" };
        constexpr std::string_view kFrost[] = { "Cold of the north, bite", "Let winter take hold", "Frost, bind their blood", "Breath of ice, freeze",
            "Ice, claim the warm" };
        constexpr std::string_view kShock[] = { "Storm, split the sky", "Lightning, leap forth", "Thunder, heed my word", "Spark and strike",
            "Let the storm answer" };
        constexpr std::string_view kDamage[] = { "Unmake what stands", "Break and scatter", "Ruin, take them", "Strike them down" };
        constexpr std::string_view kHeal[] = { "Mend this flesh", "Close the wound", "Let life flow again", "Breath, return", "Be whole once more" };
        constexpr std::string_view kWard[] = { "Shield me from harm", "Let no spell pass", "Stand, ward of light", "Hold back the magic" };
        constexpr std::string_view kTurnUndead[] = { "Dead, return to dust", "Unclean, begone", "Rest, restless dead", "Flee the living light" };
        constexpr std::string_view kArmor[] = { "Harden my skin", "Let no blade bite", "Skin, turn aside steel" };
        constexpr std::string_view kDetect[] = { "Show me the living", "Reveal the beating heart", "Let the living be seen" };
        constexpr std::string_view kLight[] = { "Light, rise and follow", "Kindle a wandering star", "Darkness, part", "Shine where I walk" };
        constexpr std::string_view kTelekinesis[] = { "Come to my hand", "Rise without touch", "Move at my will", "Weight, obey" };
        constexpr std::string_view kParalysis[] = { "Be still as stone", "Bind their limbs", "Freeze where you stand", "Move no more" };
        constexpr std::string_view kSummon[] = { "Come forth from Oblivion", "I call thee, servant", "Cross the veil and serve", "Answer my summons" };
        constexpr std::string_view kReanimate[] = { "Rise and serve once more", "Dead, wake to my will", "Bones, stand again", "Fallen, rise" };
        constexpr std::string_view kBound[] = { "Weapon of the void, form", "Steel of nothing, take shape", "Bind a weapon to my hand" };
        constexpr std::string_view kSoulTrap[] = { "Soul, into the gem", "The stone awaits thee", "Bind the fleeing soul" };
        constexpr std::string_view kCommand[] = { "Bend to my command", "Obey me, thrall", "Thy will is mine" };
        constexpr std::string_view kBanish[] = { "Back to Oblivion", "Begone, daedra", "Return whence you came" };
        constexpr std::string_view kCalm[] = { "Be at peace", "Lay down thy anger", "Let the rage sleep", "Rest thy blade" };
        constexpr std::string_view kFear[] = { "Flee before me", "Know terror", "Run in terror", "Fear shall drive thee" };
        constexpr std::string_view kFrenzy[] = { "Turn upon thy kin", "Let madness reign", "Blood calls for blood", "Rage without reason" };
        constexpr std::string_view kCourage[] = { "Stand and fight", "Fear no foe", "Courage, fill thy heart", "Hold the line" };
        constexpr std::string_view kInvisibility[] = { "Unseen I walk", "Hide me from all eyes", "Let me fade", "Shadow, take me" };
        constexpr std::string_view kNightEye[] = { "Eyes, pierce the night", "The dark is clear to me", "See as the cat sees" };
        constexpr std::string_view kGuide[] = { "Show me the way", "The path, reveal it", "Lead me true" };
        constexpr std::string_view kCure[] = { "Sickness, leave this body", "Poison, be gone", "Cleanse the blood" };
        constexpr std::string_view kCloak[] = { "Cloak me in ruin", "Let all who near me suffer" };
        constexpr std::string_view kCloakFire[] = { "Wrap me in flame", "Cloak me in fire" };
        constexpr std::string_view kCloakFrost[] = { "Wrap me in winter", "Cloak me in frost" };
        constexpr std::string_view kCloakShock[] = { "Wrap me in the storm", "Cloak me in lightning" };
        constexpr std::string_view kRune[] = { "Lie in wait", "Sleep until they tread", "Mark this ground" };
        constexpr std::string_view kRuneFire[] = { "Lie in wait, fire", "Sleep, flame, until they tread" };
        constexpr std::string_view kRuneFrost[] = { "Lie in wait, frost", "Sleep, ice, until they tread" };
        constexpr std::string_view kRuneShock[] = { "Lie in wait, storm", "Sleep, spark, until they tread" };
        constexpr std::string_view kWall[] = { "Rise, wall of ruin", "Let none cross this line", "Bar the way" };
        constexpr std::string_view kWallFire[] = { "Rise, wall of flame", "Let fire bar the way" };
        constexpr std::string_view kWallFrost[] = { "Rise, wall of ice", "Let frost bar the way" };
        constexpr std::string_view kWallShock[] = { "Rise, wall of storms", "Let lightning bar the way" };
        constexpr std::string_view kSlowTime[] = { "Time, slow thy step", "Let the moment linger", "Hold the hour" };
        constexpr std::string_view kEtherealize[] = { "Flesh to mist", "Let blades pass through", "Become as breath" };
        constexpr std::string_view kMuffle[] = { "Silence my steps", "Soft as falling snow", "Let my footsteps die" };
        constexpr std::string_view kWaterBreathing[] = { "Breathe as the fish", "Water, fill not my lungs", "Let the deep be air" };

        // ---- exact words for spells whose (vanilla) name says what they are ---------------------
        constexpr std::string_view kOakflesh[] = { "Skin as oak", "Bark, cover me", "Flesh of the old oak" };
        constexpr std::string_view kStoneflesh[] = { "Flesh, turn to stone", "Skin as granite", "Stone, cover me" };
        constexpr std::string_view kIronflesh[] = { "Iron is my hide", "Skin as iron", "Flesh of iron" };
        constexpr std::string_view kEbonyflesh[] = { "Skin as ebony", "Ebony, guard me", "Flesh of black ebony" };
        constexpr std::string_view kDragonhide[] = { "Scales of the dragon", "Hide of the dovah", "Dragon, lend thy skin" };
        constexpr std::string_view kBoundBow[] = { "Bow of the void, form", "String and stave of Oblivion", "Bind a bow to my hand" };
        constexpr std::string_view kBoundAxe[] = { "Axe of the void, form", "Bind an axe to my hands" };
        constexpr std::string_view kBoundDagger[] = { "Dagger of the void, form", "Bind a dagger to my hand" };
        constexpr std::string_view kBoundSword[] = { "Blade of the void, form", "Sword of Oblivion, come", "Bind a sword to my hand" };
        constexpr std::string_view kDetectDead[] = { "Show me the dead", "Reveal the restless dead", "Where do the dead lie" };
        constexpr std::string_view kFamiliar[] = { "Spirit wolf, come forth", "Familiar, run at my side", "Come, hound of the void" };
        constexpr std::string_view kFlameAtronach[] = { "Flame of Oblivion, take form", "Atronach of fire, rise" };
        constexpr std::string_view kFrostAtronach[] = { "Ice of Oblivion, take form", "Atronach of frost, rise" };
        constexpr std::string_view kStormAtronach[] = { "Storm of Oblivion, take form", "Atronach of storms, rise" };
        constexpr std::string_view kDremora[] = { "Dremora, answer my call", "Lord of the void, serve me" };
        constexpr std::string_view kTransmute[] = { "Base ore, turn to silver", "Let the ore turn noble" };
        constexpr std::string_view kEquilibrium[] = { "Blood for power", "Life into magicka" };
        constexpr std::string_view kMagelight[] = { "Light, fly and hold", "Star, cling where you land" };
        // the school's own words, when nothing more specific fits
        constexpr std::string_view kAlteration[] = { "Change at my word", "The world bends", "Shape and reshape", "Let the pattern turn" };
        constexpr std::string_view kConjuration[] = { "The void answers", "Open, gate of shadow", "Bind and be bound" };
        constexpr std::string_view kIllusion[] = { "The mind obeys", "See what I will", "Dream as I dream", "Thought, bend" };
        constexpr std::string_view kRestoration[] = { "Light, restore", "Mercy, flow through me", "Let the light endure" };
        constexpr std::string_view kOther[] = { "The words are spoken", "Power, heed me", "Magic, answer" };

        // ---- the invocation: who or what is called upon (apprentice and up) ----------------------
        constexpr std::string_view kInvokeAlteration[] = { "By Julianos", "By the laws of Aetherius", "By the will of Mundus", "By Magnus" };
        constexpr std::string_view kInvokeConjuration[] = { "Through the veil", "From the void", "By the black gate", "From the depths of Oblivion" };
        constexpr std::string_view kInvokeDestruction[] = { "By Magnus", "By the fury of the sky", "From the void" };
        constexpr std::string_view kInvokeFire[] = { "By the burning sky", "By Magnus", "By the ember of Anu" };
        constexpr std::string_view kInvokeFrost[] = { "By the northern winds", "By Kynareth", "By the breath of winter" };
        constexpr std::string_view kInvokeShock[] = { "By the storm of Kynareth", "By the open sky", "By the thunder of Aetherius" };
        constexpr std::string_view kInvokeIllusion[] = { "Through shadow", "By the twilight of Azura", "Through dreams" };
        constexpr std::string_view kInvokeRestoration[] = { "By the grace of Mara", "By the mercy of Stendarr", "By the breath of Kynareth",
            "By the light of Aetherius" };
        constexpr std::string_view kInvokeOther[] = { "By my blood", "By my word" };

        // ---- how it reaches (adept and up): continues the command --------------------------------
        constexpr std::string_view kSelf[] = { "within me", "upon my flesh", "through my veins" };
        constexpr std::string_view kTouch[] = { "by my hand", "at my touch" };
        constexpr std::string_view kAimed[] = { "and fly true", "and strike from afar", "and go forth" };
        constexpr std::string_view kTarget[] = { "upon thee", "and find them" };
        constexpr std::string_view kLocation[] = { "upon this ground", "where I point" };
        constexpr std::string_view kArea[] = { "upon all near", "far and wide" };

        // ---- the closing (expert and up) ----------------------------------------------------------
        constexpr std::string_view kTail[] = { "so it is spoken", "by my will", "let it be done", "as the stars decree", "now and ever" };

        std::string Lower(std::string_view a_s)
        {
            std::string out(a_s);
            for (auto& c : out) {
                if (c >= 'A' && c <= 'Z') {
                    c = static_cast<char>(c - 'A' + 'a');
                }
            }
            return out;
        }

        // The element a name speaks of (when the effect itself has none: atronachs, cloaks...).
        Element ElementOf(const SpellTraits& a_spell)
        {
            if (a_spell.element != Element::kNone) {
                return a_spell.element;
            }
            const auto name = Lower(a_spell.name);
            for (const auto w : { "flame", "fire", "inferno", "blaze" }) {
                if (name.find(w) != std::string::npos) {
                    return Element::kFire;
                }
            }
            for (const auto w : { "frost", "ice", "blizzard", "frozen" }) {
                if (name.find(w) != std::string::npos) {
                    return Element::kFrost;
                }
            }
            for (const auto w : { "storm", "lightning", "thunder", "shock", "spark" }) {
                if (name.find(w) != std::string::npos) {
                    return Element::kShock;
                }
            }
            return Element::kNone;
        }

        std::optional<Bank> NameBank(const SpellTraits& a_spell)
        {
            const auto name = Lower(a_spell.name);
            const auto has = [&](std::string_view a_word) { return name.find(a_word) != std::string::npos; };
            if (has("oakflesh")) return Bank(kOakflesh);
            if (has("stoneflesh")) return Bank(kStoneflesh);
            if (has("ironflesh")) return Bank(kIronflesh);
            if (has("ebonyflesh")) return Bank(kEbonyflesh);
            if (has("dragonhide")) return Bank(kDragonhide);
            if (has("bound bow")) return Bank(kBoundBow);
            if (has("bound battleaxe") || has("bound axe")) return Bank(kBoundAxe);
            if (has("bound dagger")) return Bank(kBoundDagger);
            if (has("bound sword")) return Bank(kBoundSword);
            if (has("detect dead")) return Bank(kDetectDead);
            if (has("familiar")) return Bank(kFamiliar);
            if (has("atronach")) {
                switch (ElementOf(a_spell)) {
                case Element::kFire: return Bank(kFlameAtronach);
                case Element::kFrost: return Bank(kFrostAtronach);
                case Element::kShock: return Bank(kStormAtronach);
                default: break;
                }
            }
            if (has("dremora")) return Bank(kDremora);
            if (has("transmute")) return Bank(kTransmute);
            if (has("equilibrium")) return Bank(kEquilibrium);
            if (has("magelight")) return Bank(kMagelight);
            return std::nullopt;
        }

        Bank ByElement(Element a_element, Bank a_none, Bank a_fire, Bank a_frost, Bank a_shock)
        {
            switch (a_element) {
            case Element::kFire: return a_fire;
            case Element::kFrost: return a_frost;
            case Element::kShock: return a_shock;
            default: return a_none;
            }
        }

        Bank CommandBank(const SpellTraits& a_spell)
        {
            if (const auto byName = NameBank(a_spell)) {
                return *byName;
            }
            switch (a_spell.theme) {
            case Theme::kDamage:
                switch (a_spell.element) {
                case Element::kFire: return kFire;
                case Element::kFrost: return kFrost;
                case Element::kShock: return kShock;
                default: return kDamage;
                }
            case Theme::kHeal: return kHeal;
            case Theme::kWard: return kWard;
            case Theme::kTurnUndead: return kTurnUndead;
            case Theme::kArmor: return kArmor;
            case Theme::kDetect: return kDetect;
            case Theme::kLight: return kLight;
            case Theme::kTelekinesis: return kTelekinesis;
            case Theme::kParalysis: return kParalysis;
            case Theme::kSummon: return kSummon;
            case Theme::kReanimate: return kReanimate;
            case Theme::kBoundWeapon: return kBound;
            case Theme::kSoulTrap: return kSoulTrap;
            case Theme::kCommand: return kCommand;
            case Theme::kBanish: return kBanish;
            case Theme::kCalm: return kCalm;
            case Theme::kFear: return kFear;
            case Theme::kFrenzy: return kFrenzy;
            case Theme::kCourage: return kCourage;
            case Theme::kInvisibility: return kInvisibility;
            case Theme::kNightEye: return kNightEye;
            case Theme::kGuide: return kGuide;
            case Theme::kCure: return kCure;
            case Theme::kCloak: return ByElement(ElementOf(a_spell), kCloak, kCloakFire, kCloakFrost, kCloakShock);
            case Theme::kRune: return ByElement(ElementOf(a_spell), kRune, kRuneFire, kRuneFrost, kRuneShock);
            case Theme::kWall: return ByElement(ElementOf(a_spell), kWall, kWallFire, kWallFrost, kWallShock);
            case Theme::kMuffle: return kMuffle;
            case Theme::kWaterBreathing: return kWaterBreathing;
            case Theme::kSlowTime: return kSlowTime;
            case Theme::kEtherealize: return kEtherealize;
            default: break;
            }
            switch (a_spell.school) {
            case School::kAlteration: return kAlteration;
            case School::kConjuration: return kConjuration;
            case School::kDestruction: return kDamage;
            case School::kIllusion: return kIllusion;
            case School::kRestoration: return kRestoration;
            default: return kOther;
            }
        }

        Bank InvokeBank(const SpellTraits& a_spell)
        {
            switch (a_spell.school) {
            case School::kAlteration: return kInvokeAlteration;
            case School::kConjuration: return kInvokeConjuration;
            case School::kDestruction:
                switch (ElementOf(a_spell)) {
                case Element::kFire: return kInvokeFire;
                case Element::kFrost: return kInvokeFrost;
                case Element::kShock: return kInvokeShock;
                default: return kInvokeDestruction;
                }
            case School::kIllusion: return kInvokeIllusion;
            case School::kRestoration: return kInvokeRestoration;
            default: return kInvokeOther;
            }
        }

        Bank DeliveryBank(const SpellTraits& a_spell)
        {
            if (a_spell.area) {
                return kArea;
            }
            switch (a_spell.delivery) {
            case Delivery::kSelf: return kSelf;
            case Delivery::kTouch: return kTouch;
            case Delivery::kAimed: return kAimed;
            case Delivery::kTargetActor: return kTarget;
            case Delivery::kTargetLocation: return kLocation;
            }
            return kAimed;
        }

        std::uint32_t Mix(std::uint32_t a_seed, std::uint32_t a_salt)
        {
            std::uint32_t x = a_seed ^ (a_salt * 0x9E3779B9u);
            x ^= x >> 16;
            x *= 0x7FEB352Du;
            x ^= x >> 15;
            x *= 0x846CA68Bu;
            x ^= x >> 16;
            return x;
        }

        std::string_view Pick(Bank a_bank, std::uint32_t a_seed, std::uint32_t a_salt)
        {
            return a_bank[Mix(a_seed, a_salt) % a_bank.size()];
        }

        std::string_view Shortest(Bank a_bank)
        {
            std::string_view best = a_bank[0];
            for (const auto s : a_bank) {
                if (s.size() < best.size()) {
                    best = s;
                }
            }
            return best;
        }
    }

    int LevelFromSkill(int a_minimumSkill)
    {
        if (a_minimumSkill >= 100) {
            return 4;
        }
        if (a_minimumSkill >= 75) {
            return 3;
        }
        if (a_minimumSkill >= 50) {
            return 2;
        }
        if (a_minimumSkill >= 25) {
            return 1;
        }
        return 0;
    }

    std::string Generate(const SpellTraits& a_spell, std::size_t a_maxChars)
    {
        const auto text = Compose(a_spell, Pick(CommandBank(a_spell), a_spell.seed, 1), a_maxChars);
        return text.size() <= a_maxChars ? text : std::string(Shortest(CommandBank(a_spell)));
    }

    std::string Compose(const SpellTraits& a_spell, std::string_view a_command, std::size_t a_maxChars)
    {
        const auto command = a_command;
        const auto invoke = Pick(InvokeBank(a_spell), a_spell.seed, 2);
        const auto delivery = Pick(DeliveryBank(a_spell), a_spell.seed, 3);
        const auto tail = Pick(kTail, a_spell.seed, 4);

        // novice: the command; apprentice: + invocation; adept: + how it reaches; expert/master: + closing
        //   "By the northern winds, let winter take hold upon all near, so it is spoken"
        const bool withInvoke = a_spell.level >= 1;
        // "Shadow, take me upon my flesh": a command that already speaks of the caster needs no more
        const std::string padded = " " + std::string(command) + " ";
        const bool aboutMe = padded.find(" me ") != std::string::npos || padded.find(" my ") != std::string::npos ||
                             padded.find(" me,") != std::string::npos || padded.find(" I ") != std::string::npos;
        // a spell on the caster needs no "within me"; nor one that already speaks of the caster
        bool withDelivery = a_spell.level >= 2 && (a_spell.area || a_spell.delivery != Delivery::kSelf) && !(aboutMe && !a_spell.area);
        bool withTail = a_spell.level >= 3;
        bool withInvokeNow = withInvoke;
        const auto build = [&]() {
            std::string text;
            if (withInvokeNow) {
                text += invoke;
                text += ", ";
            }
            text += command;
            if (withDelivery) {
                text += ' ';
                text += delivery;
            }
            if (withTail) {
                text += ", ";
                text += tail;
            }
            return text;
        };
        // too long for the page: drop the closing, then how it reaches, then the invocation
        auto text = build();
        if (text.size() > a_maxChars) {
            withTail = false;
            text = build();
        }
        if (text.size() > a_maxChars) {
            withDelivery = false;
            text = build();
        }
        if (text.size() > a_maxChars) {
            withInvokeNow = false;
            text = build();
        }
        return text;
    }

    std::uint32_t Seed(std::string_view a_text)
    {
        std::uint32_t h = 2166136261u;  // FNV-1a
        for (const char c : a_text) {
            h ^= static_cast<std::uint8_t>(c);
            h *= 16777619u;
        }
        return h;
    }
}
