"""32x32 banner icon (16 colors, chars A-O) and its palette, used by buildnds.py."""

ICON_ROWS = [
    "................................",
    "................................",
    "................................",
    "..AAAAAAAAAAAAAAAAAAAAAAAAAAA...",
    "....ACCCCCCCCCCCCCCCCCCCCBCA....",
    "...ACCCCCCCCCCCCCCCCCCCCBBBCA...",
    "....ACCCCCCCCCCCCCCCCCCCCBCA....",
    "....ACCCCCCCCCCCCCCCCCCCCCCA....",
    ".....ACCCCCCCCCCCCCCCCCDCCA.....",
    ".....ACCCCCCCCCCCCCCCCDDCCA.....",
    "......ACCCCCCCCCCCCCCDDCCA......",
    "......ACCCCCCCCCCCCCDDCCCA......",
    ".......ACCCCCCCCCCCDDCCCA.......",
    ".......ACCCCCCCCCCDDCCCCA.......",
    "........ACCCCCCCCDDCCCCA........",
    "........ACCCCBCCDDCCCCCA........",
    ".........ACCCCBDDCCCCCA.........",
    ".........ACCCCDBCCCCCCA.........",
    "..........ACCDDCBCCCCA..........",
    "..........ACDDCCCBCCCA..........",
    "...........DDCCCCCCCA...........",
    "..........DDCCCCCCCCA...........",
    ".........DD.ACCCCCCA............",
    "........BD..ACCCCCCA............",
    ".......B.....ACCCCA.............",
    ".............ACCCCA.............",
    "..............ACCA..............",
    "..............AAAA..............",
    "................................",
    "................................",
    "................................",
    "................................",
]

# Palette index 0 is used by character A, 1 by B, ... (slot 0 = transparent).
ICON_PALETTE = [
    0x8C63,  # A gold border
    0xBDF7,  # B steel sparkle / hilt
    0x4A5C,  # C navy field
    0xFFFF,  # D white blade
]
