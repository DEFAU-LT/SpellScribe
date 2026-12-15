#include "core/Scribe.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <limits>
#include <map>
#include <optional>
#include <set>

namespace core
{
    namespace
    {
        constexpr std::string_view kLexiconText =
#include "core/Lexicon.inc"
            ;

        enum class Kind
        {
            kAny,
            kHarm,
            kSelf,
            kOther,
            kAlly,
            kSummon,
        };

        struct Concept
        {
            std::string              name;
            Kind                     kind{ Kind::kAny };
            std::vector<std::string> words, scenes, images, rises, strikes, targets, says;
        };

        std::string Lower(std::string_view a_s)
        {
            std::string out(a_s);
            for (auto& c : out) {
                c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
            }
            return out;
        }

        std::string Trim(std::string_view a_s)
        {
            while (!a_s.empty() && std::isspace(static_cast<unsigned char>(a_s.front()))) {
                a_s.remove_prefix(1);
            }
            while (!a_s.empty() && std::isspace(static_cast<unsigned char>(a_s.back()))) {
                a_s.remove_suffix(1);
            }
            return std::string(a_s);
        }

        std::vector<std::string> SplitList(std::string_view a_s)
        {
            std::vector<std::string> out;
            std::size_t              start = 0;
            while (start <= a_s.size()) {
                auto end = a_s.find(';', start);
                if (end == std::string_view::npos) {
                    end = a_s.size();
                }
                auto item = Trim(a_s.substr(start, end - start));
                if (!item.empty()) {
                    out.push_back(std::move(item));
                }
                start = end + 1;
            }
            return out;
        }

        // ---- the phrase library -------------------------------------------------------------------
        class Lexicon
        {
        public:
            static const Lexicon& Get()
            {
                static const Lexicon lexicon;
                return lexicon;
            }

            const Concept* Find(std::string_view a_name) const
            {
                for (const auto& c : _concepts) {
                    if (c.name == a_name) {
                        return &c;
                    }
                }
                return nullptr;
            }

            const std::vector<Concept>& All() const { return _concepts; }

        private:
            Lexicon()
            {
                Concept*    current = nullptr;
                std::size_t start = 0;
                while (start < kLexiconText.size()) {
                    auto end = kLexiconText.find('\n', start);
                    if (end == std::string_view::npos) {
                        end = kLexiconText.size();
                    }
                    const auto line = Trim(kLexiconText.substr(start, end - start));
                    start = end + 1;
                    if (line.empty() || line.front() == '#') {
                        continue;
                    }
                    if (line.front() == '@') {
                        current = &_concepts.emplace_back();
                        current->name = line.substr(1);
                        continue;
                    }
                    const auto colon = line.find(':');
                    if (!current || colon == std::string::npos) {
                        continue;
                    }
                    const auto key = Trim(std::string_view(line).substr(0, colon));
                    const auto value = std::string_view(line).substr(colon + 1);
                    if (key == "kind") {
                        const auto k = Trim(value);
                        current->kind = k == "harm" ? Kind::kHarm : k == "self" ? Kind::kSelf : k == "other" ? Kind::kOther : k == "ally" ? Kind::kAlly :
                                        k == "summon" ? Kind::kSummon : Kind::kAny;
                    } else {
                        auto list = SplitList(value);
                        auto* field = key == "words" ? &current->words : key == "scene" ? &current->scenes : key == "image" ? &current->images :
                                      key == "rise" ? &current->rises : key == "strike" ? &current->strikes : key == "target" ? &current->targets :
                                      key == "say" ? &current->says : nullptr;
                        if (field) {
                            if (key == "words") {
                                for (auto& w : list) {
                                    w = Lower(w);
                                }
                            }
                            field->insert(field->end(), list.begin(), list.end());
                        }
                    }
                }
            }

            std::vector<Concept> _concepts;
        };

        // ---- small helpers ----------------------------------------------------------------------
        std::uint32_t Mix(std::uint32_t a_seed, std::uint32_t a_salt)
        {
            std::uint32_t x = a_seed ^ (a_salt * 0x9E3779B9u) ^ 0x85EBCA6Bu;
            x ^= x >> 16;
            x *= 0x7FEB352Du;
            x ^= x >> 15;
            x *= 0x846CA68Bu;
            x ^= x >> 16;
            return x;
        }

        std::uint32_t HashText(std::string_view a_s)
        {
            std::uint32_t h = 2166136261u;
            for (const char c : a_s) {
                h ^= static_cast<std::uint8_t>(c);
                h *= 16777619u;
            }
            return h;
        }

        std::vector<std::string> WordsOf(std::string_view a_text)
        {
            std::vector<std::string> out;
            std::string              w;
            for (const char c : a_text) {
                if (std::isalpha(static_cast<unsigned char>(c)) || c == '\'') {
                    w.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(c))));
                } else if (!w.empty()) {
                    out.push_back(std::move(w));
                    w.clear();
                }
            }
            if (!w.empty()) {
                out.push_back(std::move(w));
            }
            return out;
        }

        // " words joined " for phrase matching on word boundaries
        std::string Padded(std::string_view a_text)
        {
            std::string out = " ";
            for (const auto& w : WordsOf(a_text)) {
                out += w + " ";
            }
            return out;
        }

        int CountHits(const Concept& a_concept, const std::string& a_padded, bool a_inside = false)
        {
            int hits = 0;
            for (const auto& w : a_concept.words) {
                if (a_padded.find(" " + w + " ") != std::string::npos) {
                    ++hits;
                } else if (a_inside && w.size() >= 4 && w.find(' ') == std::string::npos && a_padded.find(" " + w) != std::string::npos) {
                    ++hits;  // a name word that begins with it: "Moonbeam", "Firestorm"
                }
            }
            return hits;
        }

        std::string Capitalized(std::string a_s)
        {
            if (!a_s.empty()) {
                a_s[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(a_s[0])));
            }
            return a_s;
        }

        // an image is written as it is said ("the red flame", "Anu's ember", "peace")
        std::string AsSubject(const std::string& a_image)
        {
            return a_image;
        }

        // spoken to, the article goes: "Red flame, burn bright"
        std::string AsCalled(const std::string& a_image)
        {
            for (const char* article : { "the ", "a ", "an " }) {
                if (a_image.starts_with(article)) {
                    return a_image.substr(std::string_view(article).size());
                }
            }
            return a_image;
        }

        // ---- reading a spell --------------------------------------------------------------------
        std::string PrimaryConcept(const SpellTraits& a_spell)
        {
            switch (a_spell.theme) {
            case Theme::kDamage:
                switch (a_spell.element) {
                case Element::kFire: return "fire";
                case Element::kFrost: return "frost";
                case Element::kShock: return "shock";
                default: return "";  // the words decide (poison, astral, blood...), else arcane
                }
            case Theme::kHeal: return "heal";
            case Theme::kWard: return "ward";
            case Theme::kTurnUndead: return "undead";
            case Theme::kArmor: return "armor";
            case Theme::kDetect: return "sight";
            case Theme::kLight: return "light";
            case Theme::kTelekinesis: return "motion";
            case Theme::kParalysis: return "bind";
            case Theme::kSummon: return "summon";
            case Theme::kReanimate: return "raise";
            case Theme::kBoundWeapon: return "weapon";
            case Theme::kSoulTrap: return "soul";
            case Theme::kCommand: return "summon";
            case Theme::kBanish: return "banish";
            case Theme::kCalm: return "calm";
            case Theme::kFear: return "fear";
            case Theme::kFrenzy: return "frenzy";
            case Theme::kCourage: return "courage";
            case Theme::kInvisibility: return "invisible";
            case Theme::kNightEye:
            case Theme::kGuide: return "sight";
            case Theme::kCure: return "cure";
            case Theme::kCloak: return "cloak";
            case Theme::kRune: return "rune";
            case Theme::kWall: return "wall";
            case Theme::kSlowTime: return "time";
            case Theme::kEtherealize: return "shadow";
            case Theme::kMuffle: return "silence";
            case Theme::kWaterBreathing: return "water";
            default: break;
            }
            switch (a_spell.school) {
            case School::kAlteration: return "change";
            case School::kConjuration: return "void";
            case School::kIllusion: return "mind";
            case School::kRestoration: return "heal";
            default: return "";
            }
        }

        std::string ElementConcept(Element a_element)
        {
            switch (a_element) {
            case Element::kFire: return "fire";
            case Element::kFrost: return "frost";
            case Element::kShock: return "shock";
            default: return "";
            }
        }

        // words of a name that are about the casting, not the thing ("Conjure Flame Atronach")
        bool CastingWord(const std::string& a_word)
        {
            static constexpr std::array kWords = { "conjure", "summon", "call", "raise", "reanimate", "spell", "tome", "cast", "lesser", "greater",
                "mass", "grand", "minor", "major", "expert", "master", "novice", "adept", "apprentice", "i", "ii", "iii", "iv", "v" };
            return std::ranges::any_of(kWords, [&](const char* w) { return a_word == w; });
        }

        // the spell's name as the subject of "let ... <verb>", when it names a thing
        std::optional<std::string> NameSubject(const SpellTraits& a_spell, const std::string& a_primary)
        {
            static const std::set<std::string> kNamable = { "fire", "frost", "shock", "star", "poison", "wind", "water", "earth", "moon", "blood",
                "death", "summon", "weapon", "ward", "light", "rune", "wall", "cloak", "sun", "shadow", "nature", "arcane", "void" };
            if (!kNamable.contains(a_primary)) {
                return std::nullopt;
            }
            // names that start with a verb read badly as a subject ("let Calm soothe" works, "let Turn Undead" not)
            static constexpr std::array kVerbStarts = { "turn", "detect", "heal", "cure", "fast", "close", "banish", "expel", "frighten", "pacify",
                "rally", "paralyze", "muffle", "transmute", "slow", "repel", "fury", "fear", "calm", "become", "make", "create", "absorb", "drain" };
            std::vector<std::string> kept;
            for (const auto& word : WordsOf(a_spell.name)) {
                if (!CastingWord(word)) {
                    kept.push_back(word);
                }
            }
            if (kept.empty() || kept.size() > 3 || std::ranges::any_of(kVerbStarts, [&](const char* v) { return kept[0] == v; })) {
                return std::nullopt;
            }
            // as written in the name (capitals kept): find the kept words in order
            std::string out;
            std::string current;
            const auto  flush = [&]() {
                if (!current.empty()) {
                    if (!CastingWord(Lower(current))) {
                        out += (out.empty() ? "" : " ") + current;
                    }
                    current.clear();
                }
            };
            for (const char c : a_spell.name) {
                if (std::isalpha(static_cast<unsigned char>(c)) || c == '\'') {
                    current.push_back(c);
                } else {
                    flush();
                }
            }
            flush();
            if (out.empty() || out.size() > 24) {
                return std::nullopt;
            }
            return out;
        }

        struct Reading
        {
            const Concept*              primary{ nullptr };
            std::vector<const Concept*> others;  // element, materials, the words of name and description
            Kind                        kind{ Kind::kAny };
        };

        // what a description excludes is not what the spell is ("..., but not undead, atronachs")
        std::string WithoutExceptions(std::string_view a_description)
        {
            std::string text = Lower(a_description);
            for (const char* cut : { "but not", ", not ", "except", "unless", "excluding", "does not affect", "doesn't affect", "immune" }) {
                if (const auto at = text.find(cut); at != std::string::npos) {
                    const auto end = text.find_first_of(".;", at);
                    text.erase(at, end == std::string::npos ? std::string::npos : end - at);
                }
            }
            return text;
        }

        bool Agree(Kind a_a, Kind a_b)
        {
            const auto harmful = [](Kind k) { return k == Kind::kHarm; };
            const auto kindly = [](Kind k) { return k == Kind::kSelf || k == Kind::kOther || k == Kind::kAlly; };
            return !((harmful(a_a) && kindly(a_b)) || (kindly(a_a) && harmful(a_b)));
        }

        Reading Read(const SpellTraits& a_spell, std::string_view a_description)
        {
            const auto& lex = Lexicon::Get();
            Reading     r;
            auto        primaryName = PrimaryConcept(a_spell);
            // the words: the name counts double
            const auto name = Padded(a_spell.name);
            const auto desc = Padded(WithoutExceptions(a_description));
            std::vector<std::pair<int, const Concept*>> scored;
            for (const auto& c : lex.All()) {
                const int score = CountHits(c, name, true) * 2 + CountHits(c, desc);
                if (score > 0) {
                    scored.emplace_back(score, &c);
                }
            }
            std::ranges::stable_sort(scored, [](const auto& a, const auto& b) { return a.first > b.first; });
            const bool generic = a_spell.theme == Theme::kGeneric;
            if (primaryName.empty() || generic) {
                // damage without an element, generic spells: the strongest word decides
                static const std::set<std::string> kActions = { "poison", "sun", "shadow", "void", "star", "moon", "blood", "death", "drain", "curse",
                    "earth", "water", "wind", "nature", "soul", "mind", "fire", "frost", "shock", "undead", "heal", "ward", "light", "change", "time",
                    "motion", "sight", "bind", "fear", "calm", "frenzy", "courage", "invisible", "silence", "cure", "banish" };
                for (const auto& [score, c] : scored) {
                    if (kActions.contains(c->name)) {
                        primaryName = c->name;
                        break;
                    }
                }
                if (primaryName.empty()) {
                    primaryName = "arcane";
                }
            }
            r.primary = lex.Find(primaryName);
            if (!r.primary) {
                r.primary = lex.Find("arcane");
            }
            const auto elementName = ElementConcept(a_spell.element);
            const auto otherElement = [&](const Concept* a_c) {
                return !elementName.empty() && (a_c->name == "fire" || a_c->name == "frost" || a_c->name == "shock") && a_c->name != elementName;
            };
            const auto add = [&](const Concept* a_c) {
                if (a_c && a_c != r.primary && !otherElement(a_c) && Agree(r.primary->kind, a_c->kind) &&
                    std::ranges::find(r.others, a_c) == r.others.end() && r.others.size() < 3) {
                    r.others.push_back(a_c);
                }
            };
            add(lex.Find(ElementConcept(a_spell.element)));
            for (const auto& [score, c] : scored) {
                add(c);
            }
            r.kind = r.primary->kind;
            if (r.kind == Kind::kAny && !r.others.empty() && r.others[0]->kind != Kind::kAny) {
                r.kind = r.others[0]->kind;
            }
            // a self spell sent to others (Heal Other, Healing Hands): its targets are others
            if (r.kind == Kind::kSelf && a_spell.delivery != Delivery::kSelf) {
                r.kind = Kind::kOther;
            }
            return r;
        }

        // ---- candidates ---------------------------------------------------------------------------
        struct Part
        {
            std::string              text;
            std::string              rhyme;
            std::vector<std::string> keys;  // phrases it uses (for repetition)
            int                      form{ 0 };
            int                      penalty{ 0 };  // a less fitting choice
        };

        std::vector<std::string> DefaultTargets(Kind a_kind, const SpellTraits& a_spell)
        {
            switch (a_kind) {
            case Kind::kHarm:
                return a_spell.area ? std::vector<std::string>{ "all who stand near", "every foe", "all before me" } :
                                      std::vector<std::string>{ "my foe", "the foe", "their flesh", "mine enemy" };
            case Kind::kSelf: return { "this flesh", "my form", "me" };
            case Kind::kOther: return a_spell.area ? std::vector<std::string>{ "all near me", "my companions" } : std::vector<std::string>{ "thee", "my kin", "the wounded" };
            case Kind::kAlly: return { "my allies", "my kin" };
            default: return {};
            }
        }

        template <class F>
        void ForPools(const Reading& a_r, F a_fn)
        {
            a_fn(a_r.primary);
            for (const auto* c : a_r.others) {
                a_fn(c);
            }
        }

        // the first concept (primary, then the others) that has this field
        std::vector<std::string> FirstWith(const Reading& a_r, std::vector<std::string> Concept::* a_field)
        {
            if (!(a_r.primary->*a_field).empty()) {
                return a_r.primary->*a_field;
            }
            for (const auto* c : a_r.others) {
                if (!(c->*a_field).empty()) {
                    return c->*a_field;
                }
            }
            return {};
        }

        bool Overlap(const std::string& a, const std::string& b);

        std::vector<Part> Clauses(const Reading& a_r, const SpellTraits& a_spell, std::string_view a_description)
        {
            std::vector<Part> out;
            const auto        rises = FirstWith(a_r, &Concept::rises);
            const auto        strikes = FirstWith(a_r, &Concept::strikes);
            auto              targets = FirstWith(a_r, &Concept::targets);
            if (targets.empty()) {
                targets = DefaultTargets(a_r.kind, a_spell);
            }
            // seeing spells see what their words say
            if (a_r.primary->name == "sight") {
                const auto words = Padded(std::string(a_spell.name) + " " + std::string(a_description));
                if (words.find(" dead ") != std::string::npos || words.find(" undead ") != std::string::npos) {
                    targets = { "the dead", "the restless dead", "the buried dead" };
                } else if (words.find(" life ") != std::string::npos || words.find(" living ") != std::string::npos) {
                    targets = { "the living", "every beating heart", "all that breathes" };
                }
            }
            const auto name = NameSubject(a_spell, a_r.primary->name);
            static const std::set<std::string> kMaterials = { "oak", "iron", "ebony", "dragon", "earth" };

            // the images each list of rises may speak of: a concept's rises go with its own images (the
            // undead "return to dust", the red flame does not); a concept without images (a cloak) borrows
            const auto imagesFor = [&](const Concept* a_c) {
                std::vector<std::string> images = a_c->images;
                if (a_c == a_r.primary && a_c->name == "armor") {
                    for (const auto* o : a_r.others) {
                        if (kMaterials.contains(o->name)) {
                            images = o->images;  // Oakflesh speaks of oak
                            break;
                        }
                    }
                }
                if (images.empty()) {
                    for (const auto* o : a_r.others) {
                        images.insert(images.end(), o->images.begin(), o->images.end());
                    }
                }
                if (images.empty()) {
                    images = Lexicon::Get().Find("arcane")->images;
                }
                return images;
            };

            const auto addRises = [&](const Concept* a_c, const std::vector<std::string>& a_rises, int a_penalty) {
                const auto images = imagesFor(a_c);
                for (const auto& rise : a_rises) {
                    // 1: "let Frost Vortex take flight" / "let the red flame burn"
                    if (name && a_c == a_r.primary) {
                        out.push_back({ "let " + *name + " " + rise, Scribe::RhymeOf(rise), { "r:" + rise, "name" }, 1, a_penalty });
                    }
                    for (std::size_t i = 0; i < images.size() && i < 8; ++i) {
                        if (!Overlap(images[i], rise)) {
                            out.push_back({ "let " + AsSubject(images[i]) + " " + rise, Scribe::RhymeOf(rise), { "r:" + rise, "i:" + images[i] }, 1, a_penalty });
                            // 3: "Red flame, burn bright" (spoken to)
                            out.push_back({ AsCalled(images[i]) + ", " + rise, Scribe::RhymeOf(rise), { "r:" + rise, "i:" + images[i] }, 3, a_penalty });
                        }
                    }
                }
            };
            if (!rises.empty()) {
                const Concept* owner = !a_r.primary->rises.empty() ? a_r.primary : nullptr;
                if (!owner) {
                    for (const auto* o : a_r.others) {
                        if (!o->rises.empty()) {
                            owner = o;
                            break;
                        }
                    }
                }
                addRises(owner ? owner : a_r.primary, rises, 0);
            }
            // the other concepts' own pairs too, a little less often (Bane of the Undead burns as well)
            for (const auto* o : a_r.others) {
                if (!o->rises.empty() && !o->images.empty() && o != (a_r.primary->rises.empty() ? nullptr : a_r.primary)) {
                    addRises(o, o->rises, 12);
                }
            }

            // 2: "sear my foe"
            for (const auto& strike : strikes) {
                for (const auto& target : targets) {
                    if (!Overlap(strike, target)) {
                        out.push_back({ strike + " " + target, Scribe::RhymeOf(target), { "s:" + strike, "t:" + target }, 2 });
                    }
                }
            }
            // 4: whole clauses ("turn my flesh to ebony"): materials first
            const auto fill = imagesFor(a_r.primary);
            for (const auto& say : a_r.primary->says) {
                if (const auto slot = say.find("{image}"); slot != std::string::npos) {
                    for (std::size_t i = 0; i < fill.size() && i < 4; ++i) {
                        auto text = say;
                        text.replace(slot, 7, fill[i]);
                        out.push_back({ text, Scribe::RhymeOf(text), { "y:" + say, "i:" + fill[i] }, 4 });
                    }
                } else {
                    out.push_back({ say, Scribe::RhymeOf(say), { "y:" + say }, 4 });
                }
            }
            return out;
        }

        std::vector<Part> Scenes(const Reading& a_r)
        {
            std::vector<Part> out;
            // the others first: an element or material colours the scene (a Flame Atronach in fire)
            for (const auto* c : a_r.others) {
                for (const auto& s : c->scenes) {
                    out.push_back({ s, Scribe::RhymeOf(s), { "c:" + s }, 0 });
                }
            }
            for (const auto& s : a_r.primary->scenes) {
                out.push_back({ s, Scribe::RhymeOf(s), { "c:" + s }, 0 });
            }
            if (out.empty()) {
                for (const auto& s : Lexicon::Get().Find("arcane")->scenes) {
                    out.push_back({ s, Scribe::RhymeOf(s), { "c:" + s }, 0 });
                }
            }
            return out;
        }

        const std::vector<std::string>& Closings()
        {
            static const std::vector<std::string> closings = { "so it is spoken", "by my word and will", "now and evermore", "as the stars decree",
                "and so it shall be", "let it be so", "until the end of days", "by my blood and bone", "this I command", "hear me and obey",
                "as it was written", "by the old law" };
            return closings;
        }

        // content words, to keep one line from saying "veil" twice
        std::set<std::string> ContentWords(std::string_view a_text)
        {
            static const std::set<std::string> kSmall = { "the", "and", "with", "from", "this", "that", "into", "upon", "my", "me", "of", "in", "by",
                "let", "to", "a", "all", "who", "near", "thy", "thee", "where", "through", "beneath", "its", "their", "as", "so", "it", "is", "for",
                "are", "you", "his", "her", "him", "our", "not", "one", "now", "and" };
            std::set<std::string> out;
            for (auto& w : WordsOf(a_text)) {
                if (w.size() >= 3 && !kSmall.contains(w)) {
                    if (w.ends_with("'s")) {
                        w.resize(w.size() - 2);
                    }
                    out.insert(w);
                }
            }
            return out;
        }

        bool Overlap(const std::string& a, const std::string& b)
        {
            const auto wa = ContentWords(a);
            const auto stem = [](const std::string& w) { return w.size() >= 4 ? w.substr(0, 4) : w; };  // "burning" / "burn"
            std::set<std::string> stems;
            for (const auto& w : wa) {
                stems.insert(stem(w));
            }
            for (const auto& w : ContentWords(b)) {
                if (wa.contains(w) || stems.contains(stem(w))) {
                    return true;
                }
            }
            return false;
        }
    }

    std::string Scribe::RhymeOf(std::string_view a_phrase)
    {
        auto words = WordsOf(a_phrase);
        if (words.empty()) {
            return "";
        }
        auto w = words.back();
        if (w.ends_with("'s")) {
            w.resize(w.size() - 2);
        }
        // endings that sound alike (longest first)
        static const std::vector<std::pair<std::string, std::string>> kClasses = {
            { "ight", "AIT" }, { "ite", "AIT" }, { "yte", "AIT" }, { "eyes", "AIZ" }, { "ise", "AIZ" }, { "ize", "AIZ" }, { "ies", "AIZ" },
            { "ame", "EIM" }, { "aim", "EIM" }, { "ade", "EID" }, { "aid", "EID" }, { "ayed", "EID" }, { "eigh", "EI" }, { "ey", "EI" }, { "ay", "EI" },
            { "ore", "OR" }, { "oar", "OR" }, { "our", "OR" }, { "war", "OR" }, { "all", "OL" }, { "awl", "OL" }, { "ow", "OU" }, { "oe", "OU" },
            { "ough", "OU" }, { "ound", "AUND" }, { "ain", "EIN" }, { "ane", "EIN" }, { "eign", "EIN" }, { "ead", "ED" }, { "ed", "ED" },
            { "eath", "ETH" }, { "ath", "ATH" }, { "ill", "IL" }, { "ark", "ARK" }, { "ear", "IR" }, { "eer", "IR" }, { "ere", "IR" }, { "one", "OUN" },
            { "own", "OUN" }, { "oan", "OUN" }, { "ell", "EL" }, { "urn", "URN" }, { "earn", "URN" }, { "ire", "AIR" }, { "yre", "AIR" }, { "ast", "AST" },
            { "and", "AND" }, { "ood", "UD" }, { "ust", "UST" }, { "ind", "AIND" }, { "orm", "ORM" }, { "old", "OULD" }, { "eal", "IL2" }, { "eel", "IL2" },
            { "ee", "I" }, { "ea", "I" }, { "ie", "AI" }, { "y", "AI" }, { "ead", "ED" }, { "esh", "ESH" }, { "oul", "OUL" }, { "ole", "OUL" },
            { "ift", "IFT" }, { "ong", "ONG" }, { "ace", "EIS" }, { "ase", "EIS" }, { "eep", "IP" }, { "ep", "EP" }, { "ar", "AR" }, { "orth", "ORTH" },
            { "ance", "ANS" }, { "ence", "ENS" }, { "ow", "OU" }, { "o", "OU" }, { "est", "EST" }, { "ent", "ENT" }, { "art", "ART" }, { "eart", "ART" },
        };
        // a few words that sound unlike their spelling
        static const std::map<std::string, std::string> kWords = { { "foe", "OU" }, { "woe", "OU" }, { "go", "OU" }, { "below", "OU" }, { "snow", "OU" },
            { "glow", "OU" }, { "flow", "OU" }, { "know", "OU" }, { "now", "AU" }, { "how", "AU" }, { "vow", "AU" }, { "brow", "AU" }, { "dead", "ED" },
            { "dread", "ED" }, { "bled", "ED" }, { "fled", "ED" }, { "spread", "ED" }, { "said", "ED" }, { "me", "I" }, { "thee", "I" }, { "be", "I" },
            { "decree", "I" }, { "sea", "I" }, { "free", "I" }, { "flesh", "ESH" }, { "fresh", "ESH" }, { "heart", "ART" }, { "eye", "AI" },
            { "sky", "AI" }, { "high", "AI" }, { "die", "AI" }, { "fly", "AI" }, { "lie", "AI" }, { "nigh", "AI" }, { "enemy", "I" } };
        if (const auto it = kWords.find(w); it != kWords.end()) {
            return it->second;
        }
        for (const auto& [ending, cls] : kClasses) {
            if (w.size() > ending.size() && w.ends_with(ending)) {
                return cls;
            }
            if (w == ending) {
                return cls;
            }
        }
        return w.size() >= 3 ? w.substr(w.size() - 3) : w;
    }

    std::vector<std::string> Scribe::ConceptsOf(const SpellTraits& a_spell, std::string_view a_description)
    {
        const auto               r = Read(a_spell, a_description);
        std::vector<std::string> out{ r.primary->name };
        for (const auto* c : r.others) {
            out.push_back(c->name);
        }
        return out;
    }

    std::string Scribe::Write(const SpellTraits& a_spell, std::string_view a_description, std::size_t a_maxChars)
    {
        const auto r = Read(a_spell, a_description);
        const auto clauses = Clauses(r, a_spell, a_description);
        const auto scenes = Scenes(r);
        if (clauses.empty()) {
            return {};
        }
        static constexpr std::array<std::size_t, 5> kTarget = { 34, 56, 72, 88, 104 };  // length per level
        const int   level = std::clamp(a_spell.level, 0, 4);
        const auto  cap = std::min(a_maxChars, kTarget[level] + 8);
        const auto  seed = a_spell.seed;
        // how much this spell cares for rhyme (some lines rhyme, some do not, like a human hand)
        const int rhymeWeight = (Mix(seed, 91) % 10) < 7 ? 14 : 3;

        const auto usage = [&](const Part& a_p) {
            int u = 0;
            for (const auto& k : a_p.keys) {
                if (const auto it = _used.find(k); it != _used.end()) {
                    u += it->second;
                }
            }
            return u;
        };
        const auto noise = [&](const std::string& a_text) { return static_cast<int>(Mix(seed, HashText(a_text)) % 9); };
        const auto remember = [&](const Part& a_p) {
            for (const auto& k : a_p.keys) {
                ++_used[k];
            }
        };
        const auto lengthPenalty = [&](std::size_t a_len) {
            const auto target = kTarget[level];
            const auto diff = a_len > target ? a_len - target : target - a_len;
            return static_cast<int>(diff / 6);
        };

        // the best few clauses first (least used, this spell's taste), then shapes are tried with them
        std::vector<std::pair<int, const Part*>> ranked;
        for (const auto& c : clauses) {
            int score = usage(c) * 16 + noise(c.text) + c.penalty;
            if (c.form == 4 && r.primary->name == "armor") {
                score -= 6;  // "turn my flesh to ebony"
            }
            if (c.form == 2 && r.primary->name == "sight") {
                score -= 6;  // "reveal the dead"
            }
            if (c.keys.size() > 1 && c.keys[1] == "name") {
                // summoned and bound things are called by name; other spells about half the time
                const bool named = r.primary->name == "summon" || r.primary->name == "weapon";
                score -= (Mix(seed, 7) % 10) < (named ? 8u : 5u) ? (named ? 15 : 9) : 0;
            }
            if (c.form == 3 && level >= 1) {
                score += 12;  // "Red flame, burn" reads best as the whole line
            }
            ranked.emplace_back(score, &c);
        }
        std::ranges::sort(ranked, [](const auto& a, const auto& b) { return a.first < b.first; });
        if (ranked.size() > 40) {
            ranked.resize(40);
        }

        std::vector<Part> closings;  // kept alive: the chosen parts are remembered after the search
        for (const auto& closing : Closings()) {
            closings.push_back({ closing, RhymeOf(closing), { "z:" + closing }, 5 });
        }

        std::string best;
        int         bestScore = std::numeric_limits<int>::max();
        std::vector<const Part*> bestParts;
        const auto consider = [&](std::vector<const Part*> a_parts, std::string a_text, int a_extra) {
            if (a_text.size() > cap) {
                return;
            }
            int score = a_extra + lengthPenalty(a_text.size());
            for (const auto* p : a_parts) {
                score += usage(*p) * 16;
            }
            score += noise(a_text);
            if (score < bestScore) {
                bestScore = score;
                best = std::move(a_text);
                bestParts = std::move(a_parts);
            }
        };

        if (level == 0) {
            for (const auto& [rank, c] : ranked) {
                consider({ c }, Capitalized(c->text), rank);
            }
        } else {
            for (const auto& [rank, c] : ranked) {
                for (const auto& s : scenes) {
                    if (Overlap(s.text, c->text)) {
                        continue;
                    }
                    const bool rhymed = s.rhyme == c->rhyme;
                    const auto pair = s.text + ", " + c->text;
                    const int  extra = rank + (rhymed ? 0 : rhymeWeight);
                    if (level <= 2) {
                        consider({ &s, c }, Capitalized(pair), extra);
                    } else if (level == 3) {
                        // + a closing, rhyming with the clause when it can
                        for (const auto& cl : closings) {
                            if (Overlap(cl.text, pair)) {
                                continue;
                            }
                            const int rhyme2 = (rhymed || cl.rhyme == c->rhyme) ? 0 : rhymeWeight / 2;
                            consider({ &s, c, &cl }, Capitalized(pair + ", " + cl.text), extra + rhyme2);
                        }
                    } else {
                        // master: scene, clause, a second clause of another shape (rhyming with the first)
                        for (const auto& [rank2, c2] : ranked) {
                            if (c2 == c || c2->form == c->form || Overlap(c2->text, pair)) {
                                continue;
                            }
                            const bool rhymed2 = c2->rhyme == c->rhyme;
                            const int  calledLast = c2->form == 3 ? 8 : 0;  // a spoken-to part ends a line badly
                            consider({ &s, c, c2 }, Capitalized(pair + ", " + c2->text), extra + rank2 / 2 + calledLast + (rhymed2 ? 0 : rhymeWeight));
                        }
                    }
                }
            }
        }
        if (best.empty()) {
            // nothing fits the cap: the shortest clause
            const Part* shortest = &clauses.front();
            for (const auto& c : clauses) {
                if (c.text.size() < shortest->text.size()) {
                    shortest = &c;
                }
            }
            best = Capitalized(shortest->text);
            bestParts = { shortest };
        }
        for (const auto* p : bestParts) {
            remember(*p);
        }
        return best;
    }
}
