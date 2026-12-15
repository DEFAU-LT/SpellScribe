#include "Test.h"

#include "core/DescIni.h"
#include "core/Incantation.h"
#include "core/Scribe.h"

#include <algorithm>
#include <set>

using namespace core;

TEST(Generate_FitsAndIsStable)
{
    SpellTraits flames{ School::kDestruction, Element::kFire, Theme::kDamage, Delivery::kAimed, 0, false, Seed("Skyrim.esm:012FCD"), "" };
    const auto  a = Generate(flames);
    CHECK(!a.empty());
    CHECK_EQ(a, Generate(flames));  // deterministic
    CHECK(a.find(',') == std::string::npos || a.size() < 30);  // novice: the command alone
    // every level, every theme fits the page
    for (int level = 0; level <= 4; ++level) {
        for (int theme = 0; theme < static_cast<int>(Theme::kCount); ++theme) {
            for (std::uint32_t seed = 0; seed < 40; ++seed) {
                SpellTraits s{ School::kRestoration, Element::kNone, static_cast<Theme>(theme), Delivery::kSelf, level, seed % 3 == 0, seed * 7919, "" };
                const auto  text = Generate(s, 60);
                CHECK(!text.empty());
                CHECK(text.size() <= 60);
            }
        }
    }
}

TEST(Generate_LongerForHigherLevels)
{
    std::size_t novice = 0, master = 0;
    for (std::uint32_t seed = 0; seed < 50; ++seed) {
        SpellTraits s{ School::kConjuration, Element::kNone, Theme::kSummon, Delivery::kTargetLocation, 0, false, seed * 104729, "" };
        novice += Generate(s).size();
        s.level = 4;
        master += Generate(s).size();
    }
    CHECK(master > novice * 2);
}

TEST(Generate_Varies)
{
    std::set<std::string> seen;
    for (std::uint32_t seed = 0; seed < 30; ++seed) {
        SpellTraits s{ School::kDestruction, Element::kFrost, Theme::kDamage, Delivery::kAimed, 2, false, Seed(std::to_string(seed)), "" };
        seen.insert(Generate(s));
    }
    CHECK(seen.size() >= 8);
}

TEST(Generate_TightLimitStillGivesWords)
{
    SpellTraits s{ School::kConjuration, Element::kNone, Theme::kReanimate, Delivery::kAimed, 4, true, 12345, "" };
    const auto  text = Generate(s, 14);
    CHECK(!text.empty());
}

TEST(Generate_SaysWhatTheSpellDoes)
{
    // wards speak of no storm (the user's example: Lesser Ward said "turn the storm aside")
    for (std::uint32_t seed = 0; seed < 200; ++seed) {
        SpellTraits ward{ School::kRestoration, Element::kNone, Theme::kWard, Delivery::kSelf, static_cast<int>(seed % 5), false, seed * 2654435761u, "Lesser Ward" };
        CHECK(Generate(ward).find("storm") == std::string::npos);
    }
    // names pick exact words
    SpellTraits ebony{ School::kAlteration, Element::kNone, Theme::kArmor, Delivery::kSelf, 3, false, 7, "Ebonyflesh" };
    CHECK(Generate(ebony).find("bony") != std::string::npos);
    SpellTraits bow{ School::kConjuration, Element::kNone, Theme::kBoundWeapon, Delivery::kSelf, 1, false, 9, "Bound Bow" };
    const auto  b = Generate(bow);
    CHECK((b.find("ow") != std::string::npos || b.find("tave") != std::string::npos) && b.find("lade") == std::string::npos);
    SpellTraits frostAtronach{ School::kConjuration, Element::kNone, Theme::kSummon, Delivery::kTargetLocation, 2, false, 11, "Conjure Frost Atronach" };
    const auto  fa = Generate(frostAtronach);
    CHECK(fa.find("rost") != std::string::npos || fa.find("Ice") != std::string::npos);
    SpellTraits dead{ School::kAlteration, Element::kNone, Theme::kDetect, Delivery::kSelf, 3, false, 13, "Detect Dead" };
    CHECK(Generate(dead).find("dead") != std::string::npos);
    SpellTraits fireCloak{ School::kDestruction, Element::kNone, Theme::kCloak, Delivery::kSelf, 1, false, 15, "Flame Cloak" };
    CHECK(Generate(fireCloak).find("storm") == std::string::npos);
}

TEST(LevelFromSkill_Bands)
{
    CHECK_EQ(LevelFromSkill(0), 0);
    CHECK_EQ(LevelFromSkill(25), 1);
    CHECK_EQ(LevelFromSkill(50), 2);
    CHECK_EQ(LevelFromSkill(75), 3);
    CHECK_EQ(LevelFromSkill(100), 4);
}

TEST(ParseDescLine_Formats)
{
    auto e = ParseDescLine("0x012FCD~Skyrim.esm|Ignis, burn bright|5");
    CHECK(e.has_value());
    CHECK_EQ(e->formID, 0x012FCDu);
    CHECK_EQ(e->plugin, std::string("Skyrim.esm"));
    CHECK_EQ(e->text, std::string("Ignis, burn bright"));
    CHECK_EQ(e->priority, 5);
    e = ParseDescLine("  801~MySpells.esp | Frost, come | ");
    CHECK(e.has_value());
    CHECK_EQ(e->formID, 0x801u);
    CHECK_EQ(e->text, std::string("Frost, come"));  // empty priority
    e = ParseDescLine("801~MySpells.esp|Light | dark");
    CHECK(e.has_value() && e->text == "Light | dark" && e->priority == 0);  // not a number: part of the text
    CHECK(!ParseDescLine("; a comment").has_value());
    CHECK(!ParseDescLine("# heading").has_value());
    CHECK(!ParseDescLine("nonsense").has_value());
    CHECK(!ParseDescLine("0xZZ~a.esp|text").has_value());
}

TEST(CleanIncantation_StripsMarkup)
{
    CHECK_EQ(CleanIncantation("<font color='#aaa'>Incantation: \"Fus  ro\n dah\"</font>"), std::string("Fus ro dah"));
    CHECK_EQ(CleanIncantation("[pagebreak]Let it burn_"), std::string("Let it burn"));
    CHECK_EQ(LetterCount("Fus, ro dah!"), std::size_t(8));
}

TEST(ReadTheSpellIncantation_Format)
{
    const auto e = ParseDescLine(
        "BaneoftheUndead|<p> </p><font face='$MageScriptFont'> <font size='16'>IN RIGHTEOUS FERVOR LET POWER RISE</font><p> </p>"
        "<font face='$EverywhereFont'>\"In righteous fervor, let power rise\"|1");
    CHECK(e.has_value());
    CHECK_EQ(e->editorID, std::string("BaneoftheUndead"));
    CHECK_EQ(e->priority, 1);
    CHECK_EQ(CleanIncantation(e->text), std::string("In righteous fervor, let power rise"));
    // no priority, a leading space, an exclamation mark
    const auto a = ParseDescLine(" WB_Alt_Detection1_Spell_Alarm|<font face='$EverywhereFont'>\"Sentinel cry, awaken all!\"");
    CHECK(a.has_value() && a->editorID == "WB_Alt_Detection1_Spell_Alarm");
    CHECK_EQ(CleanIncantation(a->text), std::string("Sentinel cry, awaken all!"));
    // an empty entry has no letters
    const auto empty = ParseDescLine("BanishDaedraLeftHand|<font face='$EverywhereFont'>\" \"|1");
    CHECK(empty.has_value() && LetterCount(CleanIncantation(empty->text)) == 0);
    // the comment above each entry names the spell
    CHECK_EQ(ParseDescComment("# Bane of the Undead [FormID: 0x08C1AB] #").value_or(""), std::string("Bane of the Undead"));
    CHECK(!ParseDescComment("# just a note").has_value());
}

TEST(DescLines_JoinsBrokenEntries)
{
    const auto lines = DescLines("# Almighty Bolt [FormID: 0x00085A] #\r\n_RM_AlmightyBolt|<font>\"From the heavens\r\nA searing strike, fierce and bold!\"|1\r\n\r\nNext|\"Ok\"|1");
    CHECK_EQ(lines.size(), std::size_t(4));
    const auto e = ParseDescLine(lines[1]);
    CHECK(e.has_value() && e->priority == 1);
    CHECK_EQ(CleanIncantation(e->text), std::string("From the heavens A searing strike, fierce and bold!"));
    CHECK(ParseDescLine(lines[3]).has_value());
}

namespace
{
    SpellTraits Spell(const char* a_name, School a_school, Element a_element, Theme a_theme, Delivery a_delivery, int a_level, bool a_area = false)
    {
        return { a_school, a_element, a_theme, a_delivery, a_level, a_area, Seed(std::string("Test.esp:") + a_name), a_name };
    }
}

TEST(Scribe_StableAndWithinLimits)
{
    const auto flames = Spell("Flames", School::kDestruction, Element::kFire, Theme::kDamage, Delivery::kAimed, 0);
    Scribe     a, b;
    CHECK_EQ(a.Write(flames, "A gout of fire."), b.Write(flames, "A gout of fire."));  // the same spell reads the same
    for (int theme = 0; theme < static_cast<int>(Theme::kCount); ++theme) {
        for (int level = 0; level <= 4; ++level) {
            Scribe     scribe;
            const auto spell = Spell("Vortex", static_cast<School>(theme % 6), static_cast<Element>(level % 4), static_cast<Theme>(theme),
                static_cast<Delivery>(level), level, level == 4);
            const auto line = scribe.Write(spell, "Deals damage to the target.", 104);
            CHECK(!line.empty());
            CHECK(line.size() <= 104);
            CHECK(line.find("let let") == std::string::npos);
            CHECK(line.find(",,") == std::string::npos);
            CHECK(std::isupper(static_cast<unsigned char>(line[0])));
        }
    }
}

TEST(Scribe_LongerForHigherLevels)
{
    std::size_t novice = 0, master = 0;
    for (int i = 0; i < 20; ++i) {
        Scribe     s1, s2;
        const auto name = "Spell" + std::to_string(i);
        novice += s1.Write(Spell(name.c_str(), School::kDestruction, Element::kFrost, Theme::kDamage, Delivery::kAimed, 0), "").size();
        master += s2.Write(Spell(name.c_str(), School::kDestruction, Element::kFrost, Theme::kDamage, Delivery::kAimed, 4), "").size();
    }
    CHECK(master > novice * 2);
}

TEST(Scribe_NoRepetitionWithinAMod)
{
    const char* names[] = { "Ember Bolt", "Fire Lance", "Flame Wave", "Inferno", "Burning Hands", "Ignite", "Pyroclasm", "Scorching Ray", "Heat Wave",
        "Cinder Storm", "Flame Burst", "Hellfire" };
    Scribe                scribe;
    std::set<std::string> lines, openings;
    for (int i = 0; i < 12; ++i) {
        const auto line = scribe.Write(Spell(names[i], School::kDestruction, Element::kFire, Theme::kDamage, Delivery::kAimed, i % 5), "A burst of fire.");
        lines.insert(line);
        openings.insert(line.substr(0, line.find(',')));
        CHECK(line.find("dark sea") == std::string::npos);  // "Heat Wave" is no water spell
    }
    CHECK_EQ(lines.size(), std::size_t(12));
    CHECK(openings.size() >= 10);
}

TEST(Scribe_ReadsTheSpell)
{
    const auto concepts = [](const SpellTraits& a_spell, const char* a_desc) { return Scribe::ConceptsOf(a_spell, a_desc); };
    const auto has = [](const std::vector<std::string>& a_list, const char* a_name) { return std::ranges::find(a_list, a_name) != a_list.end(); };
    // a lunar Restoration spell is about the moon
    CHECK_EQ(concepts(Spell("Moonbeam", School::kRestoration, Element::kNone, Theme::kGeneric, Delivery::kAimed, 2), "A beam of lunar light that damages undead.")[0],
        std::string("moon"));
    // "storm" in a fire spell's name is no lightning
    CHECK(!has(concepts(Spell("Fire Storm", School::kDestruction, Element::kFire, Theme::kDamage, Delivery::kSelf, 4, true), "A fiery explosion."), "shock"));
    // what a description excludes is not what the spell is
    CHECK(!has(concepts(Spell("Healing Hands", School::kRestoration, Element::kNone, Theme::kHeal, Delivery::kAimed, 1),
                   "Heals the target 10 points per second, but not undead, atronachs or machines."),
        "undead"));
    // a ward does not borrow a drain spell's hunger
    CHECK(!has(concepts(Spell("Lesser Ward", School::kRestoration, Element::kNone, Theme::kWard, Delivery::kSelf, 1), "Spell absorbs 40 points of damage."), "drain"));
    // mod words bring their imagery
    CHECK_EQ(concepts(Spell("Astral Comet", School::kDestruction, Element::kNone, Theme::kDamage, Delivery::kAimed, 2), "Astral energy.")[0], std::string("star"));
    // a ward speaks of no storm (the user's example), whatever it picks
    for (int i = 0; i < 40; ++i) {
        Scribe     scribe;
        const auto name = "Ward" + std::to_string(i);
        CHECK(scribe.Write(Spell(name.c_str(), School::kRestoration, Element::kNone, Theme::kWard, Delivery::kSelf, i % 5), "Absorbs spell damage.").find("storm") ==
              std::string::npos);
    }
}

TEST(Scribe_Rhymes)
{
    CHECK_EQ(Scribe::RhymeOf("In winter's bite"), Scribe::RhymeOf("take flight"));
    CHECK_EQ(Scribe::RhymeOf("my foe"), Scribe::RhymeOf("fall like snow"));
    CHECK_EQ(Scribe::RhymeOf("the restless dead"), Scribe::RhymeOf("flare and spread"));
    CHECK(Scribe::RhymeOf("burn") != Scribe::RhymeOf("rise"));
}
