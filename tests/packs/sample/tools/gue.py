#!/usr/bin/env python3
"""The sample pack's Etude, the ford (Data/World/etudes/gue.miniska) : its drawings made from the base's, recoloured (a pack draws its own ;
these show where each goes) : Resources/Etude/reeds.png (the thicket of the kiln in the golds of the reeds), reed_mat.png (the ashes, the reeds
laid flat : straw), stepping.png (the lilies of the dam, grey stones). The colour key and the transparent pixels kept.
python3 tests/packs/sample/tools/gue.py"""
import os

from tumulus import PACK, ROOT, recolour


def main():
    etude = f"{PACK}/Resources/Etude"
    recolour(f"{ROOT}/Resources/Etude/thicket.png", f"{etude}/reeds.png", 0.13, 0.9, 1.05)
    recolour(f"{ROOT}/Resources/Etude/ashes.png", f"{etude}/reed_mat.png", 0.12, 0.6, 1.25)
    recolour(f"{ROOT}/Resources/Etude/lily.png", f"{etude}/stepping.png", 0.6, 0.12, 0.95)


if __name__ == "__main__":
    os.chdir(os.path.dirname(os.path.abspath(__file__)))
    main()
