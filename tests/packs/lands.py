# The packs of the tests that change the lands (lands5, lands3, ring4, isle5) : their Data/World/lands.miniska made from the base's (python3 tests/packs/lands.py)
import ast, json, re, sys
base = ROOT = __import__('os').path.dirname(__import__('os').path.abspath(__file__)) + '/../..'
base = None
base = open(ROOT + '/Data/World/lands.miniska', encoding='utf-8').read()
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
# A value as skalang reads it (an empty list typed by the base's value : "[]: string", "[]: string[]")
def literal(value, was):
    if value == [] and isinstance(was, list) and was:
        kind = lambda x: {bool: 'bool', int: 'int', float: 'float', str: 'string'}[type(x)] if not isinstance(x, list) else kind(x[0]) + '[]'
        return '[]: ' + kind(was[0])
    return json.dumps(value, ensure_ascii=False)
def write(path, header, change):
    t = tables(base)
    values = {k: v[2] for k, v in t.items()}
    change(values)
    text = base
    for name, (a, b, _) in sorted(t.items(), key=lambda kv: -kv[1][0]):
        # (None : the value left out, a pack of before the traits)
        text = text[:a] + text[b + 1:] if values[name] is None else text[:a] + name + ' = ' + literal(values[name], t[name][2]) + text[b:]
    open(path, 'w', encoding='utf-8').write(header + text)
# The lists of a value a land of KEYS (the valley last : the land with no faction)
TRAITS = ['KEYS', 'SEASONS', 'LIKE', 'FACTION', 'OPEN', 'PLACE', 'OUTPOST']
def add_land(v, key, season, like):
    for k, x in zip(TRAITS, [key, season, like, True, False, 'land', 'smalls']):
        v[k].insert(len(v[k]) - 1, x)
# lands5 : a fifth land, the Brumes, like the Racines, its season the spring (the Racines' too, not its neighbours), between the Pinceaux and the Marees
def five(v):
    add_land(v, 'brumes', 0, 1); v['AROUND'] = [1, 2, 0, 4, 3]
    for k in ['NAMES', 'THE', 'HOLDS', 'SAYINGS']:
        v[k].insert(4, {'NAMES': 'Les Brumes', 'THE': 'les Brumes', 'HOLDS': "On dit que les Brumes y cachent leur Arbre, qu'un croquis y attend au fond d'un petit lieu.", 'SAYINGS': 'Les Brumes ne disent rien. Elles attendent.'}[k])
    for k, x in [('OF', 'des Brumes'), ('MASTERS', 'La gardienne des Brumes'), ('BANNERS', 'LA GARDIENNE DES BRUMES'), ('CREEDS', 'Ce qui est caché finit par paraître.'), ('MASTERPIECES', "L'Arbre des brumes"),
                 ('UNFINISHED', 'Un arbre dans la brume, à peine esquissé : sa porte n\'est qu\'un trait de crayon.')]:
        v[k].append(x)
    v['FLOORS'].append(["La Lisière", "Le Voile", "Le Cœur gris", "Les Hauteurs", "Le Sommet"])
    for k, x in [('OUTSIDE', 'Un arbre noyé de brume. Quelque chose y respire...'), ('PEACE', "L'arbre des brumes est en paix. Son souffle bat"), ('WAKES', 'La brume se lève...')]:
        v[k].insert(4, x)
# lands3 : the Pinceaux, the Racines, the Marees (renumbered 0 1 2) ; winter opens no land
def three(v):
    keep = [0, 1, 3]
    for k in TRAITS:
        v[k] = [v[k][i] for i in keep + [4]]
    for k in ['OF', 'MASTERS', 'BANNERS', 'CREEDS', 'MASTERPIECES', 'FLOORS', 'UNFINISHED']:
        v[k] = [v[k][i] for i in keep]
    for k in ['NAMES', 'THE', 'HOLDS', 'SAYINGS']:
        v[k] = [v[k][i] for i in keep + [4, 5]]
    for k in ['OUTSIDE', 'PEACE', 'WAKES']:
        v[k] = [v[k][i] for i in keep + [4]]
    v['AROUND'] = [1, 0, 2]; v['SEA'] = 2; v['HOME'] = 1
write(ROOT + '/tests/packs/lands5/Data/World/lands.miniska', '# A pack of the tests : five lands (tools/border-lab, tools/route-lab with SAD_PACKS=tests/packs/lands5), made from the base\'s by tests/packs/lands.py\n', five)
write(ROOT + '/tests/packs/lands3/Data/World/lands.miniska', '# A pack of the tests : three lands (tools/border-lab, tools/route-lab with SAD_PACKS=tests/packs/lands3), made from the base\'s by tests/packs/lands.py\n', three)
# ring4 : the base's four in a ring, the Marees between the Forges and the Racines (as before their island ; its second ring of Etudes)
def ring4(v):
    v['AROUND'] = [1, 2, 0, 3]
    # (Written as a pack of before the traits : no valley in KEYS, the game adds the base's)
    for k in TRAITS:
        v[k] = v[k][:-1]
    for k in ['FACTION', 'OPEN', 'PLACE', 'OUTPOST', 'START']:
        v[k] = None
# novalley : the base's lands without a valley, the trainer wakes in the Racines (their disc around the start, the Marees their island)
def novalley(v):
    for k in TRAITS:
        v[k] = v[k][:-1]
    v['START'] = 'racines'
# valleyonly : the valley alone, no faction : a sandbox (its edge open into the Beyond, no master, no tint)
def valleyonly(v):
    for k in TRAITS:
        v[k] = v[k][-1:]
    for k in ['OF', 'MASTERS', 'BANNERS', 'CREEDS', 'MASTERPIECES', 'FLOORS', 'UNFINISHED']:
        v[k] = []
    for k in ['NAMES', 'THE', 'HOLDS', 'SAYINGS']:
        v[k] = v[k][-2:]
    for k in ['OUTSIDE', 'PEACE', 'WAKES']:
        v[k] = v[k][-1:]
    v['AROUND'] = []; v['SEA'] = -1; v['HOME'] = -1
# racines1, racines2 : the Racines alone around the valley ; the Racines and the Forges (the factions that are not there : no master, no
# masterpiece of theirs ; the abilities they gave, the pack's to give)
def keeping(keep, around):
    def change(v):
        for k in TRAITS:
            v[k] = [v[k][i] for i in keep + [4]]
        for k in ['OF', 'MASTERS', 'BANNERS', 'CREEDS', 'MASTERPIECES', 'FLOORS', 'UNFINISHED']:
            v[k] = [v[k][i] for i in keep]
        for k in ['NAMES', 'THE', 'HOLDS', 'SAYINGS']:
            v[k] = [v[k][i] for i in keep + [4, 5]]
        for k in ['OUTSIDE', 'PEACE', 'WAKES']:
            v[k] = [v[k][i] for i in keep + [4]]
        v['AROUND'] = around; v['SEA'] = -1; v['HOME'] = 0
    return change
# isle5 : the five of lands5, the Brumes an island out in the Beyond
def isle5(v):
    five(v); v['AROUND'] = [1, 2, 0, 3]
import os
# (The packs of a ring of all their lands : a layout without islands)
for name in ['lands5', 'lands3']:
    layout = open(ROOT + '/Data/World/layout.miniska', encoding='utf-8').read()
    layout = re.sub(r'^ISLANDS = .*$', 'ISLANDS = []: string', layout, flags=re.M)
    open(ROOT + '/tests/packs/' + name + '/Data/World/layout.miniska', 'w', encoding='utf-8').write('# A pack of the tests : a ring of all its lands, no island, made by tests/packs/lands.py\n' + layout)
for name, change, header, islands in [('ring4', ring4, 'the base\'s four in a ring, the Marees between the Forges and the Racines', '[]: string'),
                                      ('isle5', isle5, 'five lands, the Brumes an island out in the Beyond', '["brumes beyond"]'),
                                      ('novalley', novalley, 'the base\'s lands without a valley, the start in the Racines', '["marees racines"]'),
                                      ('valleyonly', valleyonly, 'the valley alone, no faction : a sandbox', '[]: string'),
                                      ('racines1', keeping([1], [0]), 'the Racines alone around the valley', '[]: string'),
                                      ('racines2', keeping([1, 2], [0, 1]), 'the Racines and the Forges around the valley', '[]: string')]:
    os.makedirs(ROOT + '/tests/packs/' + name + '/Data/World', exist_ok=True)
    write(ROOT + '/tests/packs/' + name + '/Data/World/lands.miniska', '# A pack of the tests : ' + header + ' (tools/border-lab, tools/route-lab with SAD_PACKS=tests/packs/' + name + '), made from the base\'s by tests/packs/lands.py\n', change)
    layout = re.sub(r'^ISLANDS = .*$', 'ISLANDS = ' + islands, open(ROOT + '/Data/World/layout.miniska', encoding='utf-8').read(), flags=re.M)
    if name == 'novalley':
        layout = re.sub(r'^CENTER = .*$', 'CENTER = ""', layout, flags=re.M)
    open(ROOT + '/tests/packs/' + name + '/Data/World/layout.miniska', 'w', encoding='utf-8').write('# A pack of the tests : ' + header + ', made by tests/packs/lands.py\n' + layout)
