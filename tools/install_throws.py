#!/usr/bin/env python3
"""Adds the interrogation throws to Splinter Cell: Conviction, for the Uncut mod.

The throws are made on your PC from your own copies of Splinter Cell: Conviction and
its E3 prototype (May 29, 2009, Xbox 360). No game files come with this script. The
prototype is only read.

Needs Python 3.8 or newer, and install_carry.py in the same folder as this script.
Close the game first. It takes a few seconds.

Put this script, install_carry.py and your prototype's folder into Conviction's main
folder and run this script. Run it again to remove the throws. In a terminal you can
also name the folders:

    python install_throws.py "CONVICTION FOLDER" "PROTOTYPE FOLDER"
    python install_throws.py --undo "CONVICTION FOLDER"

What it changes in Conviction:
  data/AnimationsBundle/Pc/Auto/Common/Animations.bundle      10 animations added
  data/AnimationsBundle/Pc/OnDemand/Common/Animations.bundle  10 animations added
--undo takes these 10 out again. The body carrying moves of install_carry.py are left
alone, and it does not matter which of the two scripts you run first.
"""
import os, struct, sys

sys.dont_write_bytecode = True                                    # no __pycache__ folder in the game
try:
    from install_carry import (IDLE, THROWS, Clip, Problem, add_to_bundle, ask_undo, blocks, bones_of, check, clamp, dec, enc,
                               events, find_conviction, inside, lzx, nlerp, own_conviction,
                               read, read_bundle, remove_from_bundle, search, smooth, start, with_events, write)
except ImportError:
    print("Problem: install_carry.py (from the same version of the mod) must be in the same folder as this script.")
    if len(sys.argv) == 1 and sys.stdin and sys.stdin.isatty():
        input("\nPress Enter to close this window.")
    sys.exit(1)

# Sam's and the guard's animation, and how long after the start of the game's own release the throw begins (seconds).
# The release keeps Sam's hand on the neck until 1.47 s and hands the guard to the physics at 1.57 s; the throws want that sooner.
PROTOTYPE = ((0x32EC6DC4, 0x4593B9B8, .80),                       # forward, right, backward, left
             (0x7CD19C9E, 0xCF94BC3D, .90),
             (0x2E1FAB00, 0x6EA141EB, .85),
             (0xB96F344E, 0x3278B437, .88))
RETAIL = (0x2E1FAB00, 0x6EA141EB)                                 # the back throw that is still in the finished game
RELEASE = (0x71943317, 0x10FBAA4D)                                # letting go: Sam, guard
WAITING = (0x41B9C0AE, 0x3C694BCE)                                # standing still during an interrogation
FROM_PROTOTYPE, FROM_RETAIL = 0x00E30529, 0x00C51100              # new number = old number ^ this
AHEAD, SIDE, TURN = 0x3f030003, 0x3f040003, 0x3e010004            # tracks: prototype forward, prototype right, direction
SINGLE, NPC = "OnDemand/Single/Animations.bundle", "OnDemand/NPC/Animations.bundle"
LEVEL, DEFAULT = "data/AnimationsBundle/Pc/Auto/01_Market/Animations.bundle", "data/AnimationsBundle/Pc/OnDemand/Default/Animations.bundle"


# ---------------------------------------------------------------- the prototype's files (Xbox 360, big endian)

def find_prototype(where):
    if not os.path.isdir(where):
        raise Problem("There is no such folder: " + where)
    for start in ("Default/AnimationsBundle/Xenon", "AnimationsBundle/Xenon", "Xenon", ""):
        folder = inside(where, start) if start else where
        if folder and inside(folder, SINGLE) and inside(folder, NPC):
            return folder
    for folder, _, _ in os.walk(where):
        if os.path.basename(folder).lower() == "xenon" and inside(folder, SINGLE) and inside(folder, NPC):
            return folder
    raise Problem("Could not find AnimationsBundle/Xenon/%s in: %s\n"
                  "If your copy is a disc image or an archive, unpack it first." % (SINGLE, where))


def read_prototype(path, numbers):
    b = read(path)
    n, = struct.unpack_from(">I", b, 0)
    if 8 + n * 0x20 > len(b):
        raise Problem("This file is not as expected: " + path)
    out = {}
    for i in range(n):
        number, at, size = struct.unpack_from(">3I", b, 8 + i * 0x20)
        if number in numbers:
            try:
                out[number] = lzx(b[at:at + size + 0x100], size)      # packed; `size` is the unpacked one
            except (ValueError, IndexError, struct.error):
                raise Problem("This file is damaged, or not from the May 29, 2009 prototype:\n  " + path)
    if set(out) != set(numbers) or any(x[:8] != b"AnD\x1a\x06\x01\0\0" for x in out.values()):
        raise Problem("The throws are not in this file. Is it from the May 29, 2009 prototype?\n  " + path)
    return out


class Old:
    """An animation of the prototype"""

    def __init__(self, x):
        self.x = x
        self.length, = struct.unpack_from(">f", x, 0x84)
        q = struct.unpack_from(">15I", x, 0x88)
        self.bones = [w * 32 + i for w in range(7) for i in range(32) if struct.unpack_from(">I", x, 0x14 + 4 * w)[0] >> i & 1]
        ends = sorted({v for v in q[:8] + (q[10], q[14], len(x) // 4) if v})
        self.tracks = {}
        for section in range(1, 6):
            p = q[section]
            end = min((v for v in ends if v > p), default=p) if p else 0
            while p and p < end:
                size, = struct.unpack_from(">I", x, p * 4)
                kind, = struct.unpack_from("<I", x, p * 4 + 4)
                if size < 8 or size % 4 or p + size // 4 > end:
                    raise ValueError("bad track in the prototype")
                if section == 5:
                    self.stride, self.keys, self.rate = struct.unpack_from(">3H", x, p * 4 + 8)
                    self.at = p * 4 + 16
                    if kind != 0x3e000008 or self.rate != 15 or 16 + self.keys * self.stride != size:
                        raise ValueError("unexpected rotations in the prototype")
                else:
                    n, rate = struct.unpack_from(">HH", x, p * 4 + 8)
                    turn = kind >> 16 == 0x3e01
                    v = list(struct.unpack_from((">%dH" if turn else ">%df") % n, x, p * 4 + 12))
                    for j in range(1, n if turn else 0):          # a direction runs on past a full turn
                        v[j] = v[j - 1] + ((v[j] - v[j - 1] + 32768) % 65536 - 32768)
                    self.tracks[section, kind] = (v, rate)
                p += size // 4
        self.events = []
        for j in range(q[13]):
            at = 4 * (q[14] + 4 * j)
            time, = struct.unpack_from(">f", x, at)
            high, low = struct.unpack_from(">HH", x, at + 4)
            self.events.append((time, high | low << 16) + struct.unpack_from(">II", x, at + 8))

    def track(self, key, t):
        v, rate = self.tracks[key]
        t = max(0, min(t, self.length)) * rate
        i = min(int(t), len(v) - 1)
        j = min(i + 1, len(v) - 1)
        return v[i] + (v[j] - v[i]) * (t - int(t))

    def pose(self, t):
        t = max(0, min(t, self.length - 1e-4)) * self.rate
        i = min(int(t), self.keys - 1)
        j = min(i + 1, self.keys - 1)
        n = len(self.bones)
        a, b = (struct.unpack_from(">%dI" % n, self.x, self.at + k * self.stride) for k in (i, j))
        turns = {bone: nlerp(dec(c), dec(d), t - int(t)) for bone, c, d in zip(self.bones, a, b)}
        return turns, [self.track((3, k), t / self.rate) for k in (0x3f030003, 0x3f040003, 0x3f050003)]


# ---------------------------------------------------------------- making the throws

def fill(release, number, pose, path, ev):
    """A copy of the game's own release with other poses, another way over the ground and other events. The length stays,
    because the game's move table has it."""
    c = Clip(release)
    b = bytearray(release)
    struct.pack_into("<I", b, 8, number)
    for i in range(c.keys):
        struct.pack_into("<%dI" % c.n, b, c.at + i * c.stride, *[enc(q) for q in pose(i / c.rate)[0]])
    for at, v in c.hip_keys(lambda t, axis: pose(t)[1][axis]):
        struct.pack_into("<%df" % len(v), b, at, *v)
    for section, p, kind, _ in blocks(release):
        if section in (3, 5, 6):
            continue
        n, rate = struct.unpack_from("<HH", release, p * 4 + 8)
        v = [path((section, kind), i / rate) for i in range(n)] if n else [None]
        if v[0] is None:
            continue
        if kind >> 16 == 0x3e01:
            struct.pack_into("<%dH" % n, b, p * 4 + 12, *[round(q) & 0xffff for q in v])
        else:
            struct.pack_into("<%df" % n, b, p * 4 + 12, *v)
    x = with_events(bytes(b), ev)
    check(x)
    return x


def from_prototype(old, release, waiting, lead, guard, number):
    """The throw begins `lead` seconds late; until then he keeps moving as in the interrogation."""
    wait = Clip(waiting)
    bones = bones_of(release[0x14:0x30])
    if bones != wait.bones or not set(bones) <= set(old.bones):
        raise ValueError("different skeletons")
    end = lead + old.length

    def own(t):
        turns, hip = old.pose(t)
        return [turns[b] for b in bones], hip

    def pose(t):
        if t >= lead:
            return own(t - lead)                                  # after the end he keeps his last pose
        a, b, u = wait.pose(t), own(0), smooth(clamp((t - (lead - .4)) / .4))
        return ([nlerp(p, q, u) for p, q in zip(a[0], b[0])], [p + (q - p) * u for p, q in zip(a[1], b[1])]) if u > 0 else a

    speed = {k: (old.track((1, k), old.length) - old.track((1, k), old.length - .2)) / .2 for k in (AHEAD, SIDE)}

    def track(key, t):
        v = old.track(key, t - lead)
        if guard and t > end and key[1] in speed:                 # he slides to a stop within 0.4 s
            u = min(t - end, .4)
            v += speed[key[1]] * (u - u * u / .8)
        return v

    def path(key, t):
        # The prototype starts in direction 0: AHEAD = forward, SIDE = right. The release starts at 270 degrees: forward = -SIDE, right = AHEAD.
        if key not in old.tracks:
            if key[0] != 4:
                raise ValueError("a track is missing in the prototype")
            return None
        if key[1] == TURN:
            return track(key, t) + 0xC000
        if key == (1, SIDE):
            return -1 * track((1, AHEAD), t)
        return 1 * track((1, SIDE) if key == (1, AHEAD) else key, t)

    ev = [struct.unpack("<4I", struct.pack("<fIII", e[0] + (lead if e[0] > 0 else 0), *e[1:])) for e in old.events]
    return fill(release, number, pose, path, ev)


def from_retail(throw, release, number):
    c = Clip(throw)
    if bones_of(throw[0x14:0x30]) != bones_of(release[0x14:0x30]) or c.length >= Clip(release).length:
        raise ValueError("the back throw does not fit")
    last = c.length - 1e-4
    raw = {}
    for section, p, kind, size in blocks(throw):
        if section not in (3, 5, 6):
            n, rate = struct.unpack_from("<HH", throw, p * 4 + 8)
            turn = kind >> 16 == 0x3e01
            n = min(n, (size - 12) // (2 if turn else 4))
            v = list(struct.unpack_from(("<%dH" if turn else "<%df") % n, throw, p * 4 + 12))
            for j in range(1, n if turn else 0):
                v[j] = v[j - 1] + ((v[j] - v[j - 1] + 32768) % 65536 - 32768)
            raw[section, kind] = (v, rate)

    def path(key, t):
        v, rate = raw[key]
        f = max(0, min(min(t, last) * rate, len(v) - 1))
        i = int(f)
        return v[i] + (v[min(i + 1, len(v) - 1)] - v[i]) * (f - i)
    return fill(release, number, lambda t: c.pose(min(t, last)), path, events(throw)[1])


def make(level, default, old):
    out = {}
    for sam, guard, lead in PROTOTYPE:
        for side, k in enumerate((sam, guard)):
            number = k ^ FROM_PROTOTYPE
            out[number] = from_prototype(Old(old[k]), level[RELEASE[side]], level[WAITING[side]], lead, side == 1, number)
    for side, k in enumerate(RETAIL):
        out[k ^ FROM_RETAIL] = from_retail(default[k], level[RELEASE[side]], k ^ FROM_RETAIL)
    if set(out) != THROWS:
        raise ValueError("wrong set of throws")
    return out


# ---------------------------------------------------------------- install and undo

def load(root, path, numbers):
    """A file of Conviction with these animations; the level files hold the same ones, so another level will do too"""
    found = inside(root, path)
    if found:
        b = read_bundle(read(found))
        if all(k in b for k in numbers):
            return b
    levels = inside(root, "data/AnimationsBundle/Pc/Auto")
    for name in sorted(os.listdir(levels)) if path == LEVEL and levels else ():
        other = os.path.join(levels, name, "Animations.bundle")
        if name.lower() != "common" and os.path.isfile(other):
            b = read_bundle(read(other))
            if all(k in b for k in numbers):
                return b
    raise Problem("Conviction's file does not have the needed animations: %s\nLet Steam or Ubisoft Connect check its files." % path)


def without_throws(path):
    """(the file without the throws, whether they were in it)"""
    now = read(path)
    if not THROWS & set(read_bundle(now)):
        return now, False
    return remove_from_bundle(now, THROWS), True


def install(conviction, prototype):
    system, paths = find_conviction(conviction)
    root = os.path.dirname(os.path.dirname(system))
    xenon = find_prototype(prototype)
    print("Conviction: " + root)
    print("Prototype:  " + xenon)
    old = {**read_prototype(inside(xenon, SINGLE), [p[0] for p in PROTOTYPE]), **read_prototype(inside(xenon, NPC), [p[1] for p in PROTOTYPE])}
    level, default = load(root, LEVEL, RELEASE + WAITING), load(root, DEFAULT, RETAIL)
    print("Making the throws")
    new = make(level, default, old)
    result = []
    for path in paths:
        b, _ = without_throws(path)
        before = read_bundle(b)
        if IDLE not in before:
            raise Problem("Conviction's file does not have all the moves. Let Steam or Ubisoft Connect check its files.")
        label = before[IDLE][12:16]
        mine = {k: x[:12] + label + x[16:] for k, x in new.items()}
        r = add_to_bundle(b, mine, IDLE)
        after = read_bundle(r)
        if any(after.pop(k) != x for k, x in mine.items()) or after != before or remove_from_bundle(r, THROWS) != b:
            raise ValueError("the originals would have changed")
        result.append(r)
    print("Writing:")
    for path, r in zip(paths, result):
        write(path, r)
        print("  " + path)
    print("Done: %d throw animations added, everything else unchanged." % len(new))


def undo(conviction):
    _, paths = find_conviction(conviction)
    source = [without_throws(p) for p in paths]
    for path, (b, had) in zip(paths, source):
        if had:
            write(path, b)
    print("Done: the throws are gone." if any(h for _, h in source) else "Nothing to do: the throws are not installed.")


def main(args):
    if args in ([], ["--undo"]):
        root = own_conviction()
        if args or (any(without_throws(p)[1] for p in find_conviction(root)[1]) and ask_undo("The throws")):
            undo(root)
        else:
            install(root, search(root, ["Default/AnimationsBundle/Xenon/" + SINGLE, "AnimationsBundle/Xenon/" + SINGLE], "The E3 prototype (May 29, 2009)"))
    elif len(args) == 2 and args[0] == "--undo":
        undo(args[1])
    elif len(args) == 2 and not args[0].startswith("-"):
        install(*args)
    else:
        print(__doc__)
        return 0 if args[0] in ("-h", "--help") else 2
    return 0


if __name__ == "__main__":
    start(main)
