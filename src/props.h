// The settings of the game's classes by name: where they sit and which bit they are.
struct Prop { u32 off, mask; char type; std::string name; };
static std::map<std::string, std::vector<Prop>> w_props;     // class name -> its settings
static u32 w_super = 0; static volatile bool w_ready = false;
static u32 nameIndex(const char *n) { std::string l = lower(n); for (u32 i = 1; i < 0x40000; i++) { u32 e = rd32(nameBase + i * 4); if (e && tolower(rd8(e + 8)) == l[0] && lower(rdstr(e + 8)) == l) return i; } return 0; }
static bool w_load() {
    static const struct { const char *cls; char t; } T[] = {{"BoolProperty", 'b'}, {"FloatProperty", 'f'}, {"IntProperty", 'i'}, {"ByteProperty", 'c'}, {"ObjectProperty", 'o'}, {"NameProperty", 'n'}, {"ArrayProperty", 'a'}, {"StructProperty", 's'}};
    int total = 0;
    for (auto &t : T) {
        u32 ix = nameIndex(t.cls), cls = 0; if (!ix) continue;
        for (u32 a : scanValue(ix)) if (className(a - 0x20) == "Class" || (rd32(a + 4) && nameOf(rd32(rd32(a + 4) + 0x20)) == "Class")) { cls = a - 0x20; break; }
        if (!cls) continue;
        std::map<u32, u32> next; std::set<u32> all;
        for (u32 a : scanValue(cls)) { u32 p = a - 0x24, o = rd32(p + 0x18); if (nameOf(rd32(p + 0x20)).empty() || !o || nameOf(rd32(o + 0x20)).empty()) continue; all.insert(p); next[p] = rd32(p + 0x2C); }
        std::set<u32> pointed; auto same = [&](u32 p, u32 q) { return all.count(q) && rd32(p + 0x18) == rd32(q + 0x18) && rd16(p + 0x3E) == rd16(q + 0x3E); };
        if (t.t == 'b') for (u32 p : all) if (same(p, next[p])) pointed.insert(next[p]);
        auto put = [&](u32 p, u32 mask) { w_props[nameOf(rd32(rd32(p + 0x18) + 0x20))].push_back({(u32)rd16(p + 0x3E), mask, t.t, nameOf(rd32(p + 0x20))}); total++; };
        for (u32 p : all) { if (t.t != 'b') { put(p, 0); continue; } if (pointed.count(p)) continue; u32 q = p; for (int bit = 0; bit < 32; bit++) { put(q, 1u << bit); if (!same(q, next[q])) break; q = next[q]; } }
    }
    note("watch: %d settings in %u classes", total, (u32)w_props.size()); return total > 0;
}
static std::vector<std::string> w_chain(u32 obj) {            // class, parent class, ...
    u32 c = rd32(obj + 0x24); std::vector<std::string> r;
    if (!w_super && obj == sam) for (u32 o = 0x28; o < 0x200 && !w_super; o += 4) { u32 x = c; for (int i = 0; i < 10 && x; i++) { x = peek(x + o); if (x < 0x10000 || (x & 3)) break; if (nameOf(peek(x + 0x20)) == "Actor") { w_super = o; break; } } }
    for (int i = 0; i < 12 && c; i++) { std::string n = nameOf(peek(c + 0x20)); if (n.empty()) break; r.push_back(n); c = w_super ? peek(c + w_super) : 0; }
    return r;
}
static u32 w_object(u32 o, const char *name) { for (auto &k : w_chain(o)) for (auto &p : w_props[k]) if (p.type == 'o' && lower(p.name) == lower(name)) return peek(o + p.off); return 0; }
