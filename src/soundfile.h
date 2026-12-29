// The game's big sound file (pc_eng.str, other languages other letters): where in it a sound lies, by its name. Read only.
static bool FileAt(HANDLE h, u64 at, void* to, DWORD n) {
    DWORD got = 0;
    return at + n < 0x7FFFFFFF && SetFilePointer(h, (LONG)at, 0, FILE_BEGIN) != INVALID_SET_FILE_POINTER &&
           ReadFile(h, to, n, &got, 0) && got == n;
}

struct SoundAt {
    const char* name;  // without its folder
    DWORD at, len;
};

// Plain sound with 44.1 kHz and two channels only. The table: 72 bytes a sound (NOTES, pc_eng.str). Gives how many were found.
static int SoundsFind(HANDLE h, SoundAt* s, int n) {
    struct Row {
        u64 id, at, size, head;
        u32 headSize, a;
        u64 nameLen, name;
        u32 mouth, run;  // both: movements of the mouth lie between the sound
        u64 b;
    };

    static_assert(sizeof(Row) == 72, "row of the sound file");
    u32 top[2];
    if (!FileAt(h, 16, top, 8) || top[1] - 1 > 20000) return 0;
    Row* r = (Row*)malloc(top[1] * sizeof(Row));
    int found = 0;
    if (r && FileAt(h, top[0], r, top[1] * sizeof(Row)))
        for (u32 k = 0; k < top[1] && found < n; k++) {
            char is[80] = {};
            u32 head[5];
            if (r[k].nameLen < 8 || r[k].nameLen > 60 || (r[k].mouth && r[k].run) || r[k].size < 1000000) continue;
            if (!FileAt(h, r[k].name, is, (DWORD)r[k].nameLen)) continue;
            const char* p = is;
            for (const char* q = is; *q; q++)
                if (*q == '/' || *q == '\\') p = q + 1;
            for (int i = 0; i < n; i++) {
                if (s[i].len || _stricmp(p, s[i].name) || !FileAt(h, r[k].head, head, sizeof head)) continue;
                if (head[0] != 2 || head[2] != 2 || head[3] != 44100 || head[4] != 16) continue;
                s[i].at = (DWORD)r[k].at, s[i].len = (DWORD)r[k].size, found++;
            }
        }
    free(r);
    return found;
}
