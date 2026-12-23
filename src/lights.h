// Lights on walls and furniture. PC 0x47FF10 collects the lights that reach an object: the first 12 switched-on ones of the object's list (base +0x54, low 24 bits; manager *(*(0x81F820)+0xB8)+0x52C4, table entry 2 gives the list), the rest is dropped.
// lightlog=1: says once a second how full these lists are, and for the first objects at the limit which lights were taken and which left out.
typedef u32(__cdecl* Lights_t)(void*, u8*, u8*);
static u32 __cdecl hLights(void* out, u8* base, u8* extra) {
    u32 n = ((Lights_t)0x47FF10)(out, base, extra); static int log = Ini("lightlog", 0); if (!log) return n; static DWORD told; static int asked, most, full, said; asked++; if ((int)n > most) most = n; if (n >= 12) full++; DWORD now = GetTickCount();
    if (n >= 12 && said < 12) { static u8* seen[12]; bool old = false; for (int k = 0; k < said; k++) old |= seen[k] == base; if (!old) { seen[said++] = base; u32 id = *(u32*)(base + 0x54) & 0xFFFFFF, c = 0; void* m = *(void**)(*(u8**)(*(u8**)0x81F820 + 0xB8) + 0x52C4); u8** l = m && id ? (*(u8**(__fastcall***)(void*, void*, u32*, u32))m)[2](m, 0, &c, id) : 0;
        char b[1500] = ""; int on = 0; for (u32 k = 0; l && k < c && k < 60 && strlen(b) < 1350; k++) { u8* q = l[k]; if (*(u32*)(q + 0x3C) & 0x2400) continue; on++; const char* w = *(const char**)(q + 0x6C); sprintf_s(b + strlen(b), sizeof b - strlen(b), "%s%s", on == 13 ? " || LEFT OUT: " : " ", w && Readable((void*)w, 4) ? w : "-"); } const char* w = *(const char**)(base + 0x6C); Log("lights: '%s' is at the limit in view %d, list of %lu:%s", w && Readable((void*)w, 4) ? w : "-", g_side, c, b); } }
    if (now - told > 1000) { told = now; Log("lights: asked %d times, most %d, at the limit %d times", asked, most, full); asked = most = full = 0; } return n;
}
static void LightsHook() { if (!PatchCall(0x4B88E8, 0x47FF10, hLights) || !PatchCall(0x4B1FC8, 0x47FF10, hLights)) Log("light list code differs"); }
