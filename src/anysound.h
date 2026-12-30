// Randomiser, "Every sound" (wish of the owner, 30 December: "gun fire can play voice lines. Voice lines play sounds etc."):
// whatever begins to sound in a mission becomes any other sound of the mission, drawn anew each time. noises.h catches the start.
// Conversations, scenes and doors wait until their sound has ended, whichever it is (guide: ZHM3DialogControl::Command,
// ZCutSequencePlayer), and the game ends a sound when its time is up (+0xD8; guide: m_fTimeLeft). So:
//   without end   becomes another one without end (engines, wind, crowds)
//   2 s and more  (speech, scenes) becomes anything from half as long (8 s are always enough) to twice as long, and has the time
//                 of the right one. A scene of 11 s once became a click, and then nothing was heard
//   short         (shots, steps, hits) becomes anything of up to 3 seconds
// More than half of all recordings are the rustling of clothes, so the kind is drawn first, then the sound.
// Each kind has a box of its own: without it that kind stays as it is and is not drawn either.
// Music never becomes something else and nothing else becomes music (wish of the owner, 30 December). A song that a place plays
// (club, radio, television) becomes another piece of music, if the box "Music" is on; the score of a mission has that box only.
enum {
    ANY_GUNS, ANY_SPEECH, ANY_STEPS, ANY_HITS, ANY_THINGS, ANY_BEASTS, ANY_PLACES, ANY_MENUS, ANY_KINDS, ANY_MUSIC = ANY_KINDS
};

static const struct {
    const char* folder;  // the first that fits
    int kind;
} ANY_OF[] = { { "weapons/firearms", ANY_GUNS },
               { "weapons/shells", ANY_GUNS },
               { "explosions", ANY_GUNS },
               { "dialog/", ANY_SPEECH },
               { "character/intercom", ANY_SPEECH },
               { "animations/", ANY_STEPS },
               { "character/footsteps", ANY_STEPS },
               { "character/clothes", ANY_STEPS },
               { "character/", ANY_HITS },
               { "hitman/", ANY_HITS },
               { "impacts_bullet", ANY_HITS },
               { "action/", ANY_HITS },
               { "animals/", ANY_BEASTS },
               { "ambient/", ANY_PLACES },
               { "cutscenes/", ANY_SPEECH },  // a whole scene in one recording
               { "osd/", ANY_MENUS },
               { "", ANY_THINGS } };  // doors, items, machines, water, what a level has of its own

struct AnySound {
    u32 at;
    float len;  // seconds, -1: without end
    int kind;
};

enum { ANYS = 6000 };

static AnySound g_any[ANYS];
static int g_anys;
static const u8* g_anyOf;
static u32 g_anySize;
static DWORD g_anyEnds[64];  // when the drawn ones that are playing now end
static float g_anyTime;  // the one just drawn has to last as long as this; 0: as long as it does

static int AnyKind(const char* name) {  // without "audio:"
    for (auto& k : ANY_OF)
        if (!_strnicmp(name, k.folder, strlen(k.folder))) return k.kind;
    return ANY_THINGS;
}

// All but five pieces lie in one folder; those are a television, a courtyard and the club on the ship (all missions looked
// through).
static bool AnyMusic(const char* name) {  // without "audio:"
    return !_strnicmp(name, "music/", 6) || strstr(name, "_music") || strstr(name, "vip_club");
}

static bool AnySong(const char* name) {  // what a place plays; all other music is the score
    return AnyMusic(name) && (_strnicmp(name, "music/", 6) || !_strnicmp(name, "music/licensed", 14));
}

// Length of a sound, a set (its longest) or a sequence; 0: not known
static float AnyLen(const u8* data, u32 size, u32 at, int deep) {
    if (!at || at + 0x30 > size || deep > 3) return 0;
    const u8* const o = data + at;
    const u32 type = *(u32*)o;
    if (type == 1) {
        if (o[0x28] & 1) return -1;
        const u32 wave = *(u32*)(o + 0x14);
        if (!wave || wave + 0x1C > size || *(u32*)(data + wave) != 4) return 0;
        return *(float*)(data + wave + 0x18) * max(1, (int)o[0x2A]);
    }
    if (type != 2 && type != 3) return 0;
    const u32 list = *(u32*)(o + 0x14);
    const int n = *(WORD*)(o + 0x18), step = type == 2 ? 4 : 12;
    if (!n || list + n * step > size) return 0;
    float most = 0;
    for (int k = 0; k < n; k++) {
        const u32 child = *(u32*)(data + list + k * step + (type == 2 ? 0 : 8));
        const float one = AnyLen(data, size, child, deep + 1);
        if (one < 0) return type == 2 ? -1.f : 0;
        most = max(most, one + (type == 2 ? 0 : *(int*)(data + list + k * step + 4) * .001f));
    }
    return type == 3 && o[0x1D] > 1 ? 0 : most;
}

static void AnyLook(const u8* data) {  // once for each mission's sound data; the lists stand at its end
    const u32 info = *(u32*)data;
    if (g_anyOf == data && g_anySize == info) return;
    g_anyOf = data, g_anySize = info, g_anys = 0;
    memset(g_anyEnds, 0, sizeof g_anyEnds);
    int endless = 0, of[ANY_KINDS + 1] = {};
    for (int type = 1; type <= 2; type++) {  // single sounds, sets
        const int n = *(int*)(data + info + 12 + 4 * type);
        const u32* const at = (u32*)(data + *(u32*)(data + info + 112 + 4 * type));
        for (int k = 0; k < n && g_anys < ANYS; k++) {
            const char* name = NoiseName(data, at[k]);
            if (strncmp(name, "audio:", 6) || !strncmp(name, "audio:music/m", 13)) continue;
            const float len = AnyLen(data, info, at[k], 0);
            if (len >= 0 ? len < .08f : type != 1) continue;  // too short to be heard, or not known
            const int kind = AnyMusic(name + 6) ? ANY_MUSIC : len < 0 ? ANY_PLACES : AnyKind(name + 6);
            g_any[g_anys++] = { at[k], len, kind };
            endless += len < 0, of[kind]++;
        }
    }
    Log("randomiser: every sound: %d, %d without end; guns %d, speech %d, steps and clothes %d, hits and cries %d, things %d, "
        "animals %d, places %d, menus %d, music %d",
        g_anys, endless, of[0], of[1], of[2], of[3], of[4], of[5], of[6], of[7], of[8]);
}

static u32 AnyStays(const char* name, u32 is, const char* why) {  // test (anylog=1): which ones stay as they are, and why
    static const int log = Ini("anylog", 0);
    static int said;
    if (log && said++ < 3000) Log("randomiser: stays (%s): '%s'", why, name);
    return is;
}

static u32 AnyFor(u8* snd, u32 is) {
    const u8* const o = (*(u8 * (__fastcall***)(void*, void*, u32)) snd)[0x58 / 4](snd, 0, is);
    if (!o) return is;
    const u8* const data = o - is;
    AnyLook(data);
    const char* const name = NoiseName(data, is);
    if (strncmp(name, "audio:", 6)) return AnyStays(name, is, "name");
    const bool music = AnyMusic(name + 6);
    if (music && !AnySong(name + 6)) return AnyStays(name, is, "score");
    const float len = AnyLen(data, g_anySize, is, 0);
    if (!len) return AnyStays(name, is, "length");
    if (music ? !OptNum(O_RMUSIC) : !Opt(O_RSGUNS + (len < 0 ? ANY_PLACES : AnyKind(name + 6)))) return AnyStays(name, is, "box");
    // The game has room for 512 sounds (0x4C789E). With 11 here most of what was heard in a full casino stayed as it was, speech
    // too (report 266, run as4: 442 of 649).
    const DWORD now = GetTickCount();
    int place = -1, busy = 0;
    for (int k = 0; k < 64; k++)
        if ((int)(g_anyEnds[k] - now) > 0)
            busy++;
        else
            place = k;
    const bool brief = len > 0 && len < 2;
    if (brief && busy > 56) return AnyStays(name, is, "busy");
    static int can[ANYS];
    int of[ANY_KINDS + 1], sum = 0;
    float least = min(len * .5f, 8.0f);
    auto fits = [&](const AnySound& a) {
        return a.at != is && music == (a.kind == ANY_MUSIC) &&
               (len < 0 ? a.len < 0
                : brief ? a.len > 0 && a.len <= 3
                        : a.len >= least && a.len <= len * 2);
    };
    for (;; least = .25f) {
        memset(of, 0, sizeof of);
        for (int k = 0; k < g_anys; k++)
            if (fits(g_any[k])) of[g_any[k].kind]++;
        for (int k = 0; k <= ANY_KINDS; k++) {
            if (k != ANY_MUSIC && !Opt(O_RSGUNS + k)) of[k] = 0;
            if (of[k]) sum += k == ANY_SPEECH ? 3 : 1;
        }
        if (sum || len < 2 || least == .25f) break;  // nothing as long as that: shorter ones too
    }
    if (!sum) return AnyStays(name, is, "nothing fits");
    u32 h = (is * 2654435761u) ^ RandRun() * 7919;  // the same all mission long
    h ^= h >> 15, h *= 2246822519u, h ^= h >> 13;
    if (!OptNum(O_RSSAME)) h = rand() * 32768u + rand();
    int kind = 0;
    for (int left = h % sum;; kind++)
        if (of[kind] && (left -= kind == ANY_SPEECH ? 3 : 1) < 0) break;
    int n = 0;
    for (int k = 0; k < g_anys; k++)
        if (g_any[k].kind == kind && fits(g_any[k])) can[n++] = k;
    const AnySound& a = g_any[can[h / sum % n]];
    if (len >= 2) g_anyTime = len;
    if (len > 0 && place >= 0) g_anyEnds[place] = now + (DWORD)((brief ? a.len : len) * 1000);
    static LONG level;
    static int said;
    if (level != g_changes) level = g_changes, said = 0;
    if (said++ < 60 || g_bot)
        Log("randomiser: '%s' (%.1f s) becomes '%s' (%.1f s)", name + 6, len, NoiseName(data, a.at) + 6, a.len);
    return a.at;
}

static u32 AnyTry(u8* snd, u32 is) {
    static int faults;
    if (faults > 2) return is;
    __try {
        return AnyFor(snd, is);
    } __except (1) { Log("randomiser: every sound failed"), faults++; }
    return is;
}

// test (anylog=1): how long the ones with a time of their own really last; a conversation goes on when they end
static struct {
    u32 key;
    DWORD from;
    float time;
} g_anyWatch[40];

static void AnyWatch(u8* s, float time) {
    static const int log = Ini("anylog", 0);
    if (!log) return;
    for (auto& w : g_anyWatch)
        if (!w.key) {
            w = { *(u32*)(s + 0x7C), GetTickCount(), time };
            return;
        }
}

static void AnyFrame() {
    for (auto& w : g_anyWatch)
        if (w.key) {
            u8* const refs = *(u8**)(*(u8**)0x81F820 + 0xB8);
            if (((u8 * (__fastcall*)(void*, void*, u32))0x45B1C0)(refs, 0, w.key)) continue;
            Log("randomiser: a sound of %.1f s was over after %.1f s", w.time, (GetTickCount() - w.from) * .001f);
            w.key = 0;
        }
}
