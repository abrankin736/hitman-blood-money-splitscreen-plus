// Test orders: kill, restart, give.

// ---- test orders (ini: kill=seconds after the others appear, victim=player, restart=seconds) ----
// every player but the third gets something else in his box (display only)
static void TestArm() {
    static bool done;
    if (done || !Ini("arm", 0) || g_n < 2 || GetTickCount() - g_botStart < 2000) return;
    done = true;
    static const int T[] = { 0, 2, 5, 0, 7 };
    for (int i = 1; i <= g_n; i++)
        if (T[i]) {
            int was = SwitchTo(i);
            u8* o = Osd();
            ((void(__fastcall*)(void*, void*, int))0x660470)(o, 0, T[i]);
            ((void(__fastcall*)(void*, void*, int, int))0x6605A0)(o, 0, i * 3, i * 11);
            SwitchTo(was);
        }
    Log("test: weapon boxes filled");
}

// give=1 (2: sniper rifles, 3: things to throw): say what every player carries, then give each a different gun that this level
// has, as the item his holster button takes out (guide: CInventory::GiveItem)
static void* Carried(int i, int type) { return ((void*(__fastcall*)(void*, void*, int))0x6177A0)(P[i].geom + 0xB40, 0, type); }

static void TestGive() {
    // again after every start of the map
    static LONG level = -1;
    static DWORD here;
    if (level == g_changes || !Ini("give", 0)) return;
    if (g_n < 1 || g_n < g_want) {
        here = 0;
        return;
    }
    if (!here) here = GetTickCount();
    if (GetTickCount() - here < 2000) return;
    level = g_changes;
    static const int GUNS[] = { 29, 30, 31, 4, 12, 33, 27, 11, 10, 24, 25, 26, 34, 35, 36, 19, 13, 2 },
                     BLADES[] = { 43, 42, 41, 40, 188, 200, 201 };
    const bool blades = Ini("give", 0) == 3;
    const int* list = blades ? BLADES : GUNS;
    const int many = blades ? 7 : 18;
    bool used[400] = {};
    typedef const char*(__cdecl * Name_t)(int);
    Name_t Name = (Name_t)0x648CA0;
    for (int i = 1; i <= g_n; i++) {
        int was = SwitchTo(i);
        char b[400] = "";
        for (int t = 1; t < 100; t++)
            if (Carried(i, t)) {
                strcat_s(b, " ");
                strcat_s(b, Name(t));
            }
        Log("player %d carries:%s", i, b);
        void* inv = ((void*(__fastcall*)(void*, void*, void*))(*(u32**)P[i].geom)[0x100 / 4])(P[i].geom, 0, (void*)0x78945C);
        int got = 0;
        if (int t = Ini(i == 1 ? "gun" : i == 2 ? "gun2" : i == 3 ? "gun3" : "gun4", 0))
            if (inv) {
                used[t] = true;
                ((void(__fastcall*)(void*, void*, const char*))0x5C4830)(inv, 0, Name(t));
                if (Carried(i, t)) got = t;
            }
        if (inv && !got)
            for (int k = 0, t; k < many; k++)
                if (t = list[k], !used[t] && (Ini("give", 0) >= 2 || (t != 4 && (t < 29 || t > 31)))) {
                    used[t] = true;
                    ((void(__fastcall*)(void*, void*, const char*))0x5C4830)(inv, 0, Name(t));
                    if (Carried(i, t)) {
                        got = t;
                        break;
                    }
                }
        u8* menu = *(u8**)(Gui() + 0x5C);
        if (got && menu) *(int*)(menu + 0x194) = got;
        Log("test: player %d gets %s", i, got ? Name(got) : "nothing");
        SwitchTo(was);
    }
}

static void TestOrders() {
    // 0 Rookie to 3 Professional
    static int diff = Ini("diff", -1);
    if (diff >= 0 && GameData()) {
        int& d = *(int*)(GameData() + 0x6664);
        if (d != diff) {
            Log("test: difficulty %d instead of %d", diff, d);
            d = diff;
        }
    }
    static int kill = Ini("kill", 0), victim = Ini("victim", 2), restart = Ini("restart", 0), times = Ini("restarts", 1);
    if (g_n < 2 || (!kill && !restart)) return;
    int s = (int)(GetTickCount() - g_botStart) / 1000;
    if (kill && s >= kill && victim <= g_n) {
        kill = 0;
        u8* v = P[victim].geom;
        Log("test: player %d is told to die", victim);
        (*(Command_t**)v)[0x164 / 4](v, 0, *(unsigned short*)(v + 0xF80), 0);
    }
    if (restart && times && s >= restart) {
        times--;
        u8* en = *(u8**)(*(u8**)0x81F820 + 0xB8);
        u8* sc = *(u8**)(en + 0x24);
        Log("test: level restarts ('%.60s')", (char*)sc + 2);
        *(int*)(en + 0xB8) = 2;
        sc[0] = 1;
    }
}
