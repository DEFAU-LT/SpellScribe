#pragma once

// The player's magicka while deciphering a tome (docs/Design.md 3b): a bar of our own, drawn into the HUD
// menu (which stays on screen over the open book) with ActionScript's drawing calls, centred under the
// book. It does not touch the HUD's own bars, so it sits the same over every HUD (vanilla, SkyHUD,
// TrueHUD, overhauls). Shown while one of SpellScribe's tomes has its puzzle open; the part the next
// attempt would spend is marked; a refused attempt flashes it.
namespace engine::MagickaBar
{
    void Show(float a_cost);  // main thread: a puzzle opened (a_cost: magicka per attempt)
    void Hide();              // main thread: solved, closed, the book gone
    void Refused();           // main thread: an attempt refused for want of magicka
}
