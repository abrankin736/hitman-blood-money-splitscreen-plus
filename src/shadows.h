// Shadow lists of several 47s.

// Shadow passes (0x4B4110) draw a body's attached parts once per shadow on the body, trusting that the parts already hold the
// same shadow list.
// With a second 47 that list can be a frame behind, so refresh it here, with the game's own copy function (0x473A40).
typedef void(__stdcall* Passes_t)(void*, u32, int*, void*, void*, void*, int, void*);
static int g_synced;

static void SyncShadows(int* list) {
    for (int i = 1; i <= list[0]; i++) {
        u8* e = (u8*)list[i];
        if (!e || !*(int*)(e + 0x14)) continue;

        struct {
            u32 n;

            struct {
                u8* base;
                u32 x;
            } it[40];
        } out;

        out.n = 0;
        typedef void(__fastcall * Enum_t)(void*, void*, void*);
        (*(Enum_t**)e)[0x40 / 4](e, 0, &out);
        for (u32 k = 0; k < out.n && k < 32; k++) {
            u32 id = *(unsigned short*)(out.it[k].base + 0x58);
            u8* part = id ? *(u8**)(g_draw + 0x7F70 + id * 4) : 0;
            if (part && *(int*)(part + 0x14) < *(int*)(e + 0x14)) {
                if (g_synced++ < 5)
                    Log("shadow list refreshed on an attached part: %d -> %d", *(int*)(part + 0x14), *(int*)(e + 0x14));
                ((void(__fastcall*)(void*, void*, void*))0x473A40)(part, 0, e);
            }
        }
    }
}

static void __stdcall hPasses(void* a, u32 n, int* list, void* d, void* e, void* f, int g, void* h) {
    if (n && g_draw) SyncShadows(list);
    ((Passes_t)0x4B4110)(a, n, list, d, e, f, g, h);
}
