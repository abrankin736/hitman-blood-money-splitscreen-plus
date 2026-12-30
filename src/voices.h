// Randomiser, "Voices" and "Lines" (wish of the owner, 30 December).
// Every person has a voice: a list with a recording, or a choice of some, for each of 72 situations (guide: eAudioType, "I know
// that
// face", "he has a gun"). Remarks are looked up in it by situation, in two places: ZHM3Actor::PlaySpeech (PC 0x63B210) and
// PlaySpeechWithFilter (PC 0x636BB0). Conversations and phone calls name their recording and do not come by here, so scenes that
// wait for a line stay as they are. Remarks have no subtitles in the original.
//   Voices  everybody has the voice of somebody else of this mission, the same one for the whole run
//   Lines   whatever is said, it is any line of that voice; a short cry is any of its short cries
enum { SAYS = 72, VOICES = 120 };

static struct Voice {
    u32 def;
    u32 has[SAYS];  // the recording or the choice of some, 0: nothing
    int n;
    char who[60];
} g_voice[VOICES];

static int g_voices;
static LONG g_voicesOf;

static bool Cry(int what) {  // PAIN, DIE, CUTTHROAT, STRANGLE, PUSHED, MOANING, SUFFERING, PUSHSHORT, PAINSEVERE
    return what <= 2 || what == 33 || what == 34 || what == 46 || what == 47 || what == 69 || what == 70;
}

static bool CryShort(int what) { return what <= 1 || what == 34 || what == 69 || what == 70; }  // the others may go on for long

static u32 SaidBy(u32 def, int what) {
    void* list[8] = { (void*)def };  // the function reads only the number of the voice
    return ((ShotOf_t)0x4C2EF0)(list, 0, what);
}

static void VoicesLook() {  // once in every mission: which voices there are
    if (g_voicesOf == g_changes) return;
    g_voicesOf = g_changes, g_voices = 0;
    static u8* all[900];
    const int n = Everybody(all, 900);
    int people = 0;
    for (int k = 0; k < n && g_voices < VOICES; k++) {
        const u32 def = *(u32*)(all[k] + 0x20C);
        if (!def) continue;
        people++;
        int v = 0;
        while (v < g_voices && g_voice[v].def != def) v++;
        if (v < g_voices) continue;
        Voice& o = g_voice[g_voices];
        memset(&o, 0, sizeof o);
        o.def = def;
        for (int s = 0; s < SAYS; s++) o.n += (o.has[s] = SaidBy(def, s)) != 0;
        strncpy_s(o.who, WhoIs(all[k]), _TRUNCATE);
        if (o.n) g_voices++;
    }
    std::sort(g_voice, g_voice + g_voices, [](const Voice& a, const Voice& b) { return a.def < b.def; });
    Log("randomiser: %d voices for %d people", g_voices, people);
    if (!Ini("voicelog", 0)) return;
    for (int v = 0; v < g_voices; v++) {
        char t[SAYS + 1] = "";
        for (int s = 0; s < SAYS; s++) t[s] = g_voice[v].has[s] ? '#' : '.';
        Log("  voice %x of '%s': %d %s", g_voice[v].def, g_voice[v].who, g_voice[v].n, t);
    }
}

static const Voice* VoiceIs(u32 def) {
    for (int v = 0; v < g_voices; v++)
        if (g_voice[v].def == def) return &g_voice[v];
    return 0;
}

// Drawn among the voices that know at least half of what his own can say; if there are fewer than three, among all
static const Voice* VoiceFor(u8* g, const Voice* own) {
    u32 h = 2166136261u ^ RandRun() * 7919;
    for (const char* c = WhoIs(g); *c; c++) h = (h ^ (u8)*c) * 16777619u;
    h ^= h >> 15;
    int fit[VOICES], n = 0;
    for (int pass = 0; pass < 2 && n < 3; pass++) {
        n = 0;
        for (int v = 0; v < g_voices; v++) {
            if (&g_voice[v] == own) continue;
            int both = 0, same = 0;
            for (int s = 0; s < SAYS; s++)
                both += own->has[s] && g_voice[v].has[s], same += own->has[s] && own->has[s] == g_voice[v].has[s];
            if (same * 4 >= own->n) continue;  // another list, but the same speaker
            if (pass || both * 2 >= own->n) fit[n++] = v;
        }
    }
    return n ? &g_voice[fit[h % n]] : own;
}

static u32 __fastcall hSays(u8* list, void* e, int what) {
    const ShotOf_t is = (ShotOf_t)0x4C2EF0;
    const u32 was = is(list, 0, what);
    const bool voices = RandBox(O_RVOICES), lines = RandBox(O_RLINES);
    if (!was || !(voices || lines) || what < 0 || what >= SAYS) return was;  // who is silent here stays silent
    VoicesLook();
    const Voice* const own = VoiceIs(*(u32*)list);
    if (!own) return was;
    u8* const g = list - 0x20C;
    const Voice* v = voices ? VoiceFor(g, own) : own;
    int say = what;
    if (lines && (!Cry(what) || CryShort(what))) {
        int can[SAYS], n = 0;
        for (int s = 0; s < SAYS; s++)
            if (v->has[s] && (Cry(what) ? CryShort(s) : !Cry(s))) can[n++] = s;
        if (n) say = can[rand() % n];
    }
    if (!v->has[say]) v = own, say = what;
    const u32 now = v->has[say];
    static LONG level;
    static int said;
    if (level != g_changes) level = g_changes, said = 0;
    if (said++ < 40)
        Log("randomiser: '%s' speaks like '%s', %d instead of %d (%x, was %x)", WhoIs(g), v->who, say, what, now, was);
    return now ? now : was;
}

static void VoicesTest() {  // test (voicetest=1): every half second somebody says something, and what became of it is noted
    static LONG next;
    static int who, spoke, silent;
    static u8* all[900];
    if (g_frame < next || g_n < 1) return;
    next = g_frame + 30;
    const int n = Everybody(all, 900);
    static const int SAY[] = { 31, 5, 17, 4, 59, 0, 27, 3 };
    for (int k = 0; k < 5 && n; k++) {
        u8* const g = all[who++ % n];
        if (Dead_(g) || !*(u32*)(g + 0x20C)) continue;
        const int what = SAY[who % 8];
        if (!((ShotOf_t)0x4C2EF0)(g + 0x20C, 0, what)) continue;
        const u32 ref = ((u32(__fastcall*)(void*, void*, int, int, bool))0x63B210)(g, 0, what, 0, false);
        (ref ? spoke : silent)++;
    }
    if (!(who / 5 % 10)) Log("voices: %d times somebody spoke, %d times no sound came", spoke, silent);
}

static void VoicesHook() {
    if (!PatchCall(0x63B233, 0x4C2EF0, (void*)hSays) || !PatchCall(0x636BD3, 0x4C2EF0, (void*)hSays))
        Log("randomiser: people speak in another way");
}
