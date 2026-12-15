"""Writes dist/SpellScribe.esp: a light (ESL-flagged) plugin, no masters, no Creation Kit needed.

    0x800  MGEF  SpellScribe_MentalStrainEffect  value modifier on MagickaRateMult, detrimental
    0x801  SPEL  SpellScribe_MentalStrain        ability with that effect (engine/Strain.cpp sets its
                                                 magnitude: the percent of regeneration taken)
    0x802  BOOK  SpellScribe_MageNote            "Mage's Note": a vanilla note's look; taken, it becomes a
                                                 lore note teaching Mage Script letters (engine/LoreNotes.cpp)
    0x803  LVLI  SpellScribe_LootMageNote        the note, 80% none: added (at runtime) to the mage loot lists
                                                 and to the chests of mage lairs
    0x804  LVLI  SpellScribe_LootMageNoteRare    the note, 95% none: added (at runtime) to other dungeons' boss chests

Master: Skyrim.esm (the note's model, sounds, keyword and inventory art are vanilla's). Own forms are
written with master index 1, so their runtime IDs are the same as when the plugin had no masters.
Usage: python tools/makeesp/make_esp.py [output path]
"""

import struct
import sys
from pathlib import Path

FORM_VERSION = 44  # Skyrim Special Edition
ESL_FLAG = 0x200

MAGICKA_RATE_MULT = 156  # ActorValue::kMagickaRateMult
EFFECT, SPELL, MAGE_NOTE, MAGE_NOTE_LOOT, MAGE_NOTE_RARE = 0x800, 0x801, 0x802, 0x803, 0x804
OWN = 0x01000000  # master index 1: this plugin (Skyrim.esm is 0)

# Skyrim.esm forms the note borrows (from a vanilla note, 00015475)
NOTE_MODEL = "Clutter\\Books\\Note01.nif"
NOTE_MODT = bytes.fromhex("02000000020000000000000" "07f86450d64647300b5139f09ad43553b64647300b5139f09")
NOTE_PICKUP_SOUND = 0x000C7A54  # YNAM
VENDOR_ITEM_BOOK = 0x000937A2   # keyword
NOTE_INVENTORY_ART = 0x00097788  # INAM


def subrecord(tag: bytes, data: bytes) -> bytes:
    return tag + struct.pack("<H", len(data)) + data


def record(tag: bytes, flags: int, form_id: int, body: bytes) -> bytes:
    return tag + struct.pack("<IIIHHHH", len(body), flags, form_id, 0, 0, FORM_VERSION, 0) + body


def group(label: bytes, body: bytes) -> bytes:
    return b"GRUP" + struct.pack("<I4sIHHHH", 24 + len(body), label, 0, 0, 0, FORM_VERSION, 0) + body


def zstring(text: str) -> bytes:
    return text.encode("cp1252") + b"\0"


def effect_data() -> bytes:
    """MGEF DATA, 152 bytes (field order as RE::EffectSetting::EffectSettingData)."""
    recover, detrimental, no_duration, no_area = 1 << 1, 1 << 2, 1 << 9, 1 << 11
    fields = [
        ("I", recover | detrimental | no_duration | no_area),  # flags
        ("f", 0.0),               # base cost
        ("I", 0),                 # associated item
        ("i", -1),                # magic skill: none
        ("i", -1),                # resist value: none
        ("H", 0), ("H", 0),       # counter effect count, unused
        ("I", 0),                 # casting light
        ("f", 0.0),               # taper weight
        ("I", 0), ("I", 0),       # hit shader, enchant shader
        ("I", 0), ("I", 0),       # minimum skill level, spellmaking area
        ("f", 0.0), ("f", 0.0), ("f", 0.0), ("f", 0.0),  # charge time, taper curve, taper duration, 2nd AV weight
        ("I", 0),                 # archetype: value modifier
        ("i", MAGICKA_RATE_MULT),  # actor value
        ("I", 0), ("I", 0),       # projectile, explosion
        ("I", 0), ("I", 0),       # casting type: constant effect, delivery: self
        ("i", -1),                # second actor value
        ("I", 0), ("I", 0), ("I", 0),  # casting art, hit effect art, impact data set
        ("f", 0.0),               # skill usage multiplier
        ("I", 0), ("f", 1.0),     # dual cast data, dual cast scale
        ("I", 0), ("I", 0), ("I", 0),  # enchant art, hit visuals, enchant visuals
        ("I", 0), ("I", 0), ("I", 0),  # equip ability, image space modifier, perk
        ("I", 2),                 # casting sound level: silent
        ("f", 0.0), ("f", 0.0),   # script AI score, AI delay
    ]
    data = b"".join(struct.pack("<" + kind, value) for kind, value in fields)
    assert len(data) == 152, len(data)
    return data


def mage_note() -> bytes:
    """BOOK: a vanilla note's look and sounds; worth a little, weighs nothing."""
    data = struct.pack("<BBHiIf", 0, 0, 0, -1, 5, 0.0)  # flags, type, pad, teaches (none), value, weight
    return record(b"BOOK", 0, OWN | MAGE_NOTE,
                  subrecord(b"EDID", zstring("SpellScribe_MageNote"))
                  + subrecord(b"OBND", struct.pack("<6h", -8, -5, 0, 8, 5, 0))
                  + subrecord(b"FULL", zstring("Mage's Note"))
                  + subrecord(b"MODL", zstring(NOTE_MODEL))
                  + subrecord(b"MODT", NOTE_MODT)
                  + subrecord(b"DESC", zstring("<p align='center'><font face='$HandwrittenFont'><i>The ink stirs as you look at it, "
                                               "the lines refusing to settle. Take it with you to study it.</i></font></p>"))
                  + subrecord(b"YNAM", struct.pack("<I", NOTE_PICKUP_SOUND))
                  + subrecord(b"KSIZ", struct.pack("<I", 1))
                  + subrecord(b"KWDA", struct.pack("<I", VENDOR_ITEM_BOOK))
                  + subrecord(b"DATA", data)
                  + subrecord(b"INAM", struct.pack("<I", NOTE_INVENTORY_ART))
                  + subrecord(b"CNAM", struct.pack("<I", 0)))


def mage_note_loot(form_id: int = MAGE_NOTE_LOOT, editor_id: str = "SpellScribe_LootMageNote", chance_none: int = 80) -> bytes:
    """LVLI: one Mage's Note, chance_none percent of the time nothing (engine/LoreNotes.cpp sets it from the ini)."""
    entry = struct.pack("<HHIHH", 1, 0, OWN | MAGE_NOTE, 1, 0)  # level, pad, form, count, pad
    return record(b"LVLI", 0, OWN | form_id,
                  subrecord(b"EDID", zstring(editor_id))
                  + subrecord(b"OBND", bytes(12))
                  + subrecord(b"LVLD", bytes([chance_none]))
                  + subrecord(b"LVLF", bytes([0x01]))  # calculate from all levels <= the player's
                  + subrecord(b"LLCT", bytes([1]))
                  + subrecord(b"LVLO", entry))


def build() -> bytes:
    effect = record(b"MGEF", 0, OWN | EFFECT,
                    subrecord(b"EDID", zstring("SpellScribe_MentalStrainEffect"))
                    + subrecord(b"FULL", zstring("Mental Strain"))
                    + subrecord(b"DATA", effect_data())
                    + subrecord(b"DNAM", zstring("Deciphering has tired your mind: magicka regenerates <mag>% slower.")))
    spit = struct.pack("<IIIfIIffI", 0, 0, 4, 0.0, 0, 0, 0.0, 0.0, 0)  # cost, flags, ability, charge, constant, self, ...
    spell = record(b"SPEL", 0, OWN | SPELL,
                   subrecord(b"EDID", zstring("SpellScribe_MentalStrain"))
                   + subrecord(b"OBND", bytes(12))
                   + subrecord(b"FULL", zstring("Mental Strain"))
                   + subrecord(b"DESC", zstring(""))
                   + subrecord(b"SPIT", spit)
                   + subrecord(b"EFID", struct.pack("<I", OWN | EFFECT))
                   + subrecord(b"EFIT", struct.pack("<fII", 15.0, 0, 0)))  # magnitude, area, duration
    groups = group(b"BOOK", mage_note()) + group(b"LVLI", mage_note_loot() + mage_note_loot(MAGE_NOTE_RARE, "SpellScribe_LootMageNoteRare", 95)) + group(b"MGEF", effect) + group(b"SPEL", spell)
    # HEDR record count: records and groups after the header
    header = record(b"TES4", ESL_FLAG, 0,
                    subrecord(b"HEDR", struct.pack("<fII", 1.71, 9, 0x805))
                    + subrecord(b"CNAM", zstring("SpellScribe"))
                    + subrecord(b"SNAM", zstring("Mental strain and the Mage's notes for SpellScribe."))
                    + subrecord(b"MAST", zstring("Skyrim.esm"))
                    + subrecord(b"DATA", struct.pack("<Q", 0)))
    return header + groups


if __name__ == "__main__":
    out = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(__file__).resolve().parents[2] / "dist" / "SpellScribe.esp"
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_bytes(build())
    print(f"wrote {out} ({out.stat().st_size} bytes)")
