// Adds "noise = noise * c223.x" to the game's shadow shaders. They sample the shadow map at
// 8 offsets rotated by a noise texture, so scaling the noise scales the blur.
#include <vector>
#include <cstring>
#include <cstdint>
#include <string>
typedef std::vector<uint32_t> Code;
static const uint32_t SOFT_REG = 223;
static uint32_t opLen(uint32_t t) { return (t & 0xFFFF) == 0xFFFE ? (t >> 16) & 0x7FFF : (t >> 24) & 0xF; }
static uint32_t regType(uint32_t t) { return ((t >> 28) & 7) | ((t >> 8) & 0x18); }
static uint32_t regNum(uint32_t t) { return t & 0x7FF; }

// register of a named sampler in the shader's constant table, or -1
static int samplerNamed(const Code &c, const char *name) {
    for (size_t i = 1; i < c.size() && (c[i] & 0xFFFF) == 0xFFFE; i += opLen(c[i]) + 1) {
        if (i + 1 >= c.size() || c[i + 1] != 0x42415443) continue;
        const char *t = (const char *)&c[i + 2];
        size_t size = (opLen(c[i]) - 1) * 4;
        if (i + 1 + opLen(c[i]) > c.size() || size < 28) return -1;
        uint32_t n, at; memcpy(&n, t + 12, 4); memcpy(&at, t + 16, 4);
        for (uint32_t k = 0; k < n && at + 20 * (k + 1) <= size; k++) {
            uint32_t nm; uint16_t set, reg;
            memcpy(&nm, t + at + 20 * k, 4); memcpy(&set, t + at + 20 * k + 4, 2); memcpy(&reg, t + at + 20 * k + 6, 2);
            if (set == 3 && nm < size && !strncmp(t + nm, name, size - nm)) return reg;
        }
    }
    return -1;
}
static bool isShadowShader(const Code &c) { return samplerNamed(c, "sLightDepth") >= 0; }

static bool soften(const Code &in, Code &out) {
    int noise = samplerNamed(in, "sNoise");
    if (in.empty() || in[0] != 0xFFFF0300 || noise < 0 || !isShadowShader(in)) return false;
    out.clear(); out.push_back(in[0]);
    int temp = -1, added = 0; uint32_t done = 0;
    for (size_t i = 1; i < in.size(); ) {
        if (in[i] == 0x0000FFFF) { out.push_back(in[i]); return added > 0; }
        uint32_t op = in[i] & 0xFFFF, len = opLen(in[i]);
        if (i + len >= in.size()) return false;
        out.insert(out.end(), in.begin() + i, in.begin() + i + len + 1);
        if (op != 0xFFFE && op != 0x51)
            for (uint32_t k = 1; k <= len; k++)
                if (regType(in[i + k]) == 2 && regNum(in[i + k]) == SOFT_REG) return false;   // in use
        if (op == 0x42 && len == 3 && regType(in[i + 3]) == 10 && (int)regNum(in[i + 3]) == noise) {
            temp = regNum(in[i + 1]); done = 0;
        } else if (op == 4 && len == 4 && temp >= 0 && done != 15 && regType(in[i + 2]) == 0 && (int)regNum(in[i + 2]) == temp
                   && regType(in[i + 3]) == 2 && regType(in[i + 4]) == 2) {
            uint32_t dst = in[i + 1], r = regNum(dst);
            out.push_back(0x03000005); out.push_back(dst);
            out.push_back(0x80E40000 | r); out.push_back(0xA0000000 | SOFT_REG);
            done |= (dst >> 16) & 15; added++;
        }
        i += len + 1;
    }
    return false;
}
