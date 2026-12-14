# The packs of the tests that change the lands (python3 tests/packs/lands.py) : a land added by its own file (Data/World/lands/<key>.miniska),
# lands left out and their place by the layout (Data/World/layout.miniska : LANDS, WITHOUT, AROUND, SEA, HOME, START, ISLANDS, CENTER), as a
# land pack does (SCRIPTING.md "The lands as files") ; ring4 a pack of before the files of the lands and their traits : its own whole
# Data/World/lands.miniska, made from the base's
import ast, json, os, re, shutil
ROOT = os.path.dirname(os.path.abspath(__file__)) + '/../..'
LAYOUT = open(ROOT + '/Data/World/layout.miniska', encoding='utf-8').read()


def literal(value, kind='string'):
    if value == []:
        return '[]: ' + kind
    return json.dumps(value, ensure_ascii=False)


# A layout : the base's, some of its values changed
def layout(name, header, **values):
    text = LAYOUT
    for key, value in values.items():
        line = key + ' = ' + (value if isinstance(value, str) and value.startswith('"') else literal(value))
        text, n = re.subn(r'^' + key + r' = .*$', lambda m: line, text, flags=re.M)
        # (A value the base leaves to the files of the lands : written at the end)
        if n == 0:
            text = text.rstrip('\n') + '\n' + line + '\n'
        assert n <= 1, key
    folder = ROOT + '/tests/packs/' + name + '/Data/World'
    os.makedirs(folder, exist_ok=True)
    open(folder + '/layout.miniska', 'w', encoding='utf-8').write('# A pack of the tests : ' + header + ', made by tests/packs/lands.py\n' + text)
    # (No whole lands.miniska : the lands gathered from their files)
    if os.path.exists(folder + '/lands.miniska'):
        os.remove(folder + '/lands.miniska')


# The Brumes, a fifth land like the Racines, its season the spring (the Racines' too) : their own file
BRUMES = '''# A land of a pack of the tests (tests/packs/lands.py) : the Brumes, like the Racines, opened by the spring
FACTION = true
OPEN = false
SEASON = 0
LIKE = 1
PLACE = "land"
OUTPOST = "smalls"
NAME = "Les Brumes"
THE = "les Brumes"
HOLDS = "On dit que les Brumes y cachent leur Arbre, qu'un croquis y attend au fond d'un petit lieu."
SAYING = "Les Brumes ne disent rien. Elles attendent."
OF = "des Brumes"
MASTER = "La gardienne des Brumes"
BANNER = "LA GARDIENNE DES BRUMES"
CREED = "Ce qui est caché finit par paraître."
MASTERPIECE = "L'Arbre des brumes"
FLOORS = ["La Lisière", "Le Voile", "Le Cœur gris", "Les Hauteurs", "Le Sommet"]
OUTSIDE = "Un arbre noyé de brume. Quelque chose y respire..."
PEACE = "L'arbre des brumes est en paix. Son souffle bat"
WAKES = "La brume se lève..."
UNFINISHED = "Un arbre dans la brume, à peine esquissé : sa porte n'est qu'un trait de crayon."
'''


def brumes(name):
    folder = ROOT + '/tests/packs/' + name + '/Data/World/lands'
    os.makedirs(folder, exist_ok=True)
    open(folder + '/brumes.miniska', 'w', encoding='utf-8').write(BRUMES)


# lands5 : the Brumes between the Pinceaux and the Marees, all in a ring ; isle5 : the Brumes an island out in the Beyond
brumes('lands5')
layout('lands5', 'five lands in a ring, the Brumes added by their file (tools/border-lab, tools/route-lab with SAD_PACKS=tests/packs/lands5)',
       AROUND=['racines', 'forges', 'pinceaux', 'brumes', 'marees'], ISLANDS=[], PER_WORLD=5)
brumes('isle5')
# first5 : the same five, the Brumes first of LANDS : a world of the base played with it keeps its numbers (SaveSlots::UseLands : its order
# first, the Brumes after them ; tools/border-lab order)
brumes('first5')
layout('first5', 'five lands in a ring, the Brumes first of LANDS (tools/border-lab order with SAD_PACKS=tests/packs/first5)',
       LANDS=['brumes', 'pinceaux', 'racines', 'forges', 'marees', 'vallee'], AROUND=['racines', 'forges', 'pinceaux', 'brumes', 'marees'], ISLANDS=[],
       PER_WORLD=5)
layout('isle5', 'five lands, the Brumes an island out in the Beyond', ISLANDS=['brumes beyond'], PER_WORLD=5)
# pick5 : the Brumes over the base's layout, a world of four lands : the seed picks four of the five land packs (the Tomes ; tools/border-lab
# pick, check with SAD_PACKS=tests/packs/pick5)
brumes('pick5')
open(ROOT + '/tests/packs/pick5/pack.ini', 'w', encoding='utf-8').write('''; A pack of the tests (tests/packs/lands.py) : the Brumes, a fifth land over the base's layout (four lands a world : the Tomes pick four of
; the five ; tools/border-lab pick). Their land borrows the faction of the Racines (LIKE = 1) : picked with them, or not at all
[Pack]
id=pick5
species=
items=
requires=racines
''')
# lands3 : the Pinceaux, the Racines, the Marees in a ring (the Forges left out) ; winter opens no land
layout('lands3', 'three lands in a ring, the Forges left out (tools/border-lab, tools/route-lab with SAD_PACKS=tests/packs/lands3)',
       WITHOUT=['forges'], AROUND=['racines', 'pinceaux', 'marees'], ISLANDS=[])
# novalley : the base's lands without a valley, the trainer wakes in the Racines (their disc around the start, the Marees their island)
layout('novalley', 'the base\'s lands without a valley, the start in the Racines', WITHOUT=['vallee'], START='"racines"', CENTER='""')
# valleyonly : the valley alone, no faction : a sandbox (its edge open into the Beyond, no master, no tint)
layout('valleyonly', 'the valley alone, no faction : a sandbox', WITHOUT=['pinceaux', 'racines', 'forges', 'marees'], AROUND=[], SEA='""', HOME='""', ISLANDS=[])
# racines1, racines2 : the Racines alone around the valley ; the Racines and the Forges (the factions that are not there : no master, no
# masterpiece of theirs ; the abilities they gave, the pack's to give)
layout('racines1', 'the Racines alone around the valley', WITHOUT=['pinceaux', 'forges', 'marees'], AROUND=['racines'], SEA='""', ISLANDS=[])
layout('racines2', 'the Racines and the Forges around the valley', WITHOUT=['pinceaux', 'marees'], AROUND=['racines', 'forges'], SEA='""', ISLANDS=[])


# moat4 : the base's four in a ring, the Marees with a moat between the Pinceaux and the Racines (their file with EDGE "moat") : its water in
# place of the paper of its lines (the valley's edge, its two rays), a ford into it from the valley and from each neighbour, no Etude with them
os.makedirs(ROOT + '/tests/packs/moat4/Data/World/lands', exist_ok=True)
open(ROOT + '/tests/packs/moat4/Data/World/lands/marees.miniska', 'w', encoding='utf-8').write(
    open(ROOT + '/packs/marees/Data/World/lands/marees.miniska', encoding='utf-8').read().replace(
        '# A land', '# A land of a pack of the tests (tests/packs/lands.py : the Marees with a moat in the ring) ; from the base\'s :\n# A land', 1)
    + 'EDGE = "moat"\n')
layout('moat4', 'the base\'s four in a ring, the Marees with a moat (tools/border-lab, tools/route-lab with SAD_PACKS=tests/packs/moat4)',
       AROUND=['racines', 'forges', 'pinceaux', 'marees'], ISLANDS=[])

# (Their Pinceaux on the paper : two lands of the ring side by side with a moat each, not yet)
def paper_pinceaux(pack):
    open(ROOT + f'/tests/packs/{pack}/Data/World/lands/pinceaux.miniska', 'w', encoding='utf-8').write(
        open(ROOT + '/packs/pinceaux/Data/World/lands/pinceaux.miniska', encoding='utf-8').read().replace(
            '# A land', '# A land of a pack of the tests (tests/packs/lands.py : the Pinceaux on the paper, beside a moat) ; from their pack\'s :\n# A land', 1)
        .replace('EDGE = "moat miasm"', 'EDGE = "paper"'))


paper_pinceaux('moat4')

# thicket4 : the same, its moat a thicket (EDGE "moat thicket", Data/World/moats/thicket.ini : its way through bare in autumn)
os.makedirs(ROOT + '/tests/packs/thicket4/Data/World/lands', exist_ok=True)
open(ROOT + '/tests/packs/thicket4/Data/World/lands/marees.miniska', 'w', encoding='utf-8').write(
    open(ROOT + '/packs/marees/Data/World/lands/marees.miniska', encoding='utf-8').read().replace(
        '# A land', '# A land of a pack of the tests (tests/packs/lands.py : the Marees behind a thicket in the ring) ; from the base\'s :\n# A land', 1)
    + 'EDGE = "moat thicket"\n')
paper_pinceaux('thicket4')
layout('thicket4', 'the base\'s four in a ring, the Marees behind a thicket (tools/border-lab, tools/route-lab with SAD_PACKS=tests/packs/thicket4)',
       AROUND=['racines', 'forges', 'pinceaux', 'marees'], ISLANDS=[])


# ring4 : the base's four in a ring, the Marees between the Forges and the Racines (as before their island ; its second ring of Etudes),
# written as a pack of before the files of the lands and their traits : its whole lands.miniska (no valley in KEYS : the game adds the base's)
def tables(text):
    out = {}
    for m in re.finditer(r'^([A-Z_]+) = ', text, re.M):
        start = m.end()
        if text[start] != '[':
            out[m.group(1)] = (m.start(), text.index('\n', start), ast.literal_eval(text[start:text.index('\n', start)]))
            continue
        depth = 0; i = start; inq = False
        while True:
            c = text[i]
            if c == '"': inq = not inq
            elif not inq and c == '[': depth += 1
            elif not inq and c == ']':
                depth -= 1
                if depth == 0: break
            i += 1
        out[m.group(1)] = (m.start(), i + 1, ast.literal_eval(text[start:i + 1].replace("true", "True").replace("false", "False")))
    return out


# (The lands as the game gathers them with the packs that come with it : the layer of the script tests)
base = open(ROOT + '/tests/layer/Data/World/lands.miniska', encoding='utf-8').read()
t = tables(base)
values = {k: v[2] for k, v in t.items()}
values['AROUND'] = [1, 2, 0, 3]
for k in ['KEYS', 'SEASONS', 'LIKE']:
    values[k] = values[k][:-1]
for k in ['FACTION', 'OPEN', 'PLACE', 'OUTPOST', 'START', 'EDGES']:
    values[k] = None
text = base[base.index('KEYS = '):]
for name, (a, b, _) in sorted(t.items(), key=lambda kv: -kv[1][0]):
    a -= base.index('KEYS = ')
    b -= base.index('KEYS = ')
    text = text[:a] + text[b + 1:] if values[name] is None else text[:a] + name + ' = ' + json.dumps(values[name], ensure_ascii=False) + text[b:]
os.makedirs(ROOT + '/tests/packs/ring4/Data/World', exist_ok=True)
open(ROOT + '/tests/packs/ring4/Data/World/lands.miniska', 'w', encoding='utf-8').write(
    '# A pack of the tests : the base\'s four in a ring, the Marees between the Forges and the Racines, a pack of before the files of the lands\n'
    '# and their traits : its whole lands.miniska (tools/border-lab, tools/route-lab with SAD_PACKS=tests/packs/ring4), made by tests/packs/lands.py\n' + text)
# (its layout of before too : no place of the lands there)
layout_ring4 = re.sub(r'^ISLANDS = .*$', 'ISLANDS = []: string', LAYOUT[:LAYOUT.index('\n# The lands (each its file')] + '\n', flags=re.M)
open(ROOT + '/tests/packs/ring4/Data/World/layout.miniska', 'w', encoding='utf-8').write(
    '# A pack of the tests : the base\'s four in a ring, the Marees between the Forges and the Racines, made by tests/packs/lands.py\n' + layout_ring4)
