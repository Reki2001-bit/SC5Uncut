// Where Sam's shoulders and every part of the body are during each carry move. Made on the player's own PC from their two games
// (tools/install_carry.py -> uncut_carry.dat), because it is derived from the games' animations. Without the file there is no carrying.
struct CarriedPart { const char *name; float at[2][3], turn[2][4]; };
struct CarryMove { u32 id; int first, n; float length; u32 loop; };
struct CarryPickup { u32 id; int first, n; float length, touch; };
static CarriedPart CARRIED[17] = {{"Hips"}, {"Spine"}, {"RightUpLegs"}, {"LeftUpLegs"}, {"RightLegs"}, {"Spine1"}, {"LeftLegs"}, {"LeftFoot"}, {"Spine2"},
    {"RightFoot"}, {"Head"}, {"RightArm"}, {"LeftArm"}, {"RightForearm"}, {"LeftForearm"}, {"RightHand"}, {"LeftHand"}};
static CarryPickup PICKUPS[8]; static const char *const PICK_NAME[8] = {"up1", "up3", "up5", "up7", "dn1", "dn3", "dn5", "dn7"};
// moves: 0 = standing, 1 to 6 = walking in the order of WALK_WAY, 7 and 8 = the two poses CARRIED belongs to, then all others
static std::vector<CarryMove> MOVES; static int PUT_N = 0, HEAVE_N = 0;
static const float (*COLLAR)[7] = NULL, (*PUT)[17][7] = NULL, (*PICK)[17][7] = NULL, (*HEAVE)[17][7] = NULL;
static std::vector<unsigned char> carryFile; static bool carryData = false;
static u32 checksum(const unsigned char *p, size_t n) { u32 c = ~0u; while (n--) { c ^= *p++; for (int i = 0; i < 8; i++) c = c >> 1 ^ (c & 1 ? 0xEDB88320 : 0); } return ~c; }
// "" = loaded, else what is wrong
static std::string loadCarry(const std::string &path) {
    carryData = false; FILE *f = fopen(path.c_str(), "rb"); if (!f) return "is not there";
    std::vector<unsigned char> b(4 << 20); b.resize(fread(b.data(), 1, b.size(), f)); fclose(f);
    u32 h[5]; if (b.size() < 44 || memcmp(b.data(), "UNCARRY", 8)) return "is not a carry file";
    memcpy(h, b.data() + 8, 12); if (h[0] != 1) return "belongs to another version of the mod";
    if (h[1] != b.size() - 20 || h[2] != checksum(b.data() + 20, h[1])) return "is damaged";
    int n[6]; memcpy(n, b.data() + 20, 24); size_t at = 44; for (int x : n) if (x < 2 || x > 100000) return "is damaged";      // moves, shoulder places, put-down, pickups, throw, kinds of pickup
    if (n[0] < 9 || n[5] != 8 || at + 17 * 56 + n[0] * sizeof(CarryMove) + 8 * sizeof(CarryPickup) + n[1] * 28ull + (n[2] + n[3] + n[4]) * 476ull != b.size()) return "is damaged";
    carryFile.swap(b); auto take = [&](void *to, size_t k) { memcpy(to, carryFile.data() + at, k); at += k; };
    for (auto &k : CARRIED) { take(k.at, 24); take(k.turn, 32); }
    MOVES.resize(n[0]); take(MOVES.data(), n[0] * sizeof(CarryMove)); take(PICKUPS, sizeof PICKUPS);
    for (auto &m : MOVES) if (m.n < 2 || m.first < 0 || m.first + m.n > n[1] || !(m.length > 0)) return "is damaged";
    for (auto &k : PICKUPS) if (k.n < 2 || k.first < 0 || k.first + k.n > n[3] || !(k.length > 0) || !(k.touch > 0)) return "is damaged";
    auto part = [&](size_t k) { const unsigned char *p = carryFile.data() + at; at += k; return p; };
    COLLAR = (const float (*)[7])part(n[1] * 28); PUT = (const float (*)[17][7])part(n[2] * 476); PICK = (const float (*)[17][7])part(n[3] * 476); HEAVE = (const float (*)[17][7])part(n[4] * 476);
    PUT_N = n[2]; HEAVE_N = n[4]; carryData = true; return "";
}
