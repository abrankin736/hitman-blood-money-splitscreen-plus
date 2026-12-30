// Randomiser, "Other sounds" (reports 209 and 214): steps, cries of pain, hits, doors, things, animals.
// Every sound of the game begins in ZDllSound::AddSound (PC 0x4C51C0) with its place in the mission's sound data. Each record
// there
// has a name with a folder ("audio:hitman/pain/..."), so it is known what it is: only the folders below take part. Speech,
// music, movements, scenes, the display and whatever a level plays by itself or without end stay as they are.
//   Same kind   a cry becomes another cry, a step another step
//   Anything    any of them becomes any other
// The same change for the whole run. Guards hear events, not sounds, so nothing changes for them.
enum { NOISES = 1500 };

static const struct {
    const char* folder;
    int kind;
} NOISE[] = { { "hitman/", 1 },
              { "character/expressions/", 1 },
              { "character/generic", 1 },
              { "character/happymale", 1 },
              { "character/vomit", 1 },
              { "character/push/", 2 },
              { "character/punch/", 2 },
              { "impacts_bullet/", 2 },
              { "action/drop", 2 },
              { "action/crashes", 2 },
              { "action/ragdoll_collision", 2 },
              { "weapons/baseballbat", 2 },
              { "weapons/pickaxe", 2 },
              { "weapons/fireestinguisher", 2 },
              { "character/footsteps/", 3 },
              { "character/clothes_short", 3 },
              { "doors/", 4 },
              { "items/", 4 },
              { "weapons/common/", 4 },
              { "machines/elevator", 4 },
              { "animals/", 5 },
              { "water/water_splash", 5 } };

static struct {
    u32 at;
    int kind;
} g_noise[NOISES];

static int g_noises;
static const u8* g_noisesOf;
static u32 g_noisesSize;

static const char* NoiseName(const u8* data, u32 at) { return (const char*)data + *(u32*)(data + at + 8); }

static bool NoiseEndless(const u8* data, u32 at) {  // guide: audiotype_sound.h, audiotype_set.h, audiotypelist.h
    const u8* o = data + at;
    if (*(u32*)o == 1) return o[0x28] & 1;
    const int n = *(WORD*)(o + 0x18);
    for (int k = 0; k < n; k++) {
        const u8* child = data + *(u32*)(data + *(u32*)(o + 0x14) + 4 * k);
        if (*(u32*)child != 1 || child[0x28] & 1) return true;
    }
    return !n;
}

static void NoisesLook(const u8* data) {  // once for each mission's sound data
    const u32 info = *(u32*)data;
    if (g_noisesOf == data && g_noisesSize == info) return;
    g_noisesOf = data, g_noisesSize = info, g_noises = 0;
    int of[6] = {};
    for (int type = 1; type <= 2; type++) {  // single sounds, sets
        const int n = *(int*)(data + info + 12 + 4 * type);
        const u32* const at = (u32*)(data + *(u32*)(data + info + 112 + 4 * type));
        for (int k = 0; k < n && g_noises < NOISES; k++) {
            const char* name = NoiseName(data, at[k]);
            if (strncmp(name, "audio:", 6)) continue;
            for (auto& f : NOISE)
                if (!_strnicmp(name + 6, f.folder, strlen(f.folder))) {
                    if (!NoiseEndless(data, at[k])) g_noise[g_noises++] = { at[k], f.kind }, of[f.kind]++;
                    break;
                }
        }
    }
    Log("randomiser: %d other sounds: %d cries, %d hits, %d steps, %d of doors and things, %d of animals and water", g_noises,
        of[1], of[2], of[3], of[4], of[5]);
}

typedef void*(__fastcall* AddSound_t)(u8*, void*, u32, void*, float*, float*);
static AddSound_t oAddSound;

static u32 NoiseFor(u8* snd, u32 is) {
    const u8* const o = (*(u8 * (__fastcall***)(void*, void*, u32)) snd)[0x58 / 4](snd, 0, is);
    if (!o) return is;
    NoisesLook(o - is);
    int own = 0;
    for (int k = 0; k < g_noises && !own; k++)
        if (g_noise[k].at == is) own = g_noise[k].kind;
    if (!own) return is;
    static int can[NOISES];
    int n = 0;
    // a set (several steps that take turns) becomes another set, or one and the same step would be heard over and over
    const u32 type = *(u32*)o;
    for (int pass = 0; pass < 2 && !n; pass++)
        for (int k = 0; k < g_noises; k++)
            if (g_noise[k].at != is && (OptNum(O_RNOISE) == 2 || g_noise[k].kind == own) &&
                (pass || *(u32*)(g_noisesOf + g_noise[k].at) == type))
                can[n++] = k;
    if (!n) return is;
    u32 h = (is * 2654435761u) ^ RandRun() * 7919;
    h ^= h >> 15, h *= 2246822519u, h ^= h >> 13;
    const u32 to = g_noise[can[h % n]].at;
    static LONG level;
    static int said;
    if (level != g_changes) level = g_changes, said = 0;
    if (said++ < 40) Log("randomiser: the sound '%s' becomes '%s'", NoiseName(g_noisesOf, is) + 6, NoiseName(g_noisesOf, to) + 6);
    return to;
}

static u32 NoiseTry(u8* snd, u32 is) {
    static int faults;
    if (faults > 2) return is;
    __try {
        return NoiseFor(snd, is);
    } __except (1) { Log("randomiser: the other sounds failed"), faults++; }
    return is;
}

#include "anysound.h"

static void* __fastcall hAddSound(u8* snd, void* e, u32 is, void* parent, float* turned, float* at) {
    g_anyTime = 0;
    static const int test = Ini("anytest", 0);  // test: in any mission, not only in a run
    static const int log = Ini("anylog", 0);
    LARGE_INTEGER t0, t1, t2, hz;
    if (log) QueryPerformanceCounter(&t0);
    if (is && g_mission && (test || RandBox(O_RSALL)))
        is = AnyTry(snd, is);
    else if (is && g_mission && RandBox(O_RNOISE))
        is = NoiseTry(snd, is);
    const float time = g_anyTime;
    if (log) QueryPerformanceCounter(&t1);
    u8* const s = (u8*)oAddSound(snd, 0, is, parent, turned, at);
    if (log) {  // test: what the drawing and the start cost
        QueryPerformanceCounter(&t2), QueryPerformanceFrequency(&hz);
        static double draw, start, worst;
        static int n;
        const double a = (t1.QuadPart - t0.QuadPart) * 1e3 / hz.QuadPart, b = (t2.QuadPart - t1.QuadPart) * 1e3 / hz.QuadPart;
        draw += a, start += b, worst = max(worst, b);
        if (++n % 100 == 0) {
            Log("sounds: 100 starts: drawing %.2f ms, starting %.2f ms, the longest %.2f ms", draw, start, worst);
            draw = start = worst = 0;
        }
    }
    if (s && time > 0) *(float*)(s + 0xD8) = time, AnyWatch(s, time);
    return s;
}

static void NoisesHook() {
    static const u8 add[] = { 0x53, 0x8B, 0x5C, 0x24, 0x08 };
    if (!Detour(0x4C51C0, add, 5, (void*)hAddSound, (void**)&oAddSound)) Log("randomiser: sounds begin in another way");
}
