"""The music of the dungeons of the Racines, the hollow Tree : the title's, darker (the base's tools/assets/music.py loads it : register(base) -> {name: make}, written into this pack's Music/ ; which
plays where : its Data/Music/music.ini, merged with the base's)."""


def register(base):
    # (The instruments and the tools of the base's music.py, as if written there)
    globals().update({k: v for k, v in vars(base).items() if not k.startswith("__")})
    return {"tree": lambda: forest("tree", tree=True)}
