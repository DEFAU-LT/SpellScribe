#include "engine/MagickaBar.h"

#include "Settings.h"

#include "SimpleIni.h"

#include <cstdlib>
#include <filesystem>
#include <thread>
#include <utility>

#ifndef NOMINMAX
#    define NOMINMAX
#endif
#include <windows.h>  // after the game headers (GetModuleHandleW: is TrueHUD loaded)

namespace engine::MagickaBar
{
    namespace
    {
        constexpr auto  kClip = "SpellScribeMagicka";
        constexpr float kHeight = 10.0f;     // the bar's thickness (the HUD's stage pixels)
        constexpr float kTickSeconds = 0.033f;
        constexpr float kFadeSeconds = 0.25f;
        constexpr float kFlashSeconds = 0.7f;

        // colours: the frame in old brass, the fill in the HUD's magicka blue
        constexpr std::uint32_t kFrame = 0xB8A47E;
        constexpr std::uint32_t kGround = 0x0A0D14;
        constexpr std::uint32_t kFill = 0x2F6FD0;
        constexpr std::uint32_t kGlint = 0x8CBBFF;
        constexpr std::uint32_t kCost = 0xA9CCFF;
        constexpr std::uint32_t kFlash = 0xD8402E;

        std::mutex g_lock;
        bool       g_wanted = false;  // shown (or fading in); false: fading out
        float      g_cost = 0.0f;
        float      g_flash = 0.0f;  // seconds of red left
        float      g_alpha = 0.0f;  // 0..1
        float      g_shown = -1.0f;  // the fill drawn (eases to the real value); -1: not drawn yet
        float      g_width = 0.0f;   // the width it was drawn at (redrawn when the setting changes)
        std::jthread g_ticker;

        bool Call(RE::GFxValue& a_obj, const char* a_name, std::initializer_list<RE::GFxValue> a_args, RE::GFxValue* a_result = nullptr)
        {
            std::vector<RE::GFxValue> args(a_args);
            return a_obj.Invoke(a_name, a_result, args.data(), args.size());
        }

        RE::GFxValue Child(RE::GFxValue& a_parent, const char* a_name)
        {
            RE::GFxValue depth;
            Call(a_parent, "getNextHighestDepth", {}, &depth);
            RE::GFxValue child;
            Call(a_parent, "createEmptyMovieClip", { RE::GFxValue(a_name), depth }, &child);
            return child;
        }

        // ---- the HUD's own bar, moved under the book -------------------------------------------------
        // Where a HUD keeps its magicka bar: vanilla built in, every other HUD a file in
        // Data/SKSE/Plugins/SpellScribe/HUD/*.ini ([MagickaBar]; keys left out keep vanilla's values). The
        // highest iPriority whose element is found wins; none found: our own bar (drawn below).
        struct Layout
        {
            std::string name = "vanilla";
            int         priority = 0;
            std::string element = "_root.HUDMovieBaseInstance.Magica";                  // the bar moved
            std::string percent = "_root.HUDMovieBaseInstance.SetMagickaMeterPercent";  // fills it: (percent, force)
            std::string require;      // a path only this HUD has (it shares the bar's path with others); empty: none
            std::string requireFile;  // a file only this overhaul ships (Data/...); empty: none
            float       skinOffsetX = 0.0f;  // [TrueHUD]: TrueHUD's look under the book, for this overhaul
            float       skinOffsetY = -15.0f;  // vanilla: a little higher, clear of the book menu's bottom line
            float       skinScale = 1.0f;
            float       offsetX = 0.0f;  // where it sits, from the place under the book (stage pixels)
            float       offsetY = -15.0f;  // vanilla: as skinOffsetY; the files' layouts read 0 when left out
            float       scale = 1.0f;  // its size, times the Length setting (the bar is fitted to that width)
            // the bar's frame where it is fully shown, held while it is under the book (vanilla fades a full
            // meter out: hudmenu.swf FadeOutMeter plays it back from "Pause"); empty: left to the HUD
            std::string keepShownFrame = "Pause";
        };

        // a path's name as UTF-8. path::string() converts to the system code page and throws
        // (std::system_error, "No mapping for the Unicode character...") for a name with a character
        // that code page can't hold: a file named in another script anywhere in Data
        std::string Utf8(const std::filesystem::path& a_path)
        {
            const auto text = a_path.u8string();
            return std::string(reinterpret_cast<const char*>(text.data()), text.size());
        }

        // the files in a folder; never throws (a range-for over directory_iterator throws on a bad entry)
        std::vector<std::filesystem::path> FilesIn(const std::filesystem::path& a_dir)
        {
            std::vector<std::filesystem::path> files;
            std::error_code                    ec;
            std::filesystem::directory_iterator it(a_dir, ec), end;
            for (; !ec && it != end; it.increment(ec)) {
                std::error_code fileEc;
                if (it->is_regular_file(fileEc)) {
                    files.push_back(it->path());
                }
            }
            return files;
        }

        std::vector<Layout> LoadLayouts()
        {
            std::vector<Layout> layouts{ Layout{} };
            for (const auto& file : FilesIn("Data/SKSE/Plugins/SpellScribe/HUD")) {
                if (file.extension() != ".ini") {
                    continue;
                }
                CSimpleIniA ini;
                ini.SetUnicode();
                if (ini.LoadFile(file.c_str()) < 0) {  // the wide path: any name opens
                    continue;
                }
                Layout l;
                l.name = ini.GetValue("MagickaBar", "sName", Utf8(file.stem()).c_str());
                l.priority = static_cast<int>(ini.GetLongValue("MagickaBar", "iPriority", 10));
                l.element = ini.GetValue("MagickaBar", "sElement", l.element.c_str());
                l.percent = ini.GetValue("MagickaBar", "sPercentFunction", l.percent.c_str());
                l.require = ini.GetValue("MagickaBar", "sRequire", "");
                l.requireFile = ini.GetValue("MagickaBar", "sRequireFile", "");
                l.skinOffsetX = static_cast<float>(ini.GetDoubleValue("TrueHUD", "fOffsetX", 0.0));
                l.skinOffsetY = static_cast<float>(ini.GetDoubleValue("TrueHUD", "fOffsetY", 0.0));
                l.skinScale = static_cast<float>(std::clamp(ini.GetDoubleValue("TrueHUD", "fScale", 1.0), 0.1, 5.0));
                l.offsetX = static_cast<float>(ini.GetDoubleValue("MagickaBar", "fOffsetX", 0.0));
                l.offsetY = static_cast<float>(ini.GetDoubleValue("MagickaBar", "fOffsetY", 0.0));
                l.scale = static_cast<float>(std::clamp(ini.GetDoubleValue("MagickaBar", "fScale", 1.0), 0.1, 5.0));
                l.keepShownFrame = ini.GetValue("MagickaBar", "sKeepShownFrame", "");
                layouts.push_back(std::move(l));
            }
            std::ranges::sort(layouts, [](const Layout& a, const Layout& b) { return a.priority != b.priority ? a.priority > b.priority : a.name < b.name; });
            return layouts;
        }

        const std::vector<Layout>& Layouts()
        {
            static std::vector<Layout> layouts = LoadLayouts();
            return layouts;
        }

        // the layout's HUD is this one: its own path found in the HUD, its own file installed
        bool Applies(RE::GFxMovieView* a_movie, const Layout& a_layout)
        {
            RE::GFxValue    found;
            std::error_code ec;
            if (!a_layout.require.empty() && !(a_movie->GetVariable(&found, a_layout.require.c_str()) && !found.IsUndefined())) {
                return false;
            }
            return a_layout.requireFile.empty() || std::filesystem::exists(a_layout.requireFile, ec);
        }

        struct Moved
        {
            Layout layout;
            double x{ 0 }, y{ 0 }, xscale{ 100 }, yscale{ 100 }, alpha{ 100 };
            double width{ 0 };  // its drawn width on the stage, as the HUD had it
            bool   visible{ true };
        };
        // TrueHUD's player widget draws bars of its own and, with "hide vanilla bars", keeps the HUD's
        // hidden: the HUD's bar would be moved under the book unseen. Its settings: MCM Helper's user file
        // over its defaults (bEnablePlayerWidget, bPlayerWidgetHideVanillaBars / ...ForceHideVanillaBars).
        bool TrueHudHidesVanillaBars()
        {
            if (!GetModuleHandleW(L"TrueHUD.dll")) {
                return false;
            }
            bool        enabled = true, hide = false;
            const char* files[] = { "Data/MCM/Config/TrueHUD/settings.ini", "Data/MCM/Settings/TrueHUD.ini" };  // defaults, then the player's
            for (const auto* file : files) {
                CSimpleIniA ini;
                ini.SetUnicode();
                if (ini.LoadFile(file) < 0) {
                    continue;
                }
                enabled = ini.GetBoolValue("PlayerWidget", "bEnablePlayerWidget", enabled);
                hide = ini.GetBoolValue("PlayerWidget", "bPlayerWidgetHideVanillaBars", hide) ||
                       ini.GetBoolValue("PlayerWidget", "bPlayerWidgetForceHideVanillaBars", false);
            }
            return enabled && hide;
        }

        std::optional<Moved> g_moved;
        int                  g_hiddenTicks = 0;  // ticks the moved bar was found hidden again by another mod   // the HUD's bar, moved here (its own place kept to put it back)
        int                  g_mode = 0;  // 0: not chosen yet, 1: the HUD's own bar, 2: ours

        double Number(RE::GFxValue& a_obj, const char* a_name, double a_default)
        {
            RE::GFxValue v;
            return a_obj.GetMember(a_name, &v) && v.IsNumber() ? v.GetNumber() : a_default;
        }

        // "a.b.Fn" called with a_args, on a.b
        bool CallPath(RE::GFxMovieView* a_movie, const std::string& a_path, std::initializer_list<RE::GFxValue> a_args)
        {
            const auto dot = a_path.rfind('.');
            if (dot == std::string::npos) {
                return false;
            }
            RE::GFxValue owner;
            if (!a_movie->GetVariable(&owner, a_path.substr(0, dot).c_str()) || !owner.IsObject()) {
                return false;
            }
            return Call(owner, a_path.substr(dot + 1).c_str(), a_args);
        }

        bool Element(RE::GFxMovieView* a_movie, const std::string& a_path, RE::GFxValue& a_out)
        {
            return a_movie->GetVariable(&a_out, a_path.c_str()) && a_out.IsDisplayObject();
        }

        // put the HUD's bar back where it was, as it was, filled as the game would
        void PutBack(RE::GFxMovieView* a_movie, float a_fraction)
        {
            if (!g_moved) {
                return;
            }
            RE::GFxValue el;
            if (Element(a_movie, g_moved->layout.element, el)) {
                el.SetMember("_x", RE::GFxValue(g_moved->x));
                el.SetMember("_y", RE::GFxValue(g_moved->y));
                el.SetMember("_xscale", RE::GFxValue(g_moved->xscale));
                el.SetMember("_yscale", RE::GFxValue(g_moved->yscale));
                el.SetMember("_alpha", RE::GFxValue(g_moved->alpha));
                el.SetMember("_visible", RE::GFxValue(g_moved->visible));
                CallPath(a_movie, g_moved->layout.percent, { RE::GFxValue(a_fraction * 100.0), RE::GFxValue(true) });
            }
            g_moved.reset();
        }

        // ---- TrueHUD's bar, its skin (an overhaul's too), made in the HUD -----------------------------------
        // TrueHUD draws the player's bars in its own menu (and keeps the HUD's hidden). Its widget file
        // (Interface/TrueHUD_Widgets.swf, whatever skin replaced it) is loaded into a clip of ours in the
        // HUD's movie, and a magicka bar made from its "LargeBar" symbol (class Widgets.TrueHUD_Bar:
        // init, setColor, setWidth, updatePercent(0..1, instant), playFlash), in TrueHUD's colours.
        constexpr auto  kSkinClip = "SpellScribeTrueHudBar";
        constexpr float kSkinLoadSeconds = 3.0f;

        struct TrueHudLook
        {
            double color = 0x2F6FD0, phantom = 0xCBCBCB, background = 0x1E1E1E, penalty = 0x5F0000, flash = 0x6F9FE0;
            double phantomDuration = 0.75;
            bool   phantomBars = true;
        };

        TrueHudLook ReadTrueHudLook()
        {
            TrueHudLook look;
            const char* files[] = { "Data/MCM/Config/TrueHUD/settings.ini", "Data/MCM/Settings/TrueHUD.ini" };  // defaults, then the player's
            const auto  hex = [](CSimpleIniA& a_ini, const char* a_key, double a_default) {
                const char* v = a_ini.GetValue("Colors", a_key, nullptr);
                if (!v || !*v) {
                    return a_default;
                }
                char*      end = nullptr;
                const auto n = std::strtoul(v, &end, 16);
                return end && end != v ? static_cast<double>(n) : a_default;
            };
            for (const auto* file : files) {
                CSimpleIniA ini;
                ini.SetUnicode();
                if (ini.LoadFile(file) < 0) {
                    continue;
                }
                look.color = hex(ini, "sMagickaColor", look.color);
                look.phantom = hex(ini, "sMagickaPhantomColor", look.phantom);
                look.background = hex(ini, "sMagickaBackgroundColor", look.background);
                look.penalty = hex(ini, "sMagickaPenaltyColor", look.penalty);
                look.flash = hex(ini, "sMagickaFlashColor", look.flash);
                look.phantomDuration = ini.GetDoubleValue("PlayerWidget", "fPlayerWidgetPhantomDuration", look.phantomDuration);
                look.phantomBars = ini.GetBoolValue("PlayerWidget", "bPlayerWidgetDisplayPhantomBars", look.phantomBars);
            }
            return look;
        }

        int           g_skin = 0;  // 0 not started, 1 loading, 2 ready, -1 failed (ours instead)
        const Layout* g_skinLayout = nullptr;  // the overhaul's placement for it
        float g_skinWait = 0.0f;
        float g_skinWidth = 0.0f;
        bool  g_skinFlash = false;
        double g_skinCostColor = 0xCBCBCB;  // the cost mark: TrueHUD's phantom colour
        bool  g_skinLogged = false;

        void DropSkin(RE::GFxMovieView* a_movie)
        {
            RE::GFxValue clip;
            if (a_movie->GetVariable(&clip, (std::string("_root.") + kSkinClip).c_str()) && clip.IsDisplayObject()) {
                Call(clip, "removeMovieClip", {});
            }
            g_skin = 0;
        }

        // Skins whose bar shows its numbers, filled by TrueHUD's player widget, not by the bar: filled here
        // too, as the widget does (whole points). Norden UI: text fields "currentPoints" / "maxPoints";
        // Oathvein UI: one field "BarNumValue", "current\max" (the separator: whatever its placeholder,
        // e.g. "1111\1111", has between its numbers). Skins without them: nothing.
        void FillPoints(RE::GFxValue& a_bar, float a_current, float a_max)
        {
            const auto whole = [](float a_value) { return std::format("{}", static_cast<long>(std::floor(a_value))); };
            const std::pair<const char*, float> fields[] = { { "currentPoints", a_current }, { "maxPoints", a_max } };
            for (const auto& [name, value] : fields) {
                RE::GFxValue field;
                if (a_bar.GetMember(name, &field) && field.IsDisplayObject()) {  // a TextField
                    field.SetMember("text", RE::GFxValue(whole(value).c_str()));
                }
            }
            RE::GFxValue both;
            if (a_bar.GetMember("BarNumValue", &both) && both.IsDisplayObject()) {
                static std::string separator;  // read once from the skin's placeholder
                if (separator.empty()) {
                    RE::GFxValue text;
                    const std::string placeholder = both.GetMember("text", &text) && text.IsString() ? text.GetString() : "";
                    const auto first = placeholder.find_first_not_of("0123456789");
                    const auto next = first == std::string::npos ? std::string::npos : placeholder.find_first_of("0123456789", first);
                    separator = first != std::string::npos && first > 0 && next != std::string::npos ? placeholder.substr(first, next - first) : "/";
                }
                both.SetMember("text", RE::GFxValue((whole(a_current) + separator + whole(a_max)).c_str()));
            }
        }

        // TrueHUD's bar under the book this tick; false: failed (our own bar instead)
        bool ShowSkin(RE::GFxMovieView* a_movie, float a_fraction, float a_cost, float a_alpha, float a_seconds, float a_current, float a_max)
        {
            RE::GFxValue root;
            if (!a_movie->GetVariable(&root, "_root") || !root.IsObject()) {
                return false;
            }
            const std::string path = std::string("_root.") + kSkinClip;
            RE::GFxValue      clip;
            if (g_skin == 0) {
                g_skinLayout = nullptr;
                for (const auto& layout : Layouts()) {
                    if (Applies(a_movie, layout)) {
                        g_skinLayout = &layout;
                        break;
                    }
                }
                clip = Child(root, kSkinClip);
                if (!clip.IsDisplayObject()) {
                    return false;
                }
                clip.SetMember("_alpha", RE::GFxValue(0.0));
                Call(clip, "loadMovie", { RE::GFxValue("TrueHUD_Widgets.swf") });  // next to hudmenu.swf: Data/Interface
                g_skin = 1;
                g_skinWait = 0.0f;
                g_skinLogged = false;
                return true;
            }
            if (!a_movie->GetVariable(&clip, path.c_str()) || !clip.IsDisplayObject()) {
                return false;
            }
            const auto& settings = Settings::Get();
            const float width = std::clamp(settings.magickaBarWidth, 80.0f, 900.0f) * (g_skinLayout ? g_skinLayout->skinScale : 1.0f);
            RE::GFxValue bar;
            if (g_skin == 1) {
                g_skinWait += a_seconds;
                RE::GFxValue cls, made;
                const bool   loaded = a_movie->GetVariable(&cls, "_global.Widgets.TrueHUD_Bar") && !cls.IsUndefined();
                if (loaded && Call(clip, "attachMovie", { RE::GFxValue("LargeBar"), RE::GFxValue("Bar"), RE::GFxValue(1.0) }, &made) &&
                    made.IsDisplayObject()) {
                    const auto look = ReadTrueHudLook();
                    g_skinCostColor = look.phantom;
                    // init(showPhantom, phantomDuration, direction (1: shrinks to the middle), standalone, shadow, shape mask, flash, penalty)
                    Call(made, "init", { RE::GFxValue(look.phantomBars), RE::GFxValue(look.phantomDuration), RE::GFxValue(1.0), RE::GFxValue(true),
                                           RE::GFxValue(true), RE::GFxValue(true), RE::GFxValue(true), RE::GFxValue(true) });
                    Call(made, "setColor", { RE::GFxValue(look.color), RE::GFxValue(look.phantom), RE::GFxValue(look.background), RE::GFxValue(look.penalty),
                                               RE::GFxValue(look.flash) });
                    Call(made, "setWidth", { RE::GFxValue(static_cast<double>(width)) });
                    Call(made, "updatePercent", { RE::GFxValue(static_cast<double>(a_fraction)), RE::GFxValue(true) });
                    g_skinWidth = width;
                    g_skin = 2;
                    logger::info("Magicka bar: TrueHUD's look (its widget file, loaded in the HUD; placed by layout '{}')",
                        g_skinLayout ? g_skinLayout->name : std::string("none"));
                } else if (g_skinWait > kSkinLoadSeconds) {
                    logger::info("Magicka bar: TrueHUD's widget file did not load in {:.0f} s: our own", kSkinLoadSeconds);
                    DropSkin(a_movie);
                    g_skin = -1;
                    return false;
                } else {
                    return true;  // still loading
                }
            }
            if (!clip.GetMember("Bar", &bar) || !bar.IsDisplayObject()) {
                DropSkin(a_movie);
                g_skin = -1;
                return false;
            }
            if (g_skinWidth != width) {
                Call(bar, "setWidth", { RE::GFxValue(static_cast<double>(width)) });
                g_skinWidth = width;
            }
            Call(bar, "updatePercent", { RE::GFxValue(static_cast<double>(a_fraction)), RE::GFxValue(false) });
            FillPoints(bar, a_current, a_max);
            if (std::exchange(g_skinFlash, false)) {
                Call(bar, "playFlash", { RE::GFxValue(false) });
            }
            clip.SetMember("_alpha", RE::GFxValue(a_alpha * 100.0));
            // the next attempt's cost: pale bands at both ends of the fill (it shrinks to the middle), over
            // TrueHUD's bar, measured by its coloured body (in the clip's own space)
            RE::GFxValue mark;
            if (!clip.GetMember("CostMark", &mark) || !mark.IsDisplayObject()) {
                Call(clip, "createEmptyMovieClip", { RE::GFxValue("CostMark"), RE::GFxValue(10.0) }, &mark);
            }
            if (mark.IsDisplayObject()) {
                Call(mark, "clear", {});
                RE::GFxValue body, local;
                const float  cost = std::clamp(a_cost, 0.0f, a_fraction);
                if (settings.magickaBarCost && cost > 0.0f && bar.GetMember("Bar", &body) && body.IsDisplayObject() &&
                    Call(body, "getBounds", { clip }, &local) && local.IsObject()) {
                    const double x0 = Number(local, "xMin", 0), x1 = Number(local, "xMax", 0);
                    const double y0 = Number(local, "yMin", 0), y1 = Number(local, "yMax", 0);
                    const double mid = (x0 + x1) / 2.0, half = (x1 - x0) / 2.0;
                    const double outer = half * a_fraction, inner = half * (a_fraction - cost);
                    const double inset = (y1 - y0) * 0.18;  // inside the frame
                    for (const double side : { -1.0, 1.0 }) {
                        const double a = mid + side * inner, b = mid + side * outer;
                        Call(mark, "beginFill", { RE::GFxValue(g_skinCostColor), RE::GFxValue(55.0) });
                        Call(mark, "moveTo", { RE::GFxValue((std::min)(a, b)), RE::GFxValue(y0 + inset) });
                        Call(mark, "lineTo", { RE::GFxValue((std::max)(a, b)), RE::GFxValue(y0 + inset) });
                        Call(mark, "lineTo", { RE::GFxValue((std::max)(a, b)), RE::GFxValue(y1 - inset) });
                        Call(mark, "lineTo", { RE::GFxValue((std::min)(a, b)), RE::GFxValue(y1 - inset) });
                        Call(mark, "endFill", {});
                    }
                }
            }
            // centred under the book by its coloured body (bar.Bar): the whole bar's bounds also hold its flash
            // texture and shadow, wider and lower than what shows. The body's centre stays put as it empties
            // (direction 1: it shrinks to the middle).
            RE::GFxValue body, bounds;
            RE::GFxValue& measured = bar.GetMember("Bar", &body) && body.IsDisplayObject() ? body : bar;
            if (Call(measured, "getBounds", { root }, &bounds) && bounds.IsObject() && Number(bounds, "xMax", 0) > Number(bounds, "xMin", 0)) {
                const auto   rect = a_movie->GetVisibleFrameRect();
                const double tx = (rect.left + rect.right) / 2.0 + (g_skinLayout ? g_skinLayout->skinOffsetX : 0.0f) + settings.magickaBarNudgeX;
                const double ty = rect.bottom - std::clamp(settings.magickaBarOffset, 10.0f, 600.0f) + (g_skinLayout ? g_skinLayout->skinOffsetY : 0.0f) +
                                  settings.magickaBarNudgeY;
                if (settings.debug && g_skin == 2 && std::exchange(g_skinLogged, true) == false) {
                    logger::info("Magicka bar: TrueHUD's bar drawn {:.0f}..{:.0f} x {:.0f}..{:.0f} (screen {:.0f}..{:.0f} x {:.0f}..{:.0f}), centred on {:.0f}, {:.0f}",
                        Number(bounds, "xMin", 0), Number(bounds, "xMax", 0), Number(bounds, "yMin", 0), Number(bounds, "yMax", 0), rect.left, rect.right,
                        rect.top, rect.bottom, tx, ty);
                }
                clip.SetMember("_x", RE::GFxValue(Number(clip, "_x", 0) + tx - (Number(bounds, "xMin", 0) + Number(bounds, "xMax", 0)) / 2.0));
                clip.SetMember("_y", RE::GFxValue(Number(clip, "_y", 0) + ty - (Number(bounds, "yMin", 0) + Number(bounds, "yMax", 0)) / 2.0));
            }
            return true;
        }

        // the HUD's bar under the book this tick; false: not found (our own bar instead)
        bool MoveHudBar(RE::GFxMovieView* a_movie, float a_fraction, float a_alpha, bool a_choose)
        {
            const auto&  layouts = Layouts();
            RE::GFxValue el;
            if (!g_moved) {
                if (!a_choose) {
                    return false;
                }
                if (TrueHudHidesVanillaBars()) {
                    logger::info("Magicka bar: TrueHUD's player widget hides the HUD's bars");
                    return false;
                }
                g_hiddenTicks = 0;
                for (const auto& layout : layouts) {
                    if (!Applies(a_movie, layout)) {
                        continue;  // another HUD
                    }
                    if (Element(a_movie, layout.element, el)) {
                        RE::GFxValue visible;
                        Moved moved;
                        moved.layout = layout;
                        moved.x = Number(el, "_x", 0);
                        moved.y = Number(el, "_y", 0);
                        moved.xscale = Number(el, "_xscale", 100);
                        moved.yscale = Number(el, "_yscale", 100);
                        moved.alpha = Number(el, "_alpha", 100);
                        moved.visible = !el.GetMember("_visible", &visible) || !visible.IsBool() || visible.GetBool();
                        g_moved = std::move(moved);
                        RE::GFxValue root, bounds;
                        if (a_movie->GetVariable(&root, "_root") && Call(el, "getBounds", { root }, &bounds) && bounds.IsObject()) {
                            g_moved->width = Number(bounds, "xMax", 0) - Number(bounds, "xMin", 0);
                        }
                        logger::info("Magicka bar: the HUD's own ({}: {}, {:.0f} wide)", layout.name, layout.element, g_moved->width);
                        break;
                    }
                }
                if (!g_moved) {
                    logger::info("Magicka bar: no HUD bar found ({} layouts): our own", layouts.size());
                    return false;
                }
            } else if (!Element(a_movie, g_moved->layout.element, el)) {
                g_moved.reset();
                return false;
            } else if (a_alpha > 0.5f) {
                // still as we left it last tick? Hidden again (another mod keeps it hidden): give up on it
                RE::GFxValue visible;
                const bool   shown = Number(el, "_alpha", 0) > 5.0 && !(el.GetMember("_visible", &visible) && visible.IsBool() && !visible.GetBool());
                g_hiddenTicks = shown ? 0 : g_hiddenTicks + 1;
                if (g_hiddenTicks >= 3) {
                    logger::info("Magicka bar: the HUD's bar ({}) is kept hidden by another mod: our own", g_moved->layout.name);
                    return false;  // the caller puts it back
                }
            }
            const auto& layout = g_moved->layout;
            const auto& settings = Settings::Get();
            // fitted to the Length setting, whatever size the HUD gives it (SkyHUD-based HUDs scale their bars)
            const double fit = (g_moved->width > 1.0 ? std::clamp(settings.magickaBarWidth, 80.0f, 900.0f) / g_moved->width : 1.0) * layout.scale;
            el.SetMember("_xscale", RE::GFxValue(g_moved->xscale * fit));
            el.SetMember("_yscale", RE::GFxValue(g_moved->yscale * fit));
            el.SetMember("_visible", RE::GFxValue(true));
            el.SetMember("_alpha", RE::GFxValue(a_alpha * 100.0));
            if (!layout.keepShownFrame.empty()) {
                // no fading out while the puzzle is open: held on its shown frame, its fade (onEnterFrame) stopped
                el.SetMember("onEnterFrame", RE::GFxValue());
                Call(el, "gotoAndStop", { RE::GFxValue(layout.keepShownFrame.c_str()) });
            }
            CallPath(a_movie, layout.percent, { RE::GFxValue(a_fraction * 100.0), RE::GFxValue(true) });
            // centred by what it draws (its bounds on the stage), wherever its own origin is
            RE::GFxValue root, bounds;
            if (!a_movie->GetVariable(&root, "_root") || !Call(el, "getBounds", { root }, &bounds) || !bounds.IsObject()) {
                return true;
            }
            const auto   rect = a_movie->GetVisibleFrameRect();
            const double tx = (rect.left + rect.right) / 2.0 + layout.offsetX + settings.magickaBarNudgeX;
            const double ty = rect.bottom - std::clamp(settings.magickaBarOffset, 10.0f, 600.0f) + layout.offsetY + settings.magickaBarNudgeY;
            const double cx = (Number(bounds, "xMin", 0) + Number(bounds, "xMax", 0)) / 2.0;
            const double cy = (Number(bounds, "yMin", 0) + Number(bounds, "yMax", 0)) / 2.0;
            // the move on the stage, in its parent's space
            RE::GFxValue parent;
            double       kx = 1.0, ky = 1.0;
            if (el.GetMember("_parent", &parent) && parent.IsDisplayObject()) {
                RE::GFxValue a, b;
                a_movie->CreateObject(&a);
                a_movie->CreateObject(&b);
                a.SetMember("x", RE::GFxValue(0.0));
                a.SetMember("y", RE::GFxValue(0.0));
                b.SetMember("x", RE::GFxValue(100.0));
                b.SetMember("y", RE::GFxValue(100.0));
                Call(parent, "globalToLocal", { a });
                Call(parent, "globalToLocal", { b });
                kx = (Number(b, "x", 100) - Number(a, "x", 0)) / 100.0;
                ky = (Number(b, "y", 100) - Number(a, "y", 0)) / 100.0;
            }
            el.SetMember("_x", RE::GFxValue(Number(el, "_x", 0) + (tx - cx) * kx));
            el.SetMember("_y", RE::GFxValue(Number(el, "_y", 0) + (ty - cy) * ky));
            return true;
        }

        // a rectangle with rounded ends, centred on x 0
        void Capsule(RE::GFxValue& a_clip, float a_w, float a_h, std::uint32_t a_color, double a_alpha, float a_line = 0.0f,
            std::uint32_t a_lineColor = 0)
        {
            const double x0 = -a_w / 2, x1 = a_w / 2, r = a_h / 2;
            if (a_line > 0) {
                Call(a_clip, "lineStyle", { RE::GFxValue(a_line), RE::GFxValue(static_cast<double>(a_lineColor)), RE::GFxValue(90.0) });
            }
            if (a_alpha > 0) {
                Call(a_clip, "beginFill", { RE::GFxValue(static_cast<double>(a_color)), RE::GFxValue(a_alpha) });
            }
            Call(a_clip, "moveTo", { RE::GFxValue(x0 + r), RE::GFxValue(-r) });
            Call(a_clip, "lineTo", { RE::GFxValue(x1 - r), RE::GFxValue(-r) });
            Call(a_clip, "curveTo", { RE::GFxValue(x1 + r * 0.2), RE::GFxValue(-r), RE::GFxValue(x1 + r * 0.2), RE::GFxValue(0.0) });
            Call(a_clip, "curveTo", { RE::GFxValue(x1 + r * 0.2), RE::GFxValue(r), RE::GFxValue(x1 - r), RE::GFxValue(r) });
            Call(a_clip, "lineTo", { RE::GFxValue(x0 + r), RE::GFxValue(r) });
            Call(a_clip, "curveTo", { RE::GFxValue(x0 - r * 0.2), RE::GFxValue(r), RE::GFxValue(x0 - r * 0.2), RE::GFxValue(0.0) });
            Call(a_clip, "curveTo", { RE::GFxValue(x0 - r * 0.2), RE::GFxValue(-r), RE::GFxValue(x0 + r), RE::GFxValue(-r) });
            if (a_alpha > 0) {
                Call(a_clip, "endFill", {});
            }
        }

        // a small diamond at each end of the frame, as the HUD's bars have
        void Caps(RE::GFxValue& a_clip, float a_w)
        {
            for (const double side : { -1.0, 1.0 }) {
                const double x = side * (a_w / 2 + kHeight * 0.55);
                const double s = kHeight * 0.55;
                Call(a_clip, "lineStyle", { RE::GFxValue(1.0), RE::GFxValue(static_cast<double>(kFrame)), RE::GFxValue(90.0) });
                Call(a_clip, "beginFill", { RE::GFxValue(static_cast<double>(kGround)), RE::GFxValue(80.0) });
                Call(a_clip, "moveTo", { RE::GFxValue(x), RE::GFxValue(-s) });
                Call(a_clip, "lineTo", { RE::GFxValue(x + s * 0.8), RE::GFxValue(0.0) });
                Call(a_clip, "lineTo", { RE::GFxValue(x), RE::GFxValue(s) });
                Call(a_clip, "lineTo", { RE::GFxValue(x - s * 0.8), RE::GFxValue(0.0) });
                Call(a_clip, "lineTo", { RE::GFxValue(x), RE::GFxValue(-s) });
                Call(a_clip, "endFill", {});
            }
        }

        // the clip in the HUD's root: ground, cost, fill (with its glint), frame, flash; drawn once per width
        bool Build(RE::GFxMovieView* a_movie, RE::GFxValue& a_bar, float a_width)
        {
            RE::GFxValue root;
            if (!a_movie->GetVariable(&root, "_root") || !root.IsObject()) {
                return false;
            }
            RE::GFxValue old;
            if (root.GetMember(kClip, &old) && old.IsDisplayObject()) {
                Call(old, "removeMovieClip", {});
            }
            a_bar = Child(root, kClip);
            if (!a_bar.IsDisplayObject()) {
                return false;
            }
            auto ground = Child(a_bar, "ground");
            Capsule(ground, a_width, kHeight, kGround, 55.0);
            auto cost = Child(a_bar, "cost");
            Capsule(cost, a_width - 4, kHeight - 4, kCost, 85.0);
            auto fill = Child(a_bar, "fill");
            Capsule(fill, a_width - 4, kHeight - 4, kFill, 100.0);
            auto glint = Child(fill, "glint");
            Call(glint, "beginFill", { RE::GFxValue(static_cast<double>(kGlint)), RE::GFxValue(45.0) });
            Call(glint, "moveTo", { RE::GFxValue(-(a_width - 10) / 2.0), RE::GFxValue(-(kHeight - 4) / 2.0 + 1) });
            Call(glint, "lineTo", { RE::GFxValue((a_width - 10) / 2.0), RE::GFxValue(-(kHeight - 4) / 2.0 + 1) });
            Call(glint, "lineTo", { RE::GFxValue((a_width - 10) / 2.0), RE::GFxValue(-0.5) });
            Call(glint, "lineTo", { RE::GFxValue(-(a_width - 10) / 2.0), RE::GFxValue(-0.5) });
            Call(glint, "endFill", {});
            auto frame = Child(a_bar, "frame");
            Capsule(frame, a_width, kHeight, 0, 0.0, 1.5f, kFrame);
            Caps(frame, a_width);
            auto flash = Child(a_bar, "flash");
            Capsule(flash, a_width + 4, kHeight + 4, kFlash, 100.0);
            flash.SetMember("_alpha", RE::GFxValue(0.0));
            a_bar.SetMember("_alpha", RE::GFxValue(0.0));
            return true;
        }

        void Update(float a_seconds)
        {
            auto* ui = RE::UI::GetSingleton();
            auto* player = RE::PlayerCharacter::GetSingleton();
            if (!ui || !player) {
                return;
            }
            const auto movie = ui->GetMovieView(RE::HUDMenu::MENU_NAME);
            if (!movie) {
                return;
            }
            const auto& settings = Settings::Get();
            bool        wanted;
            float       cost, flash;
            {
                std::scoped_lock lock(g_lock);
                g_alpha = std::clamp(g_alpha + (g_wanted ? 1.0f : -1.0f) * a_seconds / kFadeSeconds, 0.0f, 1.0f);
                g_flash = (std::max)(0.0f, g_flash - a_seconds);
                wanted = g_wanted;
                cost = g_cost;
                flash = g_flash;
            }
            auto*       values = player->AsActorValueOwner();
            const float max = (std::max)(1.0f, values->GetPermanentActorValue(RE::ActorValue::kMagicka) +
                                                 player->GetActorValueModifier(RE::ACTOR_VALUE_MODIFIER::kTemporary, RE::ActorValue::kMagicka));
            const float now = std::clamp(values->GetActorValue(RE::ActorValue::kMagicka) / max, 0.0f, 1.0f);
            if (g_mode == 0) {
                if (settings.magickaBarHud && TrueHudHidesVanillaBars() && g_skin != -1) {
                    g_mode = 3;  // TrueHUD's bars are what the player sees: its look
                } else {
                    g_mode = settings.magickaBarHud && MoveHudBar(movie.get(), now, g_alpha, true) ? 1 : 2;
                }
            }
            if (g_mode == 3) {
                if (!wanted && g_alpha <= 0.0f) {
                    DropSkin(movie.get());
                    g_mode = 0;
                    return;
                }
                float costFraction = 0.0f;
                {
                    auto*       av = player->AsActorValueOwner();
                    const float maxNow = (std::max)(1.0f, av->GetPermanentActorValue(RE::ActorValue::kMagicka) +
                                                          player->GetActorValueModifier(RE::ACTOR_VALUE_MODIFIER::kTemporary, RE::ActorValue::kMagicka));
                    costFraction = cost / maxNow;
                }
                if (ShowSkin(movie.get(), now, costFraction, g_alpha, a_seconds, now * max, max)) {
                    return;
                }
                g_mode = 2;  // failed: ours
            }
            if (g_mode == 1) {
                if (!wanted && g_alpha <= 0.0f) {
                    PutBack(movie.get(), now);
                    g_mode = 0;
                    return;
                }
                if (MoveHudBar(movie.get(), now, g_alpha, false)) {
                    return;
                }
                PutBack(movie.get(), now);
                g_mode = 2;  // gone or hidden meanwhile: ours
            }
            RE::GFxValue bar;
            RE::GFxValue root;
            movie->GetVariable(&root, "_root");
            const float width = std::clamp(settings.magickaBarWidth, 80.0f, 900.0f);
            if (!root.IsObject() || !root.GetMember(kClip, &bar) || !bar.IsDisplayObject() || g_width != width) {
                if (!wanted && g_alpha <= 0.0f) {
                    g_mode = 0;
                    return;  // gone, and nothing to show
                }
                if (!Build(movie.get(), bar, width)) {
                    return;
                }
                g_width = width;
                g_shown = -1.0f;
            }
            // centred under the book, near the bottom of what is visible
            const auto rect = movie->GetVisibleFrameRect();
            bar.SetMember("_x", RE::GFxValue((rect.left + rect.right) / 2.0 + settings.magickaBarNudgeX));
            bar.SetMember("_y", RE::GFxValue(rect.bottom - std::clamp(settings.magickaBarOffset, 10.0f, 600.0f) + settings.magickaBarNudgeY));
            bar.SetMember("_alpha", RE::GFxValue(g_alpha * 100.0));
            if (g_alpha <= 0.0f && !wanted) {
                Call(bar, "removeMovieClip", {});
                g_shown = -1.0f;
                g_mode = 0;
                return;
            }
            g_shown = g_shown < 0.0f ? now : g_shown + (now - g_shown) * (std::min)(1.0f, a_seconds * 10.0f);  // eased
            const float spent = settings.magickaBarCost ? (std::min)(cost / max, g_shown) : 0.0f;
            RE::GFxValue part;
            if (bar.GetMember("fill", &part)) {
                part.SetMember("_xscale", RE::GFxValue((g_shown - spent) * 100.0));  // shrinks to the middle, as the HUD's
            }
            if (bar.GetMember("cost", &part)) {
                part.SetMember("_xscale", RE::GFxValue(g_shown * 100.0));  // the ends the next attempt would take
                part.SetMember("_visible", RE::GFxValue(spent > 0.0f));
            }
            if (bar.GetMember("flash", &part)) {
                part.SetMember("_alpha", RE::GFxValue(flash > 0.0f ? 70.0 * std::abs(std::sin(flash * 14.0)) : 0.0));
            }
        }

        void StartTicker()
        {
            if (g_ticker.joinable()) {
                return;
            }
            g_ticker = std::jthread([](std::stop_token a_stop) {
                while (!a_stop.stop_requested()) {
                    std::this_thread::sleep_for(std::chrono::milliseconds(33));
                    bool done;
                    {
                        std::scoped_lock lock(g_lock);
                        done = !g_wanted && g_alpha <= 0.0f;
                    }
                    SKSE::GetTaskInterface()->AddUITask([] { Update(kTickSeconds); });
                    if (done) {
                        return;  // the last task removes the clip
                    }
                }
            });
        }
    }

    void Show(float a_cost)
    {
        if (!Settings::Get().magickaBar) {
            return;
        }
        {
            std::scoped_lock lock(g_lock);
            g_wanted = true;
            g_cost = a_cost;
        }
        if (g_ticker.joinable()) {
            bool stopped;
            {
                std::scoped_lock lock(g_lock);
                stopped = g_alpha <= 0.0f;
            }
            if (stopped) {
                g_ticker.request_stop();
                g_ticker.join();  // a finished fade-out: start again
            }
        }
        StartTicker();
    }

    void Hide()
    {
        std::scoped_lock lock(g_lock);
        g_wanted = false;
    }

    void Refused()
    {
        std::scoped_lock lock(g_lock);
        g_flash = kFlashSeconds;
        g_skinFlash = true;  // TrueHUD's bar plays its own flash
    }
}
