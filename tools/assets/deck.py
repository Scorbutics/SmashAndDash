#!/usr/bin/env python3
"""The deck of the boat over the water of a battle (Resources/Battle/deck.png, GUIBattle::renderDeck) : the planks of the deck of the dam
(Resources/Etude/deck.png, tools/render3d/scenes/deck.js) without its edge (its last rows : the ink of its crest, the colour key), the
planks of its top laid again under them : a block that tiles both ways."""
import os
from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
SIZE, KEEP = 48, 45

source = Image.open(f"{ROOT}/Resources/Etude/deck.png").convert("RGBA")
out = Image.new("RGBA", (SIZE, SIZE))
out.paste(source.crop((0, 0, SIZE, KEEP)), (0, 0))
out.paste(source.crop((0, 0, SIZE, SIZE - KEEP)), (0, KEEP))
out.save(f"{ROOT}/Resources/Battle/deck.png")
