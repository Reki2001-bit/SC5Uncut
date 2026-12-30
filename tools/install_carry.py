#!/usr/bin/env python3
"""Adds the body carrying moves to Splinter Cell: Conviction, for the Uncut mod.

The moves are made on your PC from your own copies of Splinter Cell: Conviction and
Splinter Cell: Blacklist. No game files come with this script. Blacklist is only read.

Needs Python 3.8 or newer. Close the game first. It takes less than a minute.

Put this script and your Blacklist folder into Conviction's main folder and run the
script. Run it again to remove the moves. In a terminal you can also name the folders:

    python install_carry.py "CONVICTION FOLDER" "BLACKLIST FOLDER"
    python install_carry.py --undo "CONVICTION FOLDER"

What it changes in Conviction:
  data/AnimationsBundle/Pc/Auto/Common/Animations.bundle      49 animations added
  data/AnimationsBundle/Pc/OnDemand/Common/Animations.bundle  49 animations added
  src/system/uncut_carry.dat                                  new
The two originals are kept beside the new files as Animations.bundle.uncut_backup.
--undo puts them back. What install_throws.py and install_moves.py added, if you used them, stays in both cases.
"""
import bisect, hashlib, math, os, struct, sys, traceback, zlib

BACKUP = ".uncut_backup"
BUNDLES = ("data/AnimationsBundle/Pc/Auto/Common/Animations.bundle",
           "data/AnimationsBundle/Pc/OnDemand/Common/Animations.bundle")
MOVEBODY = "data/AnimationsBundle/PC/Auto/Movebody/Animations.bundle"
# the result that was tested in the game; other processors may round a last digit differently
TESTED_DAT = "3754d68ae956b640637394f1fa44727f31acd12dd873fda0a32fd43b3790e929"


class Problem(Exception):
    pass


# ---------------------------------------------------------------- files and folders

def inside(folder, path):
    """A path below a folder, upper and lower case ignored; None if it is not there."""
    for part in path.split("/"):
        exact = os.path.join(folder, part)
        if not os.path.exists(exact):
            try:
                names = [n for n in os.listdir(folder) if n.lower() == part.lower()]
            except OSError:
                return None
            if not names:
                return None
            exact = os.path.join(folder, names[0])
        folder = exact
    return folder


def game_root(where, must_have, name):
    """The game's main folder, also when a folder a few levels below it was given."""
    if not os.path.isdir(where):
        raise Problem("There is no such folder: " + where)
    folder = os.path.abspath(where)
    for _ in range(4):
        if inside(folder, must_have):
            return folder
        folder = os.path.dirname(folder)
    raise Problem("This does not look like the folder of %s: %s\n(%s is missing)" % (name, where, must_have))


def own_conviction():
    """Conviction's main folder, when this script (or the terminal) is somewhere in it"""
    for folder in (os.path.dirname(os.path.abspath(__file__)), os.getcwd()):
        for _ in range(6):
            if inside(folder, BUNDLES[0]) and inside(folder, "src/system/conviction_game.exe"):
                return folder
            folder = os.path.dirname(folder)
    raise Problem("Put this script into the main folder of Splinter Cell: Conviction\n"
                  "(the one with the folders \"data\" and \"src\" in it) and run it again.")


def subfolders(folder):
    try:
        return [os.path.join(folder, n) for n in sorted(os.listdir(folder)) if os.path.isdir(os.path.join(folder, n))]
    except OSError:
        return []


def search(root, paths, name):
    """The folder that has one of these paths: in Conviction's main folder, up to three levels down, or right beside Conviction"""
    level = [f for f in subfolders(root) if os.path.basename(f).lower() not in ("data", "src", "redist", "support")]
    for look in (0, 1, 2, 3):
        for folder in [root] + level if look == 0 else level:
            if any(inside(folder, p) for p in paths):
                return folder
        if look < 2:
            level = [s for f in level for s in subfolders(f)]
        else:
            level = subfolders(os.path.dirname(root))
    raise Problem("%s was not found. Put its folder into this one and run the script again:\n  %s\n"
                  "Copy the folder itself. Do not mix its files with Conviction's.\n"
                  "If your copy is a disc image or an archive, unpack it first." % (name, root))


def read(path):
    with open(path, "rb") as f:
        return f.read()


def write(path, data):
    """Write beside the target first, so that a half written file never takes its place."""
    temp = path + ".uncut_new"
    try:
        with open(temp, "wb") as f:
            f.write(data)
            f.flush()
            os.fsync(f.fileno())
        if read(temp) != data:
            raise Problem("Writing failed: " + path)
        os.replace(temp, path)
    finally:
        if os.path.exists(temp):
            os.remove(temp)


# ---------------------------------------------------------------- LZX (XMemCompress), 128 KB window

EXTRA = [0, 0, 0, 0] + [i // 2 - 1 for i in range(4, 36)] + [17] * 20
BASE = [0]
for _e in EXTRA[:-1]:
    BASE.append(BASE[-1] + (1 << _e))


class Bits:
    def __init__(self, data):
        self.b, self.p, self.v, self.n = data + b"\0" * 8, 0, 0, 0

    def need(self, n):
        while self.n < n:
            w = self.b[self.p] | self.b[self.p + 1] << 8 if self.p + 1 < len(self.b) else 0
            self.p += 2
            self.v = (self.v << 16 | w) & 0xffffffffffff
            self.n += 16

    def get(self, n):
        if not n:
            return 0
        self.need(n)
        self.n -= n
        return self.v >> self.n & ((1 << n) - 1)


def code_tree(lengths):
    tree, code = {}, 0
    for n in range(1, 17):
        for i, x in enumerate(lengths):
            if x == n:
                tree[n, code] = i
                code += 1
        code <<= 1
    return tree


def symbol(bits, tree):
    code = 0
    for n in range(1, 17):
        code = code << 1 | bits.get(1)
        if (n, code) in tree:
            return tree[n, code]
    raise ValueError("bad code")


def code_lengths(bits, table, i, end):
    pre = code_tree([bits.get(4) for _ in range(20)])
    size = len(table)
    while i < end:
        s = symbol(bits, pre)
        if s == 17:
            n, v = bits.get(4) + 4, 0
        elif s == 18:
            n, v = bits.get(5) + 20, 0
        elif s == 19:
            n = bits.get(1) + 4
            v = (table[i] - symbol(bits, pre)) % 17
        else:
            n, v = 1, (table[i] - s) % 17
        table[i:i + n] = [v] * n
        i += n
    del table[size:]


def lzx(data, total):
    out, at, slots = bytearray(), 0, 34
    symbols = 256 + slots * 8
    main_len, long_len, recent = [0] * symbols, [0] * 249, [1, 1, 1]
    left = kind = 0
    main = long = align = None
    first = True
    while len(out) < total:
        if data[at] == 0xff:
            size, packed = struct.unpack_from(">HH", data, at + 1)
            at += 5
        else:
            (packed,), size = struct.unpack_from(">H", data, at), 0x8000
            at += 2
        if not packed or not size:
            raise ValueError("ends early")
        bits, end = Bits(data[at:at + packed]), len(out) + size
        at += packed
        if first:
            first = False
            if bits.get(1):
                bits.get(32)
        while len(out) < end:
            if not left:
                kind = bits.get(3)
                left = bits.get(16) << 8 | bits.get(8)
                if kind == 2:
                    align = code_tree([bits.get(3) for _ in range(8)])
                if kind in (1, 2):
                    code_lengths(bits, main_len, 0, 256)
                    code_lengths(bits, main_len, 256, symbols)
                    main = code_tree(main_len)
                    code_lengths(bits, long_len, 0, 249)
                    long = code_tree(long_len)
                elif kind == 3:
                    if bits.n == 0:
                        bits.need(16)
                    bits.n = 0
                    recent = list(struct.unpack_from("<III", bits.b, bits.p))
                    bits.p += 12
                else:
                    raise ValueError("block type %d" % kind)
            if kind == 3:
                n = min(left, end - len(out))
                out += bits.b[bits.p:bits.p + n]
                bits.p += n
                left -= n
                continue
            s = symbol(bits, main)
            if s < 256:
                out.append(s)
                left -= 1
                continue
            s -= 256
            n, slot = s & 7, s >> 3
            if n == 7:
                n += symbol(bits, long)
            n += 2
            if slot < 3:
                back = recent[slot]
                recent[slot], recent[0] = recent[0], back
            else:
                e, back = EXTRA[slot], BASE[slot] - 2
                if kind == 2 and e >= 3:
                    back += bits.get(e - 3) << 3
                    back += symbol(bits, align)
                else:
                    back += bits.get(e)
                recent = [back, recent[0], recent[1]]
            if back > len(out):
                raise ValueError("bad distance")
            for _ in range(n):
                out.append(out[-back])
            left -= n
    return bytes(out)


# ---------------------------------------------------------------- the two games' animation bundles

def bundle_table(b):
    head = 0x28 if b[0x14:0x1a] == b"bundle" else 0
    n, = struct.unpack_from("<I", b, head)
    if head + 8 + n * 0x20 > len(b):
        raise ValueError("bad number of entries")
    return head, n


def read_bundle(b):
    """Conviction: {number: animation}"""
    head, n = bundle_table(b)
    out = {}
    for i in range(n):
        number, at, size = struct.unpack_from("<III", b, head + 8 + i * 0x20)
        if at + head + size > len(b):
            raise ValueError("bad entry")
        out[number] = b[at + head:at + head + size]
    return out


def read_blacklist(b):
    """Blacklist: {number: (packed animation, unpacked size)}"""
    n, = struct.unpack_from("<I", b, 0x14)
    if 0x1c + n * 12 > len(b):
        raise ValueError("bad number of entries")
    rows = []
    for i in range(n):
        number, at, size = struct.unpack_from("<III", b, 0x1c + i * 12)
        rows.append((at + 0x14, number, size & 0xfffffff))
    rows.sort()
    ends = [r[0] for r in rows[1:]] + [len(b)]
    return {number: (b[at:end], size) for (at, number, size), end in zip(rows, ends)}


def add_to_bundle(b, new, like):
    """The bundle with extra animations; every original stays as it is."""
    head, n = bundle_table(b)
    table = head + 8
    entries = []
    for i in range(n):
        r = b[table + i * 0x20:table + (i + 1) * 0x20]
        number, at, size = struct.unpack_from("<III", r)
        entries.append((number, r, b[at + head:at + head + size]))
    numbers = [e[0] for e in entries]
    if numbers != sorted(set(numbers)):
        raise ValueError("entries are not sorted")
    tag = entries[bisect.bisect_left(numbers, like)][1]
    first = struct.unpack_from("<I", entries[0][1], 4)[0] + head
    for number, data in new.items():
        if number in numbers:
            raise ValueError("%08X is already there" % number)
        entries.append((number, struct.pack("<I", number) + tag[4:], data))
    entries.sort(key=lambda e: e[0])
    gap = b[table + n * 0x20:first]
    at = table + len(entries) * 0x20 + len(gap)
    rows, out = [], []
    for number, r, data in entries:
        rows.append(r[:4] + struct.pack("<II", at - head, len(data)) + r[12:])
        out.append(data)
        at += len(data)
    top = bytearray(b[:table])
    struct.pack_into("<I", top, head, len(entries))
    if head:
        struct.pack_into("<I", top, 0x10, at - head)
    return bytes(top) + b"".join(rows) + gap + b"".join(out)


# ---------------------------------------------------------------- Sam's skeleton (a Havok file inside PEC-Main.umd)

def remove_from_bundle(b, numbers):
    """The bundle without these animations: the exact opposite of add_to_bundle."""
    head, n = bundle_table(b)
    table = head + 8
    first = struct.unpack_from("<I", b, table + 4)[0] + head
    gap = b[table + n * 0x20:first]
    keep = [b[table + i * 0x20:table + (i + 1) * 0x20] for i in range(n)]
    keep = [r for r in keep if struct.unpack_from("<I", r)[0] not in numbers]
    at = table + len(keep) * 0x20 + len(gap)
    rows, out = [], []
    for r in keep:
        start, size = struct.unpack_from("<II", r, 4)
        rows.append(r[:4] + struct.pack("<I", at - head) + r[8:])
        out.append(b[start + head:start + head + size])
        at += size
    top = bytearray(b[:table])
    struct.pack_into("<I", top, head, len(keep))
    if head:
        struct.pack_into("<I", top, 0x10, at - head)
    return bytes(top) + b"".join(rows) + gap + b"".join(out)


def compact(b, o):
    v = b[o]
    o += 1
    r, shift, negative, more = v & 63, 6, v & 128, v & 64
    while more:
        v = b[o]
        o += 1
        r |= (v & 127) << shift
        shift += 7
        more = v & 128
    return (-r if negative else r), o


def read_umd(b):
    if b[:4] != b"EPCK":
        raise ValueError("not a package")
    step, total = struct.unpack_from("<II", b, 4)
    _, size, packed = struct.unpack_from("<III", b, 17)
    table = zlib.decompress(b[29:29 + packed]) if packed else b[29:29 + size]
    at = 29 + (packed or size)
    n, p = compact(table, 0)
    out = []
    for i in range(n):
        size, p = compact(table, p)
        kind, p = compact(table, p)
        piece = b[at:at + size]
        out.append(lzx(piece, min(step, total - i * step)) if kind == 2 else piece)
        at += size
    return b"".join(out)


HAVOK = bytes.fromhex("57e0e05710c0c010")


def find_skeleton(system):
    path = inside(system, "UMDS/PEC-Main.umd")
    if path:
        d = read_umd(read(path))
        for key in range(256):                                     # stored with one fixed value mixed into every byte
            magic, at = bytes(c ^ key for c in HAVOK), -1
            while True:
                at = d.find(magic, at + 1)
                if at < 0:
                    break
                plain = d[at:at + 0x24000].translate(bytes(c ^ key for c in range(256)))
                if b"Ragdoll_SAM_0_Hips" in plain and plain[0x11] == 1:       # 1 = the PC version
                    return plain
    path = inside(system, "unpacked/data/interanim/havok/sam_sc5_ragdoll_win.hkx")
    if path:
        return read(path)
    raise Problem("Sam's skeleton was not found in src/system/UMDS/PEC-Main.umd.\n"
                  "Let Steam or Ubisoft Connect check Conviction's files, then try again.")


class Havok:
    def __init__(self, b):
        n, = struct.unpack_from("<I", b, 0x14)
        rows, names = [], {}
        for i in range(n):
            o = 0x40 + 0x30 * i
            rows.append(struct.unpack_from("<7I", b, o + 0x14))
            names[b[o:o + 0x14].split(b"\0")[0]] = rows[-1]
        base, local, glob, virtual, _, end, _ = names[b"__data__"]
        self.b, self.base, self.link, self.objects = b, base, {}, []
        for p in range(base + local, base + glob, 8):
            x, y = struct.unpack_from("<II", b, p)
            if x != 0xffffffff:
                self.link[x] = y
        for p in range(base + glob, base + virtual, 12):
            x, _, y = struct.unpack_from("<III", b, p)
            if x != 0xffffffff:
                self.link[x] = y
        for p in range(base + virtual, min(base + end, len(b) - 11), 12):
            x, k, y = struct.unpack_from("<III", b, p)
            if x != 0xffffffff:
                c = rows[k][0] + y
                self.objects.append((x, b[c:c + 80].split(b"\0")[0]))

    def word(self, o):
        return struct.unpack_from("<I", self.b, self.base + o)[0]

    def floats(self, o, n):
        return struct.unpack_from("<%df" % n, self.b, self.base + o)

    def text(self, o):
        return self.b[self.base + o:self.base + o + 80].split(b"\0")[0].decode("latin1")


# ---------------------------------------------------------------- rotations: w x y z

HALF = math.sqrt(.5)
STORED = ((1, 2, 3), (2, 3, 0), (3, 0, 1), (0, 1, 2))             # the three stored values go round from the largest one


def dec(w):
    i, q, s = w >> 30, [0] * 4, 0
    for k, h in zip(STORED[i], (0, 10, 20)):
        q[k] = ((w >> h & 1023) - 511) / 511 * HALF
        s += q[k] * q[k]
    q[i] = math.sqrt(max(0, 1 - s))
    return q


def enc(q):
    i = max(range(4), key=lambda j: abs(q[j]))
    s, w = -1 if q[i] < 0 else 1, i << 30
    for k, h in zip(STORED[i], (0, 10, 20)):
        w |= max(0, min(1023, round(q[k] * s / HALF * 511) + 511)) << h
    return w


def dec_ranged(h, w):
    """Blacklist's second kind: a centre and a range per bone"""
    c, r = [(v - 127) / 127 for v in h[:4]], [v / 127 * HALF / 2 for v in h[4:]]
    d, q = (3, 0, 1, 2)[w >> 30], [0] * 4
    for k, s in zip([k for k in (3, 0, 1, 2) if k != d], (0, 10, 20)):
        q[k] = c[k] + ((w >> s & 1023) - 511) / 511 * r[k]
    q[d] = math.copysign(math.sqrt(max(0, 1 - sum(v * v for v in q))), c[d])
    return [q[3], q[0], q[1], q[2]]


def mul(a, b):
    w, x, y, z = a
    W, X, Y, Z = b
    return [w * W - x * X - y * Y - z * Z, w * X + x * W + y * Z - z * Y,
            w * Y - x * Z + y * W + z * X, w * Z + x * Y - y * X + z * W]


def inv(q):
    return [q[0], -q[1], -q[2], -q[3]]


def rot(q, v):
    return mul(mul(q, [0, *v]), inv(q))[1:]


def nlerp(a, b, t):
    s = -1 if sum(p * q for p, q in zip(a, b)) < 0 else 1
    r = [p * (1 - t) + q * t * s for p, q in zip(a, b)]
    n = math.sqrt(sum(v * v for v in r))
    return [v / n for v in r]


def average(v):
    m = list(v[0])
    for q in v[1:]:
        s = 1 if sum(a * b for a, b in zip(m, q)) >= 0 else -1
        m = [a + s * b for a, b in zip(m, q)]
    n = math.sqrt(sum(a * a for a in m))
    return [a / n for a in m]


def from_axes(c):
    m = [[c[j][i] for j in range(3)] for i in range(3)]
    t = m[0][0] + m[1][1] + m[2][2]
    q = [math.sqrt(max(0, 1 + t)) / 2, math.sqrt(max(0, 1 + m[0][0] - m[1][1] - m[2][2])) / 2,
         math.sqrt(max(0, 1 - m[0][0] + m[1][1] - m[2][2])) / 2, math.sqrt(max(0, 1 - m[0][0] - m[1][1] + m[2][2])) / 2]
    i = max(range(4), key=lambda k: q[k])
    w, x, y, z = q
    d = 4 * q[i]
    if i == 0:
        r = [w, (m[2][1] - m[1][2]) / d, (m[0][2] - m[2][0]) / d, (m[1][0] - m[0][1]) / d]
    elif i == 1:
        r = [(m[2][1] - m[1][2]) / d, x, (m[0][1] + m[1][0]) / d, (m[0][2] + m[2][0]) / d]
    elif i == 2:
        r = [(m[0][2] - m[2][0]) / d, (m[0][1] + m[1][0]) / d, y, (m[1][2] + m[2][1]) / d]
    else:
        r = [(m[1][0] - m[0][1]) / d, (m[0][2] + m[2][0]) / d, (m[1][2] + m[2][1]) / d, z]
    n = math.sqrt(sum(v * v for v in r))
    return [v / n for v in r]


def turned(a, v):
    c, s = math.cos(a), math.sin(a)
    return [v[0] * c - v[1] * s, v[0] * s + v[1] * c, v[2]]


def smooth(u):
    return u * u * (3 - 2 * u)


def clamp(v):
    return max(0, min(1, v))


# ---------------------------------------------------------------- Blacklist animation -> Conviction animation

# Blacklist's Sam rests in a slightly different pose: the difference for each bone, measured by comparing moves both games have.
# The collar bones (7 and 26) have two parts and hang on bone 5.
RESTING = {
    0: [1.0, 0.0, 0.0, 0.0],
    1: [1.0, 0.0, 0.0, 0.0],
    2: [1.0, 0.0, 0.0, 0.0],
    3: [0.9990489789581873, -0.0001737944743771709, -0.0003673994095581036, -0.043600142841026895],
    4: [0.9990164541317774, -0.00033286041896011165, -0.00011047710512883564, -0.04433961403441879],
    5: [0.996180002888132, 0.0005082714106792003, 0.0006053937979558029, 0.08731996910400294],
    6: [1.0000000000000002, 0.0, 0.0, 0.0],
    7: [[-0.009456634905669918, -0.587583342030817, -0.14876428353699864, -0.7953147654657754],
        [0.08490291766854828, -0.6009935440438812, -0.04844751260549853, -0.7932534860379018]],
    8: [0.9854559607124846, 0.016666411358348385, -0.028878736331974908, 0.16662772523363656],
    9: [0.9244989227626983, 0.0, 0.0, 0.38118465579114047],
    10: [0.999116523053729, 0.04198974538983422, -0.0008991303550278341, -0.0014920481658505444],
    26: [[-0.0006767639774992711, -0.5828697181804179, -0.1457619146587282, 0.7993846995369756],
        [0.07724547091723347, 0.5963042577092423, 0.04398339881255421, -0.7978219288096189]],
    27: [0.9854220449335028, -0.01617703569196552, 0.028743821706678663, 0.1668996392715969],
    28: [0.9241899085099938, 0.0, 0.0, 0.3819332572692371],
    29: [0.999123805680287, -0.04181387646677717, 0.0016557343161503202, -0.0006922439133359992],
    45: [0.992046224016602, 0.032138429618720286, -0.010873820856283434, -0.12121539001310772],
    46: [0.9775810303380512, 0.0, 0.0, 0.21055956193722053],
    47: [0.9958921691944096, -0.023731349878329352, 0.0149331816587174, -0.08609651825569754],
    48: [0.999999042423653, -5.95106429136374e-05, -0.0013825684806824511, -1.070778410787454e-05],
    49: [0.9920786889464199, -0.03220152234470583, 0.010865074231788254, -0.12093339926990282],
    50: [0.9775697220044539, 0.0, 0.0, 0.21061205715754905],
    51: [0.9958879234488794, 0.02301894322870244, -0.016068667469796315, -0.08613460458525118],
    52: [1.0, 0.0, -2.168404344971009e-19, 0.0],
    53: [1.0, 0.0, 0.0, 0.0],
    11: [0.9555187617136524, -0.27964387719660905, -0.0750177788376178, -0.056174111634510304],
    12: [0.9993449599140795, 0.0, 0.0, -0.03618910187234277],
    13: [0.9938160216192456, 0.0, 0.0, 0.11103925059588249],
    14: [0.9937789228813629, 0.022810923748404797, -0.05961858752047556, -0.09126192095592794],
    15: [0.9957445629231279, 0.0, 0.0, 0.09215620114256559],
    16: [0.9998503211595613, 0.0, 0.0, 0.017301308537854165],
    17: [0.9982889217170101, 0.022491666069348836, -0.04559244752133645, -0.028890871629779297],
    18: [0.9999909063651234, 0.0, 0.0, -0.004264643837281951],
    19: [0.9999632534125791, 0.0, 0.0, 0.008572737283400578],
    20: [0.9971515108759691, 0.041978280073945023, -0.058048675951340306, -0.023601685958886405],
    21: [1.0, 0.0, 0.0, 0.0],
    22: [0.9999910693317784, 0.0, 0.0, 0.0042262580004552575],
    23: [0.9927539668462317, 0.04413796574280067, -0.05323057753217023, 0.09827465037714495],
    24: [0.941855643327289, 0.0, 0.0, -0.3360177780007164],
    25: [0.9999641691676655, 0.0, 0.0, 0.008465245467214083],
    30: [0.9553020944072718, 0.28039310522096117, 0.07497738538196692, -0.05617834677979608],
    31: [0.9993350558522871, 0.0, 0.0, -0.03646157079317969],
    32: [0.9938504344378648, 0.0, 0.0, 0.11073081760588382],
    33: [0.9937634024488258, -0.02273262348516333, 0.05931029037104488, -0.09165051685024797],
    34: [0.9956915097547756, 0.0, 0.0, 0.09272765176718104],
    35: [0.9998524633926357, 0.0, 0.0, 0.017177061671840244],
    36: [0.9983090262024813, -0.022713544733180477, 0.04523283817777993, -0.028586245620748407],
    37: [0.9999887525605655, 0.0, 0.0, -0.0047428633085926375],
    38: [0.9999617230582313, 0.0, 0.0, 0.008749423890349384],
    39: [0.9971718412495841, -0.041783609967903965, 0.05783503423016777, -0.0236126612765144],
    40: [1.0, 0.0, 0.0, 0.0],
    41: [0.9999895963687796, 0.0, 0.0, 0.004561485964589662],
    42: [0.9927574555638332, -0.043826243381081334, 0.05320871864049275, 0.09839068591163824],
    43: [0.9416608000398946, 0.0, 0.0, -0.3365634229506015],
    44: [0.99996258046984, 0.0, 0.0, 0.00865087626188965],
}


def bones_of(mask):
    return [i for i in range(224) if mask[i // 8] >> (i % 8) & 1]


def to_conviction(pose):
    out = {}
    for b in sorted(pose):
        if b not in (7, 26):
            out[b] = mul(inv(RESTING[b]), pose[b]) if b in RESTING else pose[b]
    for b in (7, 26):
        if b in pose:
            left, right = RESTING[b]
            out[b] = mul(inv(right), mul(inv(out[5]), mul(inv(left), pose[b])))
    return out


def rotation_block(d, bones, fingers):
    size, kind = struct.unpack_from("<II", d)
    n = len(bones)
    if fingers:
        keys, stride = struct.unpack_from("<II", d, 8)
        at = 16 + 4 * keys
        head = d[:at]
        if kind != 0x3e00000a or stride != 4 * n:
            raise ValueError("finger block")
        rows = [(dict(zip(bones, map(dec, struct.unpack_from("<%dI" % n, d, at + i * stride)))), b"") for i in range(keys)]
    else:
        stride, keys = struct.unpack_from("<HH", d, 8)
        tail = 12 if 53 in bones else 0
        if kind == 0x3e000008:
            if stride != 4 * n + tail:
                raise ValueError("rotation block")
            rows = [(dict(zip(bones, map(dec, struct.unpack_from("<%dI" % n, d, 16 + i * stride)))),
                     d[16 + i * stride + 4 * n:16 + (i + 1) * stride]) for i in range(keys)]
        elif kind == 0x3e00000b and not tail and stride == 4 * n:
            h = [struct.unpack_from("<8B", d, 16 + 8 * i) for i in range(n)]
            at = 16 + 8 * n
            rows = [({b: dec_ranged(h[j], w) for j, (b, w) in
                      enumerate(zip(bones, struct.unpack_from("<%dI" % n, d, at + i * stride)))}, b"") for i in range(keys)]
        else:
            raise ValueError("rotation type %x" % kind)
        head = struct.pack("<IIHHI", 16 + keys * stride, 0x3e000008, stride, keys, struct.unpack_from("<I", d, 12)[0])
    out = [head]
    for pose, rest in rows:
        o = to_conviction(pose)
        out.append(struct.pack("<%dI" % n, *[enc(o[b]) for b in bones]) + rest)
    return b"".join(out)


def fields(x):
    return struct.unpack_from("<15I", x, 0xa4)


def steady_track(kind, value, length):
    """Conviction has no tracks with a single value: repeat it"""
    n = int(length * 15) + 2
    if kind == 0x3e010000:
        d = struct.pack("<H", round((value % (2 * math.pi)) / (2 * math.pi) * 65535)) * n
        d, t = d + b"\0" * (-len(d) % 4), 4
    else:
        d, t = struct.pack("<f", value) * n, 3
    return struct.pack("<IIHH", 12 + len(d), kind | t, n, 15) + d


def convert(b):
    if b[:4] != b"AnD\x1a" or struct.unpack_from("<I", b, 4)[0] != 0x108:
        raise ValueError("not a Blacklist animation")
    lists = [b[0x14 + 28 * i:0x30 + 28 * i] for i in range(5)]
    q = struct.unpack_from("<16I", b, 0xc0)
    end = q[9]
    if any(lists[4]) or q[7] or end != q[15] + 4 * q[14] or end * 4 > len(b):
        raise ValueError("unexpected layout")
    w = struct.unpack("<%dI" % end, b[:end * 4])
    length, = struct.unpack_from("<f", b, 0xbc)
    marks = sorted({o for o in q[:7] + (q[8], q[11], q[15], end) if o})
    fingers = set(bones_of(lists[3]))
    cut = {}                                                      # old place -> (old length, new bytes), in words
    for p, i in {q[i]: i for i in range(7) if q[i]}.items():
        e = min(o for o in marks if o > p)
        while p < e and w[p] >= 8 and w[p] % 4 == 0 and p + w[p] // 4 <= e:
            kind = w[p + 1]
            if i in (5, 6):
                bones = bones_of(lists[3]) if i == 6 else [z for z in bones_of(lists[0]) if z not in fingers]
                cut[p] = (w[p] // 4, rotation_block(b[p * 4:p * 4 + w[p]], bones, i == 6))
            elif w[p] == 12 and i in (1, 2, 3) and kind in (0x3e010000, 0x3f030000, 0x3f040000, 0x3f050000, 0x3e050000):
                cut[p] = (3, steady_track(kind, struct.unpack("<f", struct.pack("<I", w[p + 2]))[0], length))
            elif w[p] == 12 and i == 0:
                cut[p] = (3, struct.pack("<4I", 36, kind | (2 if kind >> 16 == 0x3f01 else 1), 1, 0) + struct.pack("<f", length)
                          + b[p * 4 + 8:p * 4 + 12] + bytes(12))
            p += w[p] // 4
    out, new, p = bytearray(), {}, 64
    while p <= end:
        new[p] = 56 + len(out) // 4
        if p == end:
            break
        if p in cut:
            out += cut[p][1]
            p += cut[p][0]
        else:
            out += b[p * 4:p * 4 + 4]
            p += 1
    move = lambda o: new[o] if o else 0
    a = (new[q[11]] - 56) * 4
    x = struct.unpack_from("<3I", out, a)
    if x[0]:
        if x[1] != q[11] + 3 or x[2] and not x[1] < x[2] <= q[13]:
            raise ValueError("step table")
        struct.pack_into("<2I", out, a + 4, new[x[1]], move(x[2]))
    f = [move(o) for o in q[:7] + (q[8],)] + [0, q[10], move(q[11]), q[12], move(q[13]), q[14], move(q[15])]
    body = int.from_bytes(lists[0], "little") & ~int.from_bytes(lists[3], "little")
    return (b[:4] + struct.pack("<I", 0x107) + b[8:0x14] + body.to_bytes(28, "little") + lists[3] + lists[1] + lists[2]
            + b[0xa0:0xc0] + struct.pack("<15I", *f) + bytes(out))


# ---------------------------------------------------------------- reading Conviction animations

def blocks(x):
    """(section, place in words, type, size)"""
    w = struct.unpack("<%dI" % (len(x) // 4), x[:len(x) // 4 * 4])
    q = fields(x)
    ends = sorted({o for o in q[:7] + (q[10], q[14], q[7]) if o})
    for i in range(7):
        p = q[i]
        if not p:
            continue
        e = min(o for o in ends if o > p)
        while p < e:
            if w[p] < 8 or w[p] % 4 or p + w[p] // 4 > e:
                break                                             # a kind of data that is not needed here
            yield i, p, w[p + 1], w[p]
            p += w[p] // 4


def check(x):
    """Every place and direction track must have as many keys as it says and last the whole animation."""
    length, = struct.unpack_from("<f", x, 0xa0)
    for i, p, kind, size in blocks(x):
        if i in (1, 2, 3, 4) and kind & 0xff in (3, 4):
            n, rate = struct.unpack_from("<HH", x, p * 4 + 8)
            if 12 + (n * (2 if kind & 0xff == 4 else 4) + 3) // 4 * 4 != size or \
                    not length - .01 <= (n - 1) / rate <= length + 2.1 / rate + .01:
                raise ValueError("bad track in %08X" % struct.unpack_from("<I", x, 8))


def events(x):
    q = fields(x)
    return q[14], [struct.unpack_from("<4I", x, 4 * (q[14] + 4 * j)) for j in range(q[13])]


def with_events(x, ev):
    at = events(x)[0]
    b = bytearray(x[:4 * at] + b"".join(struct.pack("<4I", *e) for e in ev))
    struct.pack_into("<I", b, 0xa4 + 4 * 13, len(ev))
    return bytes(b)


class Clip:
    def __init__(self, x):
        self.x = x
        self.length, = struct.unpack_from("<f", x, 0xa0)
        B = list(blocks(x))
        self.hip = [p for i, p, t, _ in B if i == 3 and t & 0xff == 3]
        turn = [(p, t) for i, p, t, _ in B if i == 5]
        fing = [(p, t) for i, p, t, _ in B if i == 6]
        if len(self.hip) != 3 or len(turn) != 1 or len(fing) != 1 or turn[0][1] != 0x3e000008 or fing[0][1] != 0x3e00000a:
            raise ValueError("unexpected animation")
        p = turn[0][0] * 4
        self.stride, self.keys, self.rate = struct.unpack_from("<HHI", x, p + 8)
        self.at = p + 16
        p = fing[0][0] * 4
        self.fkeys, self.fsize = struct.unpack_from("<II", x, p + 8)
        self.fat = p + 16 + 4 * self.fkeys
        self.bones = bones_of(x[0x14:0x30])
        self.n = len(self.bones)

    def pose(self, t):
        t = t % self.length * self.rate
        i = int(t)
        u = t - i
        i = min(i, self.keys - 1)
        j = min(i + 1, self.keys - 1)
        a, b = (struct.unpack_from("<%dI" % self.n, self.x, self.at + k * self.stride) for k in (i, j))
        hip = []
        for p in self.hip:
            n, rate = struct.unpack_from("<HH", self.x, p * 4 + 8)
            v = struct.unpack_from("<%df" % n, self.x, p * 4 + 12)
            q = t / self.rate * rate
            k = min(int(q), n - 1)
            m = min(k + 1, n - 1)
            hip.append(v[k] + (v[m] - v[k]) * (q - int(q)))
        return [nlerp(dec(c), dec(d), u) for c, d in zip(a, b)], hip

    def by_bone(self, t):
        return dict(zip(self.bones, self.pose(t)[0]))

    def fingers(self):
        return self.x[self.fat:self.fat + self.fsize]

    def hip_keys(self, value):
        """new hip values: value(time, axis) -> [(place in bytes, floats)]"""
        for a, p in enumerate(self.hip):
            n, rate = struct.unpack_from("<HH", self.x, p * 4 + 8)
            yield p * 4 + 12, [value(i / rate, a) for i in range(n)]


def tracks(x):
    """Sam's way over the ground: {type: (values, rate)} for sections 1 and 2"""
    out = {1: {}, 2: {}}
    for i, p, kind, size in blocks(x):
        if i in (1, 2):
            n, rate = struct.unpack_from("<HH", x, p * 4 + 8)
            if kind >> 16 == 0x3e01:
                v = struct.unpack_from("<%dH" % min(n, (size - 12) // 2), x, p * 4 + 12)
            else:
                v = struct.unpack_from("<%df" % min(n, (size - 12) // 4), x, p * 4 + 12)
            out[i][kind] = (v, rate)
    return out


def at_time(v, f):
    i = min(int(f), len(v) - 1)
    j = min(i + 1, len(v) - 1)
    return v[i] + (v[j] - v[i]) * (f - i if i < len(v) - 1 else 0)


def way(x):
    """time -> (metres forward, metres to the right, direction)"""
    t = tracks(x)
    both = {**t[1], **t[2]}
    side, ahead, turn = both[0x3f030003], both[0x3f040003], both.get(0x3e010004)
    un, p = [], 0
    for i, v in enumerate(turn[0] if turn else ()):
        v &= 0xffff
        if i:
            v = p + ((v - p + 32768) % 65536 - 32768)
        un.append(v)
        p = v
    return lambda s: (at_time(ahead[0], s * ahead[1]) / 100, at_time(side[0], s * side[1]) / 100,
                      (at_time(un, s * turn[1]) - un[0]) * 2 * math.pi / 65536 if un else 0)


# ---------------------------------------------------------------- where every bone is: x forward, y right, z up, metres

PART = {"Hips": 0, "Spine": 2, "Spine1": 3, "Spine2": 4, "Head": 6, "LeftArm": 8, "LeftForearm": 9, "LeftHand": 10,
        "RightArm": 27, "RightForearm": 28, "RightHand": 29, "LeftUpLegs": 45, "LeftLegs": 46, "LeftFoot": 47,
        "RightUpLegs": 49, "RightLegs": 50, "RightFoot": 51}
PARENT = {0: None, 2: 0, 3: 2, 4: 3, 5: 4, 6: 5, 7: 5, 8: 7, 9: 8, 10: 9, 26: 5, 27: 26, 28: 27, 29: 28,
          45: 0, 46: 45, 47: 46, 49: 0, 50: 49, 51: 50}
ORDER = ("Hips Spine RightUpLegs LeftUpLegs RightLegs Spine1 LeftLegs LeftFoot Spine2 RightFoot Head RightArm LeftArm "
         "RightForearm LeftForearm RightHand LeftHand").split()     # the order the mod expects


class Skeleton:
    def __init__(self, data):
        h = Havok(data)
        doll = [o for o, c in h.objects if c == b"hkRagdollInstance"][0]
        bodies = h.link[doll + 8]
        W, P, C, order = {}, {}, {}, []
        for i in range(h.word(doll + 12)):
            b = h.link[bodies + 4 * i]
            name = h.text(b + 0xD0).split("_0_")[1]
            order.append(name)
            k, r = PART[name], h.floats(b + 0x130, 12)
            W[k] = from_axes([r[0:3], r[4:7], r[8:11]])
            P[k] = list(h.floats(b + 0x160, 3))
            C[k] = rot(inv(W[k]), [a - c for a, c in zip(h.floats(b + 0x170, 3), P[k])])
        if order != ORDER:
            raise ValueError("unexpected skeleton")
        W[5], P[5] = W[4], [-.029, 0, 1.47]
        for c, a in ((7, 8), (26, 27)):                           # collar bones are not in this file: point them at the arm
            P[c] = [-.02, P[a][1] * .25, 1.46]
            d = [x - y for x, y in zip(P[a], P[c])]
            n = math.sqrt(sum(v * v for v in d))
            x = [v / n for v in d]
            y = [-1, 0, 0]
            k = sum(p * q for p, q in zip(x, y))
            y = [q - k * p for p, q in zip(x, y)]
            n = math.sqrt(sum(v * v for v in y))
            y = [v / n for v in y]
            W[c] = from_axes([x, y, [x[1] * y[2] - x[2] * y[1], x[2] * y[0] - x[0] * y[2], x[0] * y[1] - x[1] * y[0]]])
        self.W, self.P, self.C = W, P, C
        self.one = [round(v) for v in mul(inv(W[0]), W[0])]

    def local(self, k):
        return mul(inv(self.W[PARENT[k]]), self.W[k])

    def world(self, clip, t):
        """places, turns, and the middles of the 17 body parts"""
        r, h = clip.pose(t)
        stored, W, P = dict(zip(clip.bones, r)), {}, {}
        for b, p in PARENT.items():
            q = stored.get(b, [1, 0, 0, 0])
            if p is None:
                W[b], P[b] = mul(q, self.W[b]), [v / 100 for v in h]
            else:
                W[b] = mul(W[p], mul(self.local(b), q))
                P[b] = [x + y for x, y in zip(P[p], rot(W[p], rot(inv(self.W[p]),
                                                                 [x - y for x, y in zip(self.P[b], self.P[p])])))]
        return P, W, {b: [x + y for x, y in zip(P[b], rot(W[b], self.C[b]))] for b in PART.values()}

    def spine(self, parent, stored, want):
        """bend the three spine bones, a third each, until the chest is turned as wanted"""
        for n, k in enumerate((2, 3, 4)):
            rest = a = mul(parent, mul(self.local(k), stored[k]))
            for j in (2, 3, 4)[n + 1:]:
                rest = mul(rest, mul(self.local(j), stored[j]))
            a = mul(nlerp(self.one, mul(want, inv(rest)), 1 / (3 - n)), a)
            stored[k] = mul(inv(self.local(k)), mul(inv(parent), a))
            parent = a


def collar_frame(P):
    """the point between Sam's collar bones the body hangs from, and how it is turned"""
    unit = lambda v: [k / math.sqrt(sum(q * q for q in v)) for k in v]
    side = unit([a - b for a, b in zip(P[27], P[8])])
    up = [(a + b) / 2 - c for a, b, c in zip(P[27], P[8], P[4])]
    k = sum(a * b for a, b in zip(side, up))
    up = unit([u - k * s for u, s in zip(up, side)])
    return [.7 * a + .3 * b for a, b in zip(P[27], P[8])]


# ---------------------------------------------------------------- the moves

MARK = 0x00C51100                                                 # new number = old number ^ MARK (walks: ^ MARK + 9)
WALK9 = MARK + 9
CARRY_IDLE, CARRY_WALK, BODY_IDLE, BODY_WALK = 0xDAF36BE4, 0xC37ACE31, 0x0600334F, 0xF661CBD3      # Blacklist
IDLE, IDLE_LEGS = 0x0EF2AA8D, 0x07F1EF9E                                                           # Conviction
PUT, PUT_BODY, THROW, THROW_BODY = 0xF234989A, 0x4BDCD239, 0x40E92C19, 0x24EA4E9B                  # Blacklist
PICKUPS = ((0x0B059100, 0xAE3499E3), (0xDE443B6C, 0x17BE5AF7), (0xE44A1445, 0xED665329), (0x402AA35D, 0x358ED5F5),
           (0xC32D23DD, 0x7C09EF51), (0x36898694, 0xAC715056), (0x4201472D, 0x16608354), (0x40DCF89D, 0x00719196))
WALKS = (0x253C9F13, 0x906A6F2F, 0xAA9CD137, 0x790368CC, 0xC8BFA203, 0x3F05D076,                   # 0 -45 45 -90 90 180 degrees
         0xFFEBBA93, 0xB2AEA1DA, 0xEC10B4C2, 0xA04AF7BC)
STEPS = {"prewalk": (0x276F8213, 0x85D7E694, 0xE80F4743, 0xFC5DCC64, 0xA3801FEC, 0xEA568678, 0xAB18E1D4, 0xC52D28AA),
         "start": (0x543F4B0E, 0x09BE4E38, 0x74323517, 0x7785AFAC, 0xFC85E1DD, 0x8F6ED940, 0xC5B2AC6C, 0x73A065D4),
         "stop": (0x418E23F1, 0x0FC0148C, 0x520D5499, 0xA463E825),
         "turn": (0x9F544D8F, 0x805FBF07, 0x8F8D75E2, 0x19194993, 0x81F5EA35, 0xDDA0D7DD, 0x06CA8E37, 0x2F24171C)}
# the order of the moves in uncut_carry.dat after the first nine
LATER = (0xFF2EAB9A, 0xB26BB0D3, 0xECD5A5CB, 0xA08FE6B5, 0x27AA9313, 0x8512F794, 0xE8CA5643, 0xFC98DD64, 0xA3450EEC,
         0xEA939778, 0xABDDF0D4, 0xC5E839AA, 0x54FA5A0E, 0x097B5F38, 0x74F72417, 0x7740BEAC, 0xFC40F0DD, 0x8FABC840,
         0xC577BD6C, 0x736574D4, 0x414B32F1, 0x0F05058C, 0x52C84599, 0xA4A6F925, 0x9F915C8F, 0x809AAE07, 0x8F4864E2,
         0x19DC5893, 0x8130FB35, 0xDD65C6DD, 0x060F9F37, 0x2FE1061C)
UPPER = list(range(2, 45))                                        # spine, neck, head, arms, fingers
STEP_TIMES = {0: (0, .3), 1: (.3, .6), 2: (.6, .9), 3: (.9, 1.2333)}                               # in the carry walk


class Maker:
    def __init__(self, conviction, movebody, skeleton, say):
        self.C, self.M, self.S, self.say, self.done = conviction, movebody, skeleton, say, {}
        self.known = {e[1:3] for x in conviction.values() for e in events(x)[1]}

    def theirs(self, number):
        if number not in self.done:
            self.done[number] = Clip(convert(lzx(*self.M[number])))
        return self.done[number]

    def world(self, clip, t):
        return self.S.world(clip, t)

    def keep_known(self, x):
        """only sounds and marks that Conviction has too"""
        ev = events(x)[1]
        keep = [e for e in ev if e[1:3] in self.known]
        return with_events(x, keep) if len(keep) < len(ev) else x

    # Blacklist's walk with arms, neck and upper spine held still, and hips that do not swing the chest
    def steady_walk(self):
        c = self.theirs(CARRY_WALK)
        b = bytearray(c.x)
        for i, k in enumerate(c.bones):
            if 3 <= k < 45:
                m = enc(average([dec(struct.unpack_from("<I", c.x, c.at + j * c.stride + 4 * i)[0]) for j in range(c.keys - 1)]))
                for j in range(c.keys):
                    struct.pack_into("<I", b, c.at + j * c.stride + 4 * i, m)
        c = Clip(bytes(b))
        length = c.length
        chest = lambda P: [(P[4][a] + P[27][a] + P[8][a]) / 3 * 100 for a in (0, 1)]
        M = [chest(self.world(c, length * i / 60)[0]) for i in range(60)]
        mean = [sum(m[a] for m in M) / 60 for a in (0, 1)]
        for a, keep in ((0, 0.), (1, .15)):
            p = c.hip[a] * 4
            n, rate = struct.unpack_from("<HH", c.x, p + 8)
            v = list(struct.unpack_from("<%df" % n, c.x, p + 12))
            for i in range(n - 1):
                v[i] -= (chest(self.world(c, min(i / rate, length - 1e-4))[0])[a] - mean[a]) * (1 - keep)
            left = (n - 1) - length * rate
            v[n - 1] = v[n - 2] + (v[0] - v[n - 2]) / (1 - left) if left > .01 else v[0]
            struct.pack_into("<%df" % n, b, p + 12, *v)
        return Clip(bytes(b))

    # Conviction's own start, stop or turn with the whole body in the carry pose; only its upper body is used later
    def carry_step(self, x, kind):
        c, walk, idle = Clip(x), self.theirs(CARRY_WALK), self.theirs(CARRY_IDLE)
        w = struct.unpack("<%dI" % (len(x) // 4), x[:len(x) // 4 * 4])
        a = w[fields(x)[10] + 2]
        marks = [(-1 if w[a + 1 + 2 * i] == 0xffffffff else w[a + 1 + 2 * i],
                  struct.unpack("<f", struct.pack("<I", w[a + 2 + 2 * i]))[0]) for i in range(w[a])] if a else []
        S, t0 = [], 0
        for p, e in marks:
            if e > t0 + 1e-3:
                S.append((p, t0, e))
                t0 = e

        def body(t):
            if kind == "prewalk":
                return idle.pose(0)
            i = next((i for i, s in enumerate(S) if t < s[2] - 1e-6), len(S) - 1)
            p, a, e = S[i]
            if p >= 0:
                u = STEP_TIMES[p][0] + (STEP_TIMES[p][1] - STEP_TIMES[p][0]) * min(1, (t - a) / (e - a))
            else:
                later = [s[0] for s in S[i + 1:] if s[0] >= 0]
                u = STEP_TIMES[later[0] if later else 0][0] - min(.25, e - t)
            m = 1
            if kind == "start":
                m = min(1, t / (S[0][2] if S[0][0] < 0 else .2))
            elif kind == "stop":
                u = STEP_TIMES[(marks[0][0] + 1) % 4][0] + t * .6
                m = max(0, 1 - t / .45)
            m = m * m * (3 - 2 * m)
            if m <= 0:
                return idle.pose(0)
            P = walk.pose(u)
            if m >= 1:
                return P
            I = idle.pose(0)
            return [nlerp(p, q, m) for p, q in zip(I[0], P[0])], [p + (q - p) * m for p, q in zip(I[1], P[1])]

        b = bytearray(x)
        for i in range(c.keys):
            struct.pack_into("<%dI" % c.n, b, c.at + i * c.stride, *[enc(q) for q in body(min(i / c.rate, c.length))[0]])
        for o, v in c.hip_keys(lambda t, a: body(min(t, c.length))[1][a]):
            struct.pack_into("<%df" % len(v), b, o, *v)
        return Clip(bytes(b))

    # Conviction's move with another upper body: legs, hips, path, timing and step marks stay as they are
    def merge(self, number, new, upper, keep, fingers):
        c = Clip(self.C[number])
        T = [min(i / c.rate, c.length - 1e-4) if i < c.keys - 1 or c.keys < 2 else c.length - 1e-4 for i in range(c.keys)]
        own = [self.world(c, t)[1] for t in T]
        middle = average([w[0] for w in own])
        change = [k for k in UPPER if k in c.bones]
        b = bytearray(c.x)
        struct.pack_into("<I", b, 8, new)
        for i, t in enumerate(T):
            pose, want = upper(t)
            want = mul(nlerp(self.S.one, mul(own[i][0], inv(middle)), keep), want)
            stored = {k: pose[k] for k in change}
            self.S.spine(own[i][PARENT[2]], stored, want)
            for k in change:
                struct.pack_into("<I", b, c.at + i * c.stride + 4 * c.bones.index(k), enc(stored[k]))
        if c.fsize != fingers.fsize:
            raise ValueError("fingers")
        for i in range(c.fkeys):
            b[c.fat + i * c.fsize:c.fat + (i + 1) * c.fsize] = fingers.fingers()
        return bytes(b)

    # Blacklist's 8 s carry idle on Conviction's hips and legs
    def standing(self):
        c, s = self.theirs(CARRY_IDLE), Clip(self.C[IDLE_LEGS])
        low = [k for k in c.bones if k not in UPPER]
        b = bytearray(c.x)
        struct.pack_into("<I", b, 8, CARRY_IDLE ^ MARK)
        at = lambda t: (t % c.length) / c.length * 2 * s.length % s.length           # two rounds of the shorter idle
        for i in range(c.keys):
            t = i / c.rate % c.length
            q, legs = c.by_bone(t), s.by_bone(at(t))
            for k in low:
                q[k] = legs[k]
            self.S.spine(self.world(s, at(t))[1][PARENT[2]], q, self.world(c, t)[1][4])
            struct.pack_into("<%dI" % c.n, b, c.at + i * c.stride, *[enc(q[k]) for k in c.bones])
        for o, v in c.hip_keys(lambda t, a: s.pose(at(t))[1][a]):
            struct.pack_into("<%df" % len(v), b, o, *v)
        return Clip(bytes(b))

    # a move whose start or end leads into the standing pose; share(t) = how much of the standing pose
    def eased(self, c, share):
        stand, hips = self.stand.pose(0)
        B = dict(zip(self.stand.bones, stand))
        b = bytearray(c.x)
        for i in range(c.keys):
            t = min(i / c.rate, c.length - 1e-4)
            k = share(t)
            if k:
                struct.pack_into("<%dI" % c.n, b, c.at + i * c.stride,
                                 *[enc(nlerp(q, B[j], k)) for j, q in zip(c.bones, c.pose(t)[0])])

        def hip(t, a):
            t = min(t, c.length - 1e-4)
            h = c.pose(t)[1][a]
            return h + (hips[a] - h) * share(t)
        for o, v in c.hip_keys(hip):
            struct.pack_into("<%df" % len(v), b, o, *v)
        return Clip(self.keep_known(bytes(b)))

    # The game only starts a move on demand if it is stored like an idle, and crashes on others:
    # so every single move goes into the 8 s standing file, followed by standing.
    def boxed(self, c, ease):
        I = self.stand
        if c.bones != I.bones or c.length >= 6.5:
            raise ValueError("move does not fit")
        new, last = struct.unpack_from("<I", c.x, 8)[0] ^ MARK, c.length

        def pose(t):
            a, s = c.pose(min(t, last - 1e-4)), I.pose(min(t, I.length - 1e-4))
            k = max(0, min(1, (t - (last - ease)) / ease))
            return [nlerp(p, q, k) if k else p for p, q in zip(a[0], s[0])], [p + (q - p) * k for p, q in zip(a[1], s[1])]
        b = bytearray(I.x)
        struct.pack_into("<I", b, 8, new)
        for i in range(I.keys):
            struct.pack_into("<%dI" % I.n, b, I.at + i * I.stride, *[enc(q) for q in pose(i / I.rate)[0]])
        for o, v in I.hip_keys(lambda t, a: pose(t)[1][a]):
            struct.pack_into("<%df" % len(v), b, o, *v)
        path = tracks(c.x)[1]
        for i, p, kind, _ in blocks(I.x):
            if i == 1:
                n, rate = struct.unpack_from("<HH", I.x, p * 4 + 8)
                v, r = path[kind]

                def value(t):
                    f = max(0, min(t, last - 1e-4)) * r
                    k = int(f)
                    return v[k] + (v[min(k + 1, len(v) - 1)] - v[k]) * (f - k)
                struct.pack_into("<%df" % n, b, p * 4 + 12, *[value(i / rate) for i in range(n)])
        if events(I.x)[1] or 4 * events(I.x)[0] != len(I.x):
            raise ValueError("unexpected end of the idle")
        return new, with_events(bytes(b), events(c.x)[1])

    # the carried body's parts seen from Sam, 15 times a second
    @staticmethod
    def rows(n, part):
        out, last = [], None
        for i in range(n):
            r = []
            for j, (at, q) in enumerate(part(i)):
                if last and sum(a * b for a, b in zip(q, last[j])) < 0:
                    q = [-v for v in q]
                r.append(list(at) + list(q))
            last = [e[3:] for e in r]
            out.append(r)
        return out

    def seen(self, body, old, new, t, tb, d, h, moved):
        """the body's parts at time tb; where Sam's pose was eased, they move along with his shoulders"""
        _, W, Q = self.world(body, tb)
        half = [math.cos(h / 2), 0, 0, math.sin(h / 2)]
        if moved:
            A, wa, _ = self.world(old, t)
            N, wn, _ = self.world(new, t)
            p0, q0, p1, q1 = collar_frame(A), wa[4], collar_frame(N), wn[4]
        for name in ORDER:
            at = [u + v for u, v in zip(turned(h, Q[PART[name]]), d)]
            q = mul(half, W[PART[name]])
            if moved:
                at = [u + v for u, v in zip(p1, rot(q1, rot(inv(q0), [u - v for u, v in zip(at, p0)])))]
                q = mul(q1, mul(inv(q0), q))
            yield at, q

    def put_down(self):
        s, g = self.theirs(PUT), self.theirs(PUT_BODY)
        s = Clip(self.keep_known(s.x))
        path = lambda c: (lambda v, r: lambda t: at_time(v, min(t * r, len(v) - 1)) / 100)(*tracks(c.x)[1][0x3f040003])
        ps, pg = path(s), path(g)

        def part(i):
            t = i / 15 + 1e-4
            _, W, Q = self.world(g, t)
            d = pg(t) - ps(t)
            for n in ORDER:
                q = Q[PART[n]]
                yield [q[0] + d, q[1], q[2]], W[PART[n]]
        return s, self.rows(34, part)

    def throw(self):
        s, g = self.theirs(THROW), self.theirs(THROW_BODY)
        share = lambda t: 1 - smooth(clamp(t / .35))
        new = self.eased(s, share)
        rs, rg = way(s.x), way(g.x)

        def part(i):
            t = i / 15 + 1e-5
            a, b = rs(t), rg(t)
            d = turned(-a[2], [b[0] - a[0], b[1] - a[1], 0])
            return self.seen(g, s, new, t, t, d, b[2] - a[2], share(t))
        return new, self.rows(int((.68 + .15) * 15) + 3, part)

    def pickup(self, sam, body):
        s, g = self.theirs(sam), self.theirs(body)
        length = s.length
        share = lambda t: smooth(clamp((t - (length - .15 - 1.)) / 1.))
        new = self.eased(s, share)
        end = min(length, g.length) - 1e-3
        rs, rg = way(s.x), way(g.x)

        def place(r, t):                                          # seen from where Sam ends up
            x, y, h = r(t)
            X, Y, H = r(end)
            return turned(-H, [x - X, y - Y, 0]), h - H

        def part(i):
            t = min(i / 15 + 1e-5, end)
            (a, ha), (b, hb) = place(rs, t), place(rg, t)
            d = turned(-ha, [b[0] - a[0], b[1] - a[1], 0])
            return self.seen(g, s, new, t, t, d, hb - ha, share(t))
        n = int(end * 15 + 1e-6) + 2
        rows, first, touch = self.rows(n, part), None, None
        for i, r in enumerate(rows):                              # when does the body first move?
            x, y, _ = rs(min(i / 15 + 1e-5, end))
            r = [[p[0] + x, p[1] + y, p[2]] for p in r]
            if first is None:
                first = r
            elif max(math.dist(a, b) for a, b in zip(r, first)) > .06:
                touch = max(.35, (i - 1) / 15)
                break
        if touch is None:
            raise ValueError("the body never moves")
        return new, rows, length, touch

    def collar_path(self, c):
        n, out, last = max(2, round(c.length / (1 / 15)) + 1), [], None
        for i in range(n):
            P, W, _ = self.world(c, min(c.length * i / (n - 1), c.length - 1e-4))
            q = W[4]
            if last and sum(a * b for a, b in zip(q, last)) < 0:
                q = [-v for v in q]
            last = q
            out.append(collar_frame(P) + q)
        return out

    def all(self):
        """({number: animation}, the bytes of uncut_carry.dat)"""
        out, path = {}, {}
        self.say("walking (this is the longest part)")
        steady = self.steady_walk()
        chest = average([self.world(steady, steady.length * i / 40)[1][4] for i in range(40)])
        still = steady.by_bone(0)
        for k in WALKS:
            out[k ^ WALK9] = self.merge(k, k ^ WALK9, lambda t: (still, chest), 1., steady)
            path[k ^ WALK9] = 1
        self.say("setting off, stopping and turning")
        for kind, numbers in STEPS.items():
            for k in numbers:
                h = self.carry_step(self.C[k], kind)
                out[k ^ MARK] = self.merge(k, k ^ MARK, lambda t: (h.by_bone(t), self.world(h, t)[1][4]), 0., steady)
                path[k ^ MARK] = 0
        self.say("standing")
        self.stand = self.standing()
        out[CARRY_IDLE ^ MARK] = self.stand.x
        self.say("putting down and throwing")
        put, put_rows = self.put_down()
        number, x = self.boxed(put, .5)
        out[number] = x
        heave, heave_rows = self.throw()
        number, x = self.boxed(heave, .5)
        # Blacklist's own throw sounds do not exist in Conviction: use the effort sound of the pickups, just before he lets go
        out[number] = with_events(x, [struct.unpack("<4I", struct.pack("<fIII", .5, 0x00080000, 0x003E0011, 6))])
        self.say("picking up")
        pick_rows, picks = [], []
        for sam, body in PICKUPS:
            c, rows, length, touch = self.pickup(sam, body)
            number, x = self.boxed(c, .1)
            out[number] = x
            picks.append((number, len(pick_rows), len(rows), length, float("%.3f" % touch)))
            pick_rows += rows
        for x in out.values():
            check(x)

        self.say("the places of the carried body")
        moves, collar = [], []
        clips = [(CARRY_IDLE ^ MARK, self.stand, 1)] + [(k ^ WALK9, Clip(out[k ^ WALK9]), 1) for k in WALKS[:6]]
        clips += [(CARRY_IDLE, self.theirs(CARRY_IDLE), 1), (CARRY_WALK, self.theirs(CARRY_WALK), 1)]
        clips += [(k, Clip(out[k]), path[k]) for k in LATER]
        for number, c, loop in clips:
            r = self.collar_path(c)
            moves.append((number, len(collar), len(r), c.length, loop))
            collar += r
        a, b = (self.world(self.theirs(k), 0) for k in (BODY_IDLE, BODY_WALK))
        carried = [a[2][PART[n]] + b[2][PART[n]] + a[1][PART[n]] + b[1][PART[n]] for n in ORDER]
        return out, carry_data(carried, moves, picks, collar, put_rows, pick_rows, heave_rows)


def carry_data(carried, moves, picks, collar, put, pick, heave):
    short = lambda v: float("%.4f" % v)
    floats = lambda rows: b"".join(struct.pack("<%df" % len(r), *map(short, r)) for r in rows)
    frames = lambda table: floats([r for f in table for r in f])
    p = struct.pack("<6i", len(moves), len(collar), len(put), len(pick), len(heave), len(picks)) + floats(carried)
    p += b"".join(struct.pack("<IiifI", a, b, c, short(d), e) for a, b, c, d, e in moves)
    p += b"".join(struct.pack("<Iiiff", a, b, c, short(d), short(e)) for a, b, c, d, e in picks)
    p += floats(collar) + frames(put) + frames(pick) + frames(heave)
    return b"UNCARRY\0" + struct.pack("<3I", 1, len(p), zlib.crc32(p)) + p


OURS = ({k ^ WALK9 for k in WALKS} | {k ^ MARK for v in STEPS.values() for k in v}
        | {k ^ MARK for k in (CARRY_IDLE, PUT, THROW)} | {s ^ MARK for s, _ in PICKUPS})


# ---------------------------------------------------------------- install and undo

# the interrogation throws, which install_throws.py adds to the same two files
THROWS = {0x2EFCAE29, 0x6E4244C2, 0x320F68ED, 0x4570BC91, 0x7C3299B7, 0xCF77B914, 0x2EDABA00, 0x6E6450EB, 0xB98C3167, 0x329BB11E}
# the kick and the way back from the human shield, which install_moves.py adds to them
MOVES = {0x23F81C54, 0xF80B1465, 0x08CF5DE8, 0x0DA55882}
OTHERS = THROWS | MOVES


def original(path):
    """(the bundle as it came with the game, whether the present file already has the carry moves, what the other two scripts added)"""
    now = read(path)
    there = read_bundle(now)
    throws = {k: there[k] for k in sorted(OTHERS & set(there))}
    changed = bool(OURS & set(there))
    if not changed:
        return remove_from_bundle(now, OTHERS) if throws else now, False, throws
    if not os.path.isfile(path + BACKUP):
        raise Problem("The carry moves are already in this file, but its original is not beside it:\n  %s\n"
                      "Let Steam or Ubisoft Connect check Conviction's files, then try again." % path)
    old = read(path + BACKUP)
    inside_old = set(read_bundle(old))
    if OURS & inside_old:
        raise Problem("The kept original is not an original: " + path + BACKUP)
    return remove_from_bundle(old, OTHERS) if OTHERS & inside_old else old, True, throws


def find_conviction(where):
    root = game_root(where, BUNDLES[0], "Splinter Cell: Conviction")
    system = inside(root, "src/system")
    if not system or not inside(system, "conviction_game.exe"):
        raise Problem("conviction_game.exe was not found in " + os.path.join(root, "src", "system"))
    paths = [inside(root, b) for b in BUNDLES]
    if None in paths:
        raise Problem("This file is missing in Conviction: " + BUNDLES[paths.index(None)])
    return system, paths


def install(conviction, blacklist):
    system, paths = find_conviction(conviction)
    movebody = inside(game_root(blacklist, MOVEBODY, "Splinter Cell: Blacklist"), MOVEBODY)
    print("Conviction: " + os.path.dirname(os.path.dirname(system)))
    print("Blacklist:  " + os.path.abspath(blacklist))
    source = [original(p) for p in paths]
    bundles = [read_bundle(s) for s, _, _ in source]
    theirs = read_blacklist(read(movebody))
    need = [CARRY_IDLE, CARRY_WALK, BODY_IDLE, BODY_WALK, PUT, PUT_BODY, THROW, THROW_BODY] + [k for p in PICKUPS for k in p]
    if any(k not in theirs for k in need):
        raise Problem("Blacklist's file does not have all the moves. Let Ubisoft Connect or Steam check its files.")
    if any(k not in bundles[0] for k in (IDLE, IDLE_LEGS) + WALKS + sum(STEPS.values(), ())):
        raise Problem("Conviction's file does not have all the moves. Let Steam or Ubisoft Connect check its files.")
    print("Making the moves:")
    maker = Maker(bundles[0], theirs, Skeleton(find_skeleton(system)), lambda s: print("  " + s, flush=True))
    new, data = maker.all()
    if set(new) != OURS:
        raise ValueError("wrong set of moves")
    label = bundles[0][IDLE][12:16]
    new = {k: x[:12] + label + x[16:] for k, x in new.items()}
    result = []
    for (b, _, throws), before in zip(source, bundles):
        more = {**new, **throws}
        r = add_to_bundle(b, more, IDLE)
        after = read_bundle(r)
        if any(after.pop(k) != x for k, x in more.items()) or after != before:
            raise ValueError("the originals would have changed")
        result.append(r)
    print("Writing:")
    off = os.path.join(system, "uncut_carry.dat")
    if os.path.exists(off):                                       # no carrying until everything is in place
        os.remove(off)
    for path, (b, had, _), r in zip(paths, source, result):
        if not had:
            write(path + BACKUP, b)
        write(path, r)
        print("  " + path)
    write(off, data)
    print("  " + off)
    print("Done: %d moves added, all %d originals unchanged." % (len(new), sum(map(len, bundles))))
    if hashlib.sha256(data).hexdigest() != TESTED_DAT:
        print("Note: the result differs a little from the one tested in the game. That can be harmless rounding.\n"
              "If carrying looks wrong, use --undo and report it.")


def undo(conviction):
    system, paths = find_conviction(conviction)
    source = [original(p) for p in paths]                         # stops here if an original is missing
    data = os.path.join(system, "uncut_carry.dat")
    if os.path.exists(data):
        os.remove(data)
    for path, (b, had, throws) in zip(paths, source):
        if had:
            write(path, add_to_bundle(b, throws, IDLE) if throws else b)
        if os.path.exists(path + BACKUP):
            os.remove(path + BACKUP)
    print("Done: the carry moves are gone and Conviction's own files are back." if any(h for _, h, _ in source)
          else "Nothing to do: the carry moves are not installed.")


def ask_undo(what):
    """Started without a terminal there is no --undo, so the script asks."""
    if not (sys.stdin and sys.stdin.isatty()):
        return False
    answer = input("%s are already installed.\nPress Enter to install them again, or type R and press Enter to remove them: " % what)
    return answer.strip().lower() in ("r", "remove")


def start(main):
    """Runs a script, explains problems, and keeps the window open if the script was not given any folders."""
    code = 1
    try:
        for stream in (sys.stdout, sys.stderr):                   # a folder name must never stop the script half way
            stream.reconfigure(errors="replace")
        if sys.version_info < (3, 8):
            raise Problem("This needs Python 3.8 or newer.")
        code = main(sys.argv[1:])
    except Problem as e:
        print("\nProblem: %s" % e, file=sys.stderr)
    except PermissionError as e:
        print("\nProblem: %s\nClose the game and try again. If that does not help, run the script as administrator." % e, file=sys.stderr)
    except OSError as e:
        print("\nProblem: %s" % e, file=sys.stderr)
    except (ValueError, KeyError, IndexError, struct.error, zlib.error) as e:
        print("\nProblem: a game file is not as expected (%s: %s). Nothing was changed.\n"
              "Is one of the games modded or an unusual version?" % (type(e).__name__, e), file=sys.stderr)
    except KeyboardInterrupt:
        print("\nStopped.", file=sys.stderr)
    except Exception:
        traceback.print_exc()
    if len(sys.argv) == 1 and sys.stdin and sys.stdin.isatty():
        try:
            input("\nPress Enter to close this window.")
        except (EOFError, KeyboardInterrupt):
            pass
    sys.exit(code)


def main(args):
    if args in ([], ["--undo"]):
        root = own_conviction()
        if args or (any(OURS & set(read_bundle(read(p))) for p in find_conviction(root)[1]) and ask_undo("The carry moves")):
            undo(root)
        else:
            install(root, search(root, [MOVEBODY], "Splinter Cell: Blacklist"))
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
