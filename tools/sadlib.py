"""What the tools in Python share (dungeon-play, dungeon-ctl, odds) : a run started, its console (its socket, no process for each
request), the dungeon of its start region (its floors, what stands there, the order it is played in)."""
import glob
import json
import os
import re
import socket
import subprocess
import sys
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


class Failure(Exception):
    pass


def up(run, *args):
    out = subprocess.run([f"{ROOT}/tools/sad-run", "up", run, *args], capture_output=True, text=True, timeout=120)
    if out.returncode:
        raise Failure(f"sad-run up {run} : {out.stdout} {out.stderr}")


def down(run):
    subprocess.run([f"{ROOT}/tools/sad-run", "down", run], capture_output=True, timeout=60)


class Game:
    def __init__(self, run):
        self.run = run
        self.folder = subprocess.run([f"{ROOT}/external/ska/tools/ska-run", "path", run], capture_output=True, text=True).stdout.strip()

    def ask(self, *fields, timeout=120):
        """A request to the console : its answer (a dict) ; Failure : an error, no answer in time, the game gone."""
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
            reply = json.loads(data)
        except (OSError, ValueError) as e:
            raise Failure(f"{self.run} : {fields[0]} : {e!r}")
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
        self.ask("speed", n)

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
        # (A wild Pokemon met meanwhile : its fight first, no teleport during one)
        for _ in range(400):
            if self.talking():
                self.press("Return", 3)
            elif not self.fighting():
                break
            self.wait(250)
        self.script("tools/agent/warp.miniska", name, x, y)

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
        """A battle to its end (the run : SAD_BATTLE_AUTOPLAY=1) : won, fled, the hit points of the first Pokemon."""
        out = self.script("tools/agent/battle.miniska", monster, level, grade, timeout=limit)
        m = re.match(r"won=(\w+) fled=(\w+) hp=(-?\d+)", out)
        return m.group(1) == "true", m.group(2) == "true", int(m.group(3))


class Thing:
    """What stands in a dungeon : Levels/dungeon.miniska, place, <what>, <x>, <y>, <dungeon>, <room>, ..."""
    def __init__(self, floor, args):
        self.floor, self.what, self.x, self.y, self.room, self.more = floor, args[1], int(args[2]), int(args[3]), args[5], args[6:]
        self.args = args

    def __str__(self):
        return f"{self.what:9} {self.room:4} {self.floor[-1]}:{self.x},{self.y} {' '.join(self.more)}"


class Dungeon:
    # The way to the boss : what is done, in this order (its walls and doors checked : sad_dungeon)
    ORDER = ["entrance", "lanterns", "key", "door", "nest1", "obstacle1", "nest2", "obstacle2", "champion", "gate", "song", "bosskey", "bossdoor", "boss", "exit"]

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
        if re.match(r"w_(arbre|forge|grotte|atelier)_\d+_\d+_\d$", here):
            self.id = here[:-2]
        self.id = ident or self.id
        self.x, self.y = self._at(self.id)
        self.floors = sorted(os.path.basename(f) for f in glob.glob(f"{self.world}/{self.id}_*") if os.path.isdir(f))
        self.things, self.ways = [], []
        for floor in self.floors:
            for line in open(f"{self.world}/{floor}/{floor}E.txt").read().splitlines()[1:]:
                head, *rest = line.split(", ")
                x, y, trigger, _ = head.split(" ")
                if trigger == "0":
                    self.things.append(Thing(floor, rest))
                elif trigger == "2":
                    self.ways.append((floor, int(x), int(y), rest))
        # The two obstacles in the order they are met : their part (the first one closes stairs or a room of the floor 0)
        doors = sorted((t for t in self.things if t.what == "obstacle"), key=lambda t: int(t.room[1:]))
        nests = {t.more[2]: t for t in self.things if t.what == "nest"}
        self.steps = {f"obstacle{k + 1}": d for k, d in enumerate(doors)}
        self.steps.update({f"nest{k + 1}": nests[d.more[0]] for k, d in enumerate(doors)})
        for what in ("key", "door", "champion", "gate", "bosskey", "bossdoor", "boss"):
            self.steps[what] = next(t for t in self.things if t.what == what)
        self.steps["lanterns"] = [t for t in self.things if t.what == "lantern"]
        self.steps["song"] = next((t for t in self.things if t.what == "singer"), None) or [t for t in self.things if t.what in ("crate", "basin", "canvas")]

    def _at(self, ident):
        return [int(v) for v in open(f"{self.world}/{ident}.landmark").read().split()]

    def chunk(self):
        return f"w_{self.x // 40}_{self.y // 40}", self.x % 40, self.y % 40

    def flag(self, thing):
        return f"{self.id}_{thing.what}_{thing.room}"

    def done(self, step):
        """What the game remembers of a step done : variable -> value."""
        t = self.steps.get(step)
        if step in ("entrance", "exit"):
            return {}
        if step == "lanterns":
            return {f"{self.id}_solved_{t[0].room}": 1, f"{self.id}_lanterns_{t[0].room}": 32}
        if step == "song":
            return {f"{self.id}_solved_{(t[0] if isinstance(t, list) else t).room}": 1}
        out = {self.flag(t): 1}
        if step == "key":
            out[f"{self.id}_keys"] = 1
        elif step == "door":
            out[f"{self.id}_keys"] = 0
        elif step.startswith("nest"):
            out[f"{self.id}_help_{t.more[2]}"] = 1
        elif step in ("champion", "gate"):
            out[f"{self.id}_champion"] = 1
        elif step == "bosskey":
            out[f"{self.id}_bigkey"] = 1
        elif step == "boss":
            out[f"{self.id}_done"] = 1
        return out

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
