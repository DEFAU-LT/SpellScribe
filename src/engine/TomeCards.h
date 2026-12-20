#pragma once

// The item card of a spell tome. SpellScribe takes each tome's "teaches a spell" flag off (so reading
// opens the puzzle; Tomes::Setup), and the game's item card goes by that flag: without it a tome shows
// the plain book card, empty (tomes have no book description). When an item menu (inventory,
// container, barter, gift) asks for the card of a tome, the flag is put back while the card is made
// and taken off again: the spell card (school, what the spell does), as in vanilla.
//
// How: the menu's movie asks for the card (GameDelegate "RequestItemCardInfo") and the game answers by
// calling its _root.Menu_mc.UpdateItemCardInfo(card). That function is wrapped when the menu opens: for
// a tome, the card is made again (ItemCard::SetItem, flag on), then the menu's own function runs.
namespace engine::TomeCards
{
    void Install();  // kDataLoaded
}
