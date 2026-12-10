"""What the tools in Python share (dungeon-play, dungeon-ctl, odds) : a run started, its console (its socket, no process for each
request), the dungeon of its start region (its floors, what stands there, the order it is played in)."""
import collections
import glob
import itertools
import json
import os
import re
import socket
import subprocess
import sys
import time

# tools/case --profile : {run : Counter(case line : seconds)} ; None : not timed
PROFILE = None


def _stack():
    import traceback
    return traceback.extract_stack()

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def _worktree():
    """"" in the main worktree ; in another one (git worktree add) : its folder's name, its games named apart."""
    try:
        own = subprocess.run(["git", "rev-parse", "--absolute-git-dir"], cwd=ROOT, capture_output=True, text=True, timeout=10).stdout.strip()
        common = subprocess.run(["git", "rev-parse", "--path-format=absolute", "--git-common-dir"], cwd=ROOT, capture_output=True, text=True, timeout=10).stdout.strip()
    except (OSError, subprocess.SubprocessError):
        return ""
    return "" if not own or own == common else os.path.basename(ROOT)


WORKTREE = _worktree()


def mine(name):
    """The name of a warm game of the tools (case1, warm1...) : in another worktree, "<its folder>-<name>". The worktrees share the folder of
    the runs (/tmp/ska-runs-<uid>) : with the same names, the sessions of two worktrees stopped and restarted each other's games."""
    return f"{WORKTREE}-{name}" if WORKTREE else name


class Failure(Exception):
    pass


def layers():
    """The folders the game reads, the base then the packs of SAD_PACKS (relative : from the repository), the last on top."""
    packs = [p for p in re.split(r"[:;]", os.environ.get("SAD_PACKS", "")) if p]
    return [ROOT] + [p if os.path.isabs(p) else os.path.join(ROOT, p) for p in packs]


def data(relative):
    """A file of the game as it reads it : the top layer that has it (Data/Monsters/2001.ini...)."""
    for layer in reversed(layers()):
        path = os.path.join(layer, relative)
        if os.path.exists(path):
            return path
    return os.path.join(ROOT, relative)


def puzzles():
    """The puzzles of the rooms (Data/Dungeons/puzzles/<name>.ini, the base's and the packs', the top one first) : name -> its fields
    (spot, pits, sealed, test_theme, keep, goal : (x, y) or None, sides : bool, play : moves|carry|walk, out : walk|back|valves, early : bool,
    things : the names of what it places, for tools/agent/puzzle.miniska to clear ; key : small|big for a puzzle of a key, "" a room's). What a puzzle is : Levels/puzzles/play/room.miniska."""
    import configparser
    found = {}
    for layer in layers():
        for path in sorted(glob.glob(os.path.join(layer, "Data/Dungeons/puzzles/*.ini"))):
            ini = configparser.ConfigParser(interpolation=None, strict=False)
            ini.read(path, encoding="utf-8")
            p = ini["Puzzle"]
            pair = lambda text: tuple(int(v) for v in text.split(",")) if text.strip() else None
            found[os.path.basename(path)[:-4]] = {"spot": pair(p.get("spot", "")), "pits": p.get("pits", "0") == "1",
                                                  "sealed": p.get("sealed", "0") == "1", "test_theme": p.get("test_theme", "arbre"),
                                                  "keep": p.get("keep", "solved"), "goal": pair(p.get("goal", "")), "sides": p.get("sides", "0") == "1",
                                                  "play": p.get("play", "moves"), "out": p.get("out", "walk"), "early": p.get("early", "0") == "1",
                                                  "things": [t.strip() for t in p.get("things", "").split(",") if t.strip()],
                                                  "key": p.get("key", "")}
    return found


# The numbers of the puzzles in the worlds written before they were named (Levels/puzzle.miniska)
OLD_PUZZLES = ["hedges", "lianas", "tides", "crucible", "mosaic", "circuit", "magnets", "flash", "spark", "charge"]


def puzzle_room(head, rest):
    """A line of the events that puts a puzzle in a room : (its name, x0, y0, dungeon, room, seed) ; None : another line.
    Levels/puzzles/play/<name>.miniska, room, x0, y0, dungeon, room, seed ; or, in a world written before, Levels/puzzle.miniska, room, <number>, ..."""
    if not rest or rest[0] != "room":
        return None
    m = re.search(r"Levels/puzzles/play/(\w+)\.miniska$", head)
    if m and len(rest) >= 6:
        return m.group(1), int(rest[1]), int(rest[2]), rest[3], rest[4], int(rest[5])
    if head.endswith("Levels/puzzle.miniska") and len(rest) >= 7:
        return (OLD_PUZZLES[int(rest[1])] if rest[1].isdigit() else rest[1]), int(rest[2]), int(rest[3]), rest[4], rest[5], int(rest[6])
    return None


PUZZLE_ROOM = r"Levels/puzzles/play/(\w+)\.miniska, room, (\d+), (\d+), (\S+), (\d+), (\d+)"


def puzzle_solution(game, name, seed):
    """What is to be touched to solve it, in order (the blocks of the room x + 100 y, + 10000 * the side when its .ini says sides=1) :
    its rules, Levels/puzzles/<name>.miniska."""
    return [int(m) for m in game.eval(f'P = import "wd:Levels/puzzles/{name}"\nP.solution({seed}) | (m) do\nDev.reply((m: string))\nend').split()]


def words(text):
    """A text of the data as the game shows it : its words of the lexicon filled ({skill.<key>}, {creature}... : Data/Ui/lexicon.ini, word by
    word across the layers, the top one first)."""
    import configparser
    known = {}
    for layer in layers():
        path = os.path.join(layer, "Data/Ui/lexicon.ini")
        if os.path.exists(path):
            found = configparser.ConfigParser(interpolation=None, strict=False)
            found.optionxform = str
            found.read(path, encoding="utf-8")
            if found.has_section("Words"):
                known.update({k: v.strip() for k, v in found["Words"].items()})
    return re.sub(r"\{([A-Za-z][\w.]*)\}", lambda m: known.get(m.group(1), m.group(0)), text)


def skills():
    """Each skill of the layers, by its key (the name of its file) : its fields, "name" as the game shows it."""
    out = {}
    for layer in layers():
        for path in glob.glob(os.path.join(layer, "Data/Skills/*.ini")):
            fields = dict(line.strip().split("=", 1) for line in open(path, encoding="utf-8") if "=" in line)
            fields["name"] = words(fields.get("name", ""))
            out[os.path.basename(path)[:-4]] = fields
    return out


def roles():
    """The roles of the species (Data/Roster/roles.miniska of the top layer that has it) : {"HOME_BRAMBLE": [2057, ...], "Splasher": 2027, ...}
    (the numbers only, the lists of lists flattened)."""
    out = {}
    for line in open(data("Data/Roster/roles.miniska"), encoding="utf-8"):
        m = re.match(r"([A-Za-z_]\w*) = ([\[\]\d, ]+)$", line.strip())
        if m:
            values = [int(v) for v in re.findall(r"\d+", m.group(2))]
            out[m.group(1)] = values if "[" in m.group(2) else values[0]
    return out


def name(species):
    """The name of a species as its data says it (Data/Monsters/<id>.ini of the top layer)."""
    for line in open(data(f"Data/Monsters/{species}.ini"), encoding="utf-8"):
        if line.startswith("name="):
            return line[5:].strip()
    return str(species)


def species():
    """The species the checks play, by what they are for (tests/species.ini ; a pack's own : packs/<pack>/tests/species.ini) : {"FIRE": 2015,
    ..., "LEARNS": {"hydrocanon": 2018, ...}}."""
    import configparser
    found = configparser.ConfigParser(interpolation=None)
    found.optionxform = str
    found.read(data("tests/species.ini"), encoding="utf-8")
    out = {k: int(v) for k, v in found["Species"].items() if k != "LEARNS"}
    out["LEARNS"] = {k: int(v) for k, v in (pair.split(":") for pair in found["Species"].get("LEARNS", "").split())}
    return out


def up(run, *args):
    out = subprocess.run([f"{ROOT}/tools/sad-run", "up", run, *args], capture_output=True, text=True, timeout=120)
    if out.returncode:
        raise Failure(f"sad-run up {run} : {out.stdout} {out.stderr}")


def down(run):
    subprocess.run([f"{ROOT}/tools/sad-run", "down", run], capture_output=True, timeout=60)


class Game:
    def check_rules(self):
        """No battle rule failed : the game goes on with a default value (BattleRules), what was played is not the rules."""
        with open(os.path.join(self.folder, "stdout.log"), errors="replace") as log:
            for line in log:
                if "a default value is used" in line:
                    raise Failure(f"{self.run} : {re.sub(chr(27) + r'\[[0-9;]*m', '', line.strip())[:300]}")

    def last_words(self):
        """What the log of the game ends with."""
        try:
            with open(os.path.join(self.folder, "stdout.log"), errors="replace") as log:
                return " | ".join(re.sub(r"\x1b\[[0-9;]*m", "", line.strip()) for line in log.readlines()[-2:])
        except OSError as e:
            return str(e)

    def __init__(self, run):
        self.run = run
        self.folder = subprocess.run([f"{ROOT}/external/ska/tools/ska-run", "path", run], capture_output=True, text=True).stdout.strip()

    def ask(self, *fields, timeout=120):
        """A request to the console : its answer (a dict) ; Failure : an error, no answer in time, the game gone."""
        if PROFILE is not None and not getattr(self, "_timing", False):
            # (tools/case --profile : the time of the request, charged to the line of the case or of caselib that asked for it)
            self._timing = True
            begun = time.time()
            try:
                return self.ask(*fields, timeout=timeout)
            finally:
                self._timing = False
                where = next((f"{os.path.basename(f.filename)}:{f.lineno}" for f in _stack()
                              if "/tools/cases/" in f.filename), f"{fields[0]}")
                PROFILE.setdefault(self.run, collections.Counter())[where] += time.time() - begun
        line = "\t".join(str(f).rstrip("\n").replace("\n", "\x1f") for f in fields) + "\n"
        try:
            with socket.socket(socket.AF_UNIX) as s:
                s.settimeout(timeout)
                s.connect(os.path.join(self.folder, "console.sock"))
                s.sendall(line.encode())
                data = b""
                while not data.endswith(b"\n"):
                    part = s.recv(65536)
                    if not part:
                        break
                    data += part
            if not data:
                raise Failure(f"{self.run} : {fields[0]} : the game stopped : {self.last_words()}")
            reply = json.loads(data)
        except (OSError, ValueError) as e:
            raise Failure(f"{self.run} : {fields[0]} : {e!r} : {self.last_words()}")
        if not reply.get("ok"):
            raise Failure(f"{self.run} : {fields} : {reply.get('error')}")
        return reply

    def eval(self, code, timeout=120):
        return self.ask("eval", code, timeout=timeout)["value"]

    def script(self, path, *args, timeout=120):
        return self.ask("run", os.path.join(ROOT, path), *args, timeout=timeout)["value"]

    def press(self, key, steps):
        self.ask("press", key, steps)

    def wait(self, ms):
        """Time of the game (fast forward : quick)."""
        self.eval(f'Engine.wait({ms})\nDev.reply("")')

    def speed(self, n):
        # (Fast : driven, the steps its requests ask for, at full speed, nothing drawn but the pictures)
        self.ask("drive", 1 if n > 1 else 0)

    def shot(self, name):
        path = os.path.join(self.folder, "shots", name + ".png")
        os.makedirs(os.path.dirname(path), exist_ok=True)
        self.ask("shot", path)
        return path

    def variable(self, name):
        return int(self.eval(f'(Engine.variable("{name}"): string)'))

    def set(self, name, value):
        self.eval(f'Engine.setVariable("{name}", {value})')

    def where(self):
        """The block of the player and its map."""
        x, y, name = self.eval('(Map.blockX(Engine.entity("trainer")): string) + " " + (Map.blockY(Engine.entity("trainer")): string) + " " + Map.name()').split()
        return int(x), int(y), name

    def position(self):
        m = re.search(r"at \((-?\d+), ?(-?\d+)\)", self.script("external/ska/tools/agent/entities.miniska", "trainer"))
        return int(m.group(1)), int(m.group(2))

    def warp(self, name, x, y):
        # (A wild chromis met meanwhile : its fight first, no teleport during one)
        for _ in range(400):
            if self.talking():
                self.press("Return", 3)
            elif not self.fighting():
                break
            self.wait(250)
        try:
            self.script("tools/agent/warp.miniska", name, x, y)
        except Failure as e:
            # (One met since it was looked at)
            if "during a battle" not in str(e):
                raise
            self.wait(250)
            self.warp(name, x, y)
        self.wait(300)
        self.unlock()

    def unlock(self, limit=900):
        """A room of a dungeon closed on the player (Levels/room.miniska) : until it opens, the AI fights, the team healed."""
        m = re.match(r"(w_[a-z]+_\d+_\d+)_\d$", self.where()[2])
        for _ in range(limit if m else 0):
            if self.variable(m.group(1) + "_locked") == 0:
                return
            if self.talking():
                self.press("Return", 3)
            elif not self.fighting():
                self.heal()
            self.wait(400)
        if m:
            raise Failure("a room does not open")

    def talking(self):
        return self.eval("(GameDialog.open(): string)") == "true"

    def fighting(self):
        return "StateFight" in self.ask("ping")["state"]

    def close(self):
        """The messages on the screen, until none comes."""
        for _ in range(30):
            if not self.talking():
                self.wait(300)
                if not self.talking():
                    return
            self.press("Return", 3)
            self.wait(160)
        raise Failure("a message does not close")

    def heal(self):
        for i in range(6):
            self.eval(f"Party.heal({i}, 999)")

    def level(self, level):
        for i in range(6):
            self.eval(f"Party.setLevel({i}, {level})")

    def fight(self, monster, level, grade="ordinary", limit=900):
        """A battle to its end (the run : SAD_BATTLE_AUTOPLAY=1) : won, fled, the hit points of the first chromis."""
        out = self.script("tools/agent/battle.miniska", monster, level, grade, timeout=limit)
        self.check_rules()
        m = re.match(r"won=(\w+) fled=(\w+) hp=(-?\d+)", out)
        return m.group(1) == "true", m.group(2) == "true", int(m.group(3))


def nothing_to_do(event):
    """An event of a dungeon a bot leaves alone : the traps, the lift and the roof of a tower."""
    return any(name in event for name in ("trap.miniska", "socket.miniska", "roof.miniska"))


class Thing:
    """What stands in a dungeon : Levels/dungeon.miniska, place, <what>, <x>, <y>, <dungeon>, <room>, ..."""
    def __init__(self, floor, args):
        self.floor, self.what, self.x, self.y, self.room, self.more = floor, args[1], int(args[2]), int(args[3]), args[5], args[6:]
        self.args = args

    def __str__(self):
        return f"{self.what:9} {self.room:4} {self.floor[-1]}:{self.x},{self.y} {' '.join(self.more)}"


class PackPuzzle:
    """The puzzle of a key a pack adds (Data/Dungeons/puzzles/<name>.ini key=small|big ; Levels/puzzles/play/<name>.miniska) : a step of a
    dungeon, its key (where it stands) and its room (its name, x0, y0, seed : sadlib puzzle_solution)."""
    def __init__(self, key, name, x0, y0, seed):
        self.key, self.name, self.x0, self.y0, self.seed = key, name, x0, y0, seed
        self.what, self.floor, self.x, self.y, self.room, self.more = "pack", key.floor, key.x, key.y, key.room, [name]

    def __str__(self):
        return f"{self.name:9} {self.room:4} {self.floor[-1]}:{self.x},{self.y}"


# The things a room has several of (their number in their name)
NUMBERED = ("lantern", "flower", "crate", "basin", "canvas", "dial", "shell", "pot")
SMALL = ("lantern", "dial", "furnace", "shell", "pot", "swatch")


# The key towards a bar, by the side it is opened from
BEHIND = {"E": "A", "O": "D", "S": "W", "N": "S"}


def puzzle_moves(things):
    """What to talk to, in this order, to solve the puzzle of a theme : the thing, the key towards it, its block then."""
    kind = things[0].what
    test = next((t for t in things if t.what == "furnace"), None)
    things = sorted((t for t in things if t.what in NUMBERED), key=lambda t: int(t.more[0]))
    touch = lambda k: (things[k], "W", things[k].x, things[k].y)
    if kind == "lantern":
        flips = lambda k: sum(1 << i for i in (k - 1, k, k + 1) if 0 <= i < 5)
        for mask in sorted(range(32), key=lambda m: bin(m).count("1")):
            end = int(things[0].more[1])
            for k in range(5):
                end ^= flips(k) if mask >> k & 1 else 0
            if end == 31:
                return [touch(k) for k in range(5) if mask >> k & 1]
    if things[0].what == "dial":
        code = things[0].more[1]
        return [touch(k) for k in range(3) for _ in range(int(code[k]) - 1)] + [(test, "W", test.x, test.y)]
    if things[0].what == "shell":
        plan = things[0].more[1]
        return [touch(k) for v in "123" for k in range(6) if plan[k] == v]
    if things[0].what == "pot":
        return [touch(k) for left in things[0].more[1] for k in range(3) if k != int(left) - 1]
    if kind == "basin":
        room, goal = (8, 5, 3), int(things[0].more[1])
        seen, queue = {(8, 0, 0): []}, collections.deque([(8, 0, 0)])
        while queue:
            s = queue.popleft()
            if s[0] == goal:
                return [(things[k], "W", things[k].x, things[k].y) for move in seen[s] for k in move]
            for a in range(3):
                for b in range(3):
                    poured = min(s[a], room[b] - s[b]) if a != b else 0
                    n = tuple(v - poured * (i == a) + poured * (i == b) for i, v in enumerate(s))
                    if n not in seen:
                        seen[n] = seen[s] + [(a, b)]
                        queue.append(n)
    if kind == "canvas":
        def go(path):
            if len(path) == 9:
                return path
            for k in range(9):
                if k not in path and abs(k % 3 - path[-1] % 3) + abs(k // 3 - path[-1] // 3) == 1:
                    found = go(path + [k])
                    if found:
                        return found
        return [(things[k], "W", things[k].x, things[k].y) for k in go([int(things[0].more[1])])[1:]]
    # The crates : the fewest pushes, the player anywhere between two
    plates = [int(v) for v in things[0].more[1:]]
    goal = frozenset(zip(plates[::2], plates[1::2]))
    ox, oy = things[0].x // 17 * 17, things[0].y // 13 * 13
    inside = lambda x, y: 2 <= x - ox <= 14 and 6 <= y - oy <= 9 and (x - ox, y - oy) != (8, 4)
    # One crate after the other onto the plate it can go to, the others where they are
    crates, moves = [(t.x, t.y) for t in things], []
    for order in itertools.permutations(range(3)):
        for targets in itertools.permutations(sorted(goal)):
            now, out = list(crates), []
            for k, target in zip(order, targets):
                seen, queue, others = {now[k]: []}, collections.deque([now[k]]), {c for i, c in enumerate(now) if i != k}
                while queue and target not in seen:
                    x, y = queue.popleft()
                    for key, dx, dy in (("D", 1, 0), ("A", -1, 0), ("S", 0, 1), ("W", 0, -1)):
                        n, behind = (x + dx, y + dy), (x - dx, y - dy)
                        if inside(*n) and n not in others and n not in seen and behind not in others and (behind[0] - ox, behind[1] - oy) != (8, 4):
                            seen[n] = seen[(x, y)] + [(things[k], key, x, y)]
                            queue.append(n)
                if target not in seen:
                    break
                out += seen[target]
                now[k] = target
            else:
                return out
    raise Failure("no way to push the crates")


# The tools of the small dungeons of each land (Levels/dungeon.miniska SMALL_TOOLS) ; who an ability of a masterpiece asks for, its nest
# (World/Dungeon/Layout.cpp HelperOf ; "" : the tool alone)
# The keys of the lands in the saves (Data/World/lands.miniska KEYS, Land.key : the variables and the claims of a land by its key)
LAND_KEYS = ["pinceaux", "racines", "forges", "marees", "vallee"]
LAND_TOOLS = {0: (53, 54), 1: (48, 51), 2: (49, 50), 3: (18, 55)}
HELPER = {"cut": "grass", "breaks": "fight", "dig": "ground", "climb": "", "glide": "flying", "spirits": "mind", "light": "fire", "fish": ""}


def pack_ability(name):
    """An ability of a pack (Data/Dungeons/abilities/<name>.ini) : {type, sprite, tool} ; None : the game's, or none."""
    path = data(f"Data/Dungeons/abilities/{name}.ini")
    if name in HELPER or not os.path.exists(path):
        return None
    keys = dict(re.findall(r"^(\w+)=(.*)$", open(path, encoding="utf-8").read(), re.M))
    return {"type": keys.get("type", "").strip(), "sprite": int(keys["sprite"]), "tool": int(keys["tool"])}


def helper(obstacle):
    """The type of the chromis that clear an obstacle ("" : the tool alone) : an ability's, the game's or a pack's ; a type : itself."""
    pack = pack_ability(obstacle)
    return pack["type"] if pack else HELPER.get(obstacle, obstacle)


class Dungeon:
    # ORDER : the way to the boss and all the rest of it, what is done, in this order, found from its floors (its story is drawn : the
    # first dungeon of a world is entrance lanterns key door nest1 obstacle1 nest2 obstacle2 champion gate song bosskey bossdoor boss,
    # the chests and the rooms off the way between them, exit). A second key : lanterns2, key2, door2...
    def __init__(self, game, ident=None):
        self.game = game
        self.world = glob.glob(f"{game.folder}/Saves/*/World")[0]
        # (The dungeon of the region of the start : written with it)
        landmarks = glob.glob(f"{self.world}/*.landmark")
        if not landmarks:
            raise Failure("no dungeon in this world yet")
        start = [int(v) for v in game.eval("(Map.originX(): string) + \" \" + (Map.originY(): string)").split()]
        self.id = min((os.path.basename(p)[:-9] for p in landmarks), key=lambda i: sum(abs(a - b) for a, b in zip(self._at(i), start)) if start != [0, 0] else i)
        here = game.where()[2]
        if re.match(r"w_(arbre|forge|grotte|atelier|fleche)_\d+_\d+_\d$", here):
            self.id = here[:-2]
        self.id = ident or self.id
        self.x, self.y = self._at(self.id)
        # (A masterpiece opens once the two small dungeons of its land are done, Levels/dungeon.miniska closed : the tools play it as one that
        # has done them ; a small dungeon is never closed)
        faction = {"atelier": 0, "arbre": 1, "forge": 2, "grotte": 3}.get(self.id.split("_")[1])
        if faction is not None and "_petit_" not in self.id:
            # (and holds the tools they gave : the abilities of its land are on its way, Levels/abilities.miniska)
            tools = "".join(f'if Bag.count({k}) == 0\nBag.add({k}, 1)\nend\n' for k in LAND_TOOLS[faction])
            game.eval(f'Engine.setVariable("petit_{LAND_KEYS[faction]}_0", 1)\nEngine.setVariable("petit_{LAND_KEYS[faction]}_1", 1)\n{tools}Dev.reply("")')
        # (Not the roof of a tower)
        self.floors = sorted(os.path.basename(f) for f in glob.glob(f"{self.world}/{self.id}_*") if os.path.isdir(f) and not f.endswith("_9"))
        self.things, self.ways, self.rooms = [], [], {}
        for floor in self.floors:
            for line in open(f"{self.world}/{floor}/{floor}E.txt").read().splitlines()[1:]:
                head, *rest = line.split(", ")
                x, y, trigger, _ = head.split(" ")
                # (The traps of a room, the lift and the roof of a tower : nothing to do there)
                if nothing_to_do(head):
                    continue
                if puzzle_room(head, rest):
                    # (A puzzle that fills its room : Levels/puzzles/play/<name>.miniska)
                    name, x0, y0, _, room, seed = puzzle_room(head, rest)
                    self.rooms[room] = (floor, name, x0, y0, seed)
                elif trigger == "0":
                    self.things.append(Thing(floor, rest))
                elif trigger == "2" and "teleport" in line:
                    self.ways.append((floor, int(x), int(y), rest))
        # (The abilities of the packs on its doors : their tools in the bag, as a player who found them)
        for tool in sorted({pack_ability(t.more[0])["tool"] for t in self.things if t.what == "obstacle" and t.more and pack_ability(t.more[0])}):
            game.eval(f'if Bag.count({tool}) == 0\nBag.add({tool}, 1)\nend\nDev.reply("")')
        self.steps, self.results, self.keys, self.sides, self.early = {}, {}, {}, {}, {}
        self.ORDER = self._order()

    def walkable(self, floor):
        from PIL import Image
        corr = Image.open(f"{ROOT}/Resources/Chipsets/corr.png").convert("RGB")
        solid = {corr.getpixel((6 + i % 24, i // 24)) for i in (2, 3, 4, *range(8, 34), *range(39, 45))}
        base, middle = (Image.open(f"{self.world}/{floor}/{floor}{s}.bmp").convert("RGB") for s in ("", "M"))
        return {(x, y) for x in range(base.width) for y in range(base.height)
                if base.getpixel((x, y)) != (255, 255, 255) and middle.getpixel((x, y)) not in solid}

    def _order(self):
        """The floors played : what can be walked to, done, again. What is done at each step, the side each thing is come to from,
        the doors met closed before each step."""
        walk = {f: self.walkable(f) for f in self.floors}
        gone, order, keys, helps, champion, bigkey = set(), ["entrance"], 0, set(), False, False
        stairs = {(f, x, y): (rest[0], int(rest[1]), int(rest[2])) for f, x, y, rest in self.ways if rest[0] in walk}
        out = next((f, x, y) for f, x, y, rest in self.ways if rest[0] not in walk)
        counts, met = collections.Counter(), set()

        def near():
            blocks = {(t.floor, t.x, t.y) for t in self.things if id(t) not in gone and t.what != "wild"}
            seen, queue = {out}, collections.deque([out])
            while queue:
                f, x, y = queue.popleft()
                nexts = [(f, x + dx, y + dy) for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1))] + ([stairs[(f, x, y)]] if (f, x, y) in stairs else [])
                for n in nexts:
                    if n not in seen and n not in blocks and n[1:] in walk[n[0]]:
                        seen.add(n)
                        queue.append(n)
            sides = {}
            for t in self.things:
                for key, dx, dy in (("W", 0, 1), ("A", 1, 0), ("D", -1, 0), ("S", 0, -1)):
                    if id(t) not in gone and t.what != "wild" and (t.floor, t.x + dx, t.y + dy) in seen:
                        # (A bar : the side it is opened from, once it can be)
                        if t.what != "bar" or key == BEHIND[t.more[0]]:
                            sides[id(t)] = sides[id(t)] if id(t) in sides and t.what != "bar" else key
                        else:
                            sides.setdefault(id(t), key)
            return sides

        def named(what):
            counts[what] += 1
            return what + (str(counts[what]) if counts[what] > 1 or what in ("nest", "obstacle") else "")

        def add(name, things, result, t):
            order.append(name)
            self.steps[name], self.results[name], self.sides[name] = things, result, sides[id(t)]
            self.early[name] = [d for d in self.things if id(d) in closed and id(d) not in met]
            met.update(id(d) for d in self.early[name])

        rank = ["bosskey", "bossdoor", "key", "nest", "champion", "gate", "door", "obstacle", "bar", "chest", "boss"]
        while True:
            sides = near()
            ready = lambda t: {"door": keys > 0, "obstacle": t.what == "obstacle" and helper(t.more[0]) in helps | {""}, "gate": champion, "bossdoor": bigkey,
                               "bar": t.what == "bar" and sides.get(id(t)) == BEHIND[t.more[0]]}.get(t.what, t.what in rank)
            here = [t for t in self.things if id(t) in sides and id(t) not in gone and t.what in rank]
            closed = {id(t) for t in here if t.what in ("door", "bossdoor", "bar") and not ready(t)}
            can = sorted((t for t in here if ready(t)), key=lambda t: rank.index(t.what))
            if not can:
                break
            t = can[0]
            if t.what in ("key", "bosskey") and t.room in self.rooms:
                # (A pack's puzzle of a key : its room plays it)
                _, name, x0, y0, seed = self.rooms[t.room]
                add(named("lanterns") if t.what == "key" else "song", PackPuzzle(t, name, x0, y0, seed), {f"{self.id}_solved_{t.room}": 1}, t)
                closed = set()
            elif t.what in ("key", "bosskey"):
                solved = {f"{self.id}_solved_{t.room}": 1}
                if t.what == "key":
                    puzzle = sorted((o for o in self.things if o.what in SMALL and o.room == t.room), key=lambda o: o.what not in NUMBERED)
                    if puzzle[0].what == "lantern":
                        solved[f"{self.id}_lanterns_{t.room}"] = 32
                    add(named("lanterns"), puzzle, solved, t)
                else:
                    puzzle = next((o for o in self.things if o.what == "singer"), None) or [o for o in self.things if o.what in ("crate", "basin", "canvas")]
                    add("song", puzzle, solved, t)
                # (Its key is out of its cage : the same place)
                closed = set()
            result = {self.flag(t): 1}
            if t.what == "key":
                keys += 1
                result[f"{self.id}_keys"] = keys
            elif t.what == "door":
                keys -= 1
                result[f"{self.id}_keys"] = keys
            elif t.what == "nest":
                helps.add(t.more[2])
                result[f"{self.id}_help_{t.more[2]}"] = 1
            elif t.what in ("champion", "gate"):
                champion = True
                result[f"{self.id}_champion"] = 1
                if t.what == "gate":
                    del result[self.flag(t)]
            elif t.what == "bosskey":
                bigkey = True
                result[f"{self.id}_bigkey"] = 1
            elif t.what == "boss":
                result[f"{self.id}_done"] = 1
            add(named(t.what), t, result, t)
            gone.add(id(t))
        left = [str(t) for t in self.things if t.what in rank and id(t) not in gone]
        if left:
            raise Failure(f"{self.id} cannot be finished : {left}")
        # (The boss last, before the way out)
        return [o for o in order if o != "boss"] + ["boss", "exit"]

    def _at(self, ident):
        return [int(v) for v in open(f"{self.world}/{ident}.landmark").read().split()[:2]]

    def chunk(self):
        return f"w_{self.x // 40}_{self.y // 40}", self.x % 40, self.y % 40

    def flag(self, thing):
        return f"{self.id}_{thing.what}_{thing.room}"

    def done(self, step):
        """What the game remembers of a step done : variable -> value."""
        return self.results.get(step, {})

    def variables(self):
        out = {}
        for step in self.ORDER:
            for name in self.done(step):
                out[name] = self.game.variable(name)
        return out

    def next(self):
        """The first step not done."""
        now = self.variables()
        for step in self.ORDER[1:]:
            wanted = {k: v for k, v in self.done(step).items() if not k.endswith("_keys")}
            if any(now[k] != v for k, v in wanted.items()):
                return step
        return "exit"
