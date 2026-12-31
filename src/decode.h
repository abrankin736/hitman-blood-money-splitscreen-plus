// Opens the players' own music files and gives plain sound: 48 kHz, two channels, floats (full: 1). Two ways: Windows (Media
// Foundation:
// flac, mp3, m4a, aac, wma, wav), or decoders of our own for flac, mp3 and wav (dr_libs by David Reid, public domain). On the
// Steam Deck no track was heard (report 195), and whether Proton's stand-in for Media Foundation can open a file depends on
// what it was built with. So under Proton ours come first, everywhere else Windows, and each stands in for the other.
// Test: decoder=1 only ours, 2 only Windows.
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#pragma comment(lib, "mfuuid.lib")
#pragma comment(lib, "ole32.lib")
#define DR_FLAC_IMPLEMENTATION
#define DR_FLAC_NO_OGG
#define DR_MP3_IMPLEMENTATION
#define DR_WAV_IMPLEMENTATION
#pragma warning(push, 0)
#include "dr_libs/dr_flac.h"
#include "dr_libs/dr_mp3.h"
#include "dr_libs/dr_wav.h"
#pragma warning(pop)

const int HZ = 48000;

static HRESULT(WINAPI* pReader)(LPCWSTR, IMFAttributes*, IMFSourceReader**);
static HRESULT(WINAPI* pType)(IMFMediaType**);

// Another number of samples per second: each new one is a weighted sum of the 24 old ones around it (a sinc under a Hann window,
// with nothing above what the new rate can hold)
struct Resample {
    static const int SIDE = 12, STEPS = 256;
    double each = 1, at = 0;  // old frames per new one; the next place in "had"
    std::vector<float> w;
    std::vector<float> had;

    void Begin(int from) {
        each = (double)from / HZ;
        const double cut = min(1.0, 1 / each) * 0.96;
        w.resize((STEPS + 1) * SIDE * 2);
        for (int s = 0; s <= STEPS; s++) {
            double sum = 0;
            float* row = &w[s * SIDE * 2];
            for (int k = 0; k < SIDE * 2; k++) {
                const double x = k - (SIDE - 1) - (double)s / STEPS, a = 3.14159265358979 * x;
                const double v = fabs(x) >= SIDE ? 0 : (fabs(x) < 1e-9 ? cut : sin(a * cut) / a) * (0.5 + 0.5 * cos(a / SIDE));
                row[k] = (float)v, sum += v;
            }
            for (int k = 0; k < SIDE * 2; k++) row[k] = (float)(row[k] / sum);
        }
        Again();
    }

    void Again() { had.assign((SIDE - 1) * 2, 0), at = SIDE - 1; }

    void Run(const std::vector<float>& in, std::vector<float>& out) {
        had.insert(had.end(), in.begin(), in.end());
        const int n = (int)had.size() / 2;
        for (; (int)at + SIDE < n; at += each) {
            const int i = (int)at;
            const float f = (float)(at - i) * STEPS;
            // f can be rounded up to STEPS: the row after the last one does not exist (report 293: a beep of 300 Hz)
            const int s = min((int)f, STEPS - 1);
            const float *a = &w[s * SIDE * 2], *b = a + SIDE * 2, part = f - s;
            float l = 0, r = 0;
            const float* p = &had[(i - (SIDE - 1)) * 2];
            for (int k = 0; k < SIDE * 2; k++) {
                const float v = a[k] + (b[k] - a[k]) * part;
                l += p[k * 2] * v, r += p[k * 2 + 1] * v;
            }
            out.push_back(l), out.push_back(r);
        }
        const int gone = max(0, min(n, (int)at - (SIDE - 1)));
        had.erase(had.begin(), had.begin() + gone * 2);
        at -= gone;
    }
};

struct Piece {  // an open file
    IMFSourceReader* mf = 0;
    drflac* flac = 0;
    drmp3* mp3 = 0;
    drwav* wav = 0;
    int hz = 0, ch = 0;
    Resample change;
    bool fine = true;  // Windows gives floats
    std::vector<float> raw, two, got;  // got: what Read has fetched, 48 kHz

    ~Piece() {
        if (mf) mf->Release();
        if (flac) drflac_close(flac);
        if (mp3) drmp3_uninit(mp3), delete mp3;
        if (wav) drwav_uninit(wav), delete wav;
    }

    const char* By() const { return mf ? "Windows" : "the mod"; }

    bool OpenOwn(const wchar_t* file) {
        const wchar_t* dot = wcsrchr(file, L'.');
        if (!dot) return false;
        if (!_wcsicmp(dot, L".flac")) {
            if (!(flac = drflac_open_file_w(file, 0))) return false;
            hz = flac->sampleRate, ch = flac->channels;
        } else if (!_wcsicmp(dot, L".mp3")) {
            mp3 = new drmp3;
            if (!drmp3_init_file_w(mp3, file, 0)) return delete mp3, mp3 = 0, false;
            hz = mp3->sampleRate, ch = mp3->channels;
        } else if (!_wcsicmp(dot, L".wav")) {
            wav = new drwav;
            if (!drwav_init_file_w(wav, file, 0)) return delete wav, wav = 0, false;
            hz = wav->sampleRate, ch = wav->channels;
        }
        if (hz < 4000 || hz > 400000 || ch < 1 || ch > 8) return false;
        if (hz != HZ) change.Begin(hz);
        return true;
    }

    bool OpenWindows(const wchar_t* file) {
        IMFMediaType* m = 0;
        if (!pReader || !pType || FAILED(pReader(file, 0, &mf)) || !mf) return mf = 0, false;
        const DWORD A = (DWORD)MF_SOURCE_READER_FIRST_AUDIO_STREAM;
        bool ok = SUCCEEDED(mf->SetStreamSelection((DWORD)MF_SOURCE_READER_ALL_STREAMS, FALSE)) &&
                  SUCCEEDED(mf->SetStreamSelection(A, TRUE)) && SUCCEEDED(pType(&m)) && m;
        if (ok) {
            m->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Audio);
            m->SetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND, HZ);
            m->SetUINT32(MF_MT_AUDIO_NUM_CHANNELS, 2);
            for (const int bytes : { 4, 2 }) {  // floats, or 16 bits where there is nothing better
                fine = bytes == 4;
                m->SetGUID(MF_MT_SUBTYPE, fine ? MFAudioFormat_Float : MFAudioFormat_PCM);
                m->SetUINT32(MF_MT_AUDIO_BITS_PER_SAMPLE, bytes * 8);
                m->SetUINT32(MF_MT_AUDIO_BLOCK_ALIGNMENT, bytes * 2);
                m->SetUINT32(MF_MT_AUDIO_AVG_BYTES_PER_SECOND, HZ * bytes * 2);
                ok = SUCCEEDED(mf->SetCurrentMediaType(A, 0, m));
                if (ok) break;
            }
        }
        if (m) m->Release();
        if (!ok) mf->Release(), mf = 0;
        return ok;
    }

    bool Seek(double seconds) {
        if (mf) {
            PROPVARIANT v = {};
            v.vt = VT_I8;
            v.hVal.QuadPart = (LONGLONG)(seconds * 1e7);
            return SUCCEEDED(mf->SetCurrentPosition(GUID_NULL, v));
        }
        const drflac_uint64 to = (drflac_uint64)(seconds * hz);
        change.Again();
        return flac  ? drflac_seek_to_pcm_frame(flac, to) != 0
               : mp3 ? drmp3_seek_to_pcm_frame(mp3, to) != 0
                     : drwav_seek_to_pcm_frame(wav, to) != 0;
    }

    double Length() {  // seconds, 0: not known
        if (mf) {
            PROPVARIANT v = {};
            return SUCCEEDED(mf->GetPresentationAttribute((DWORD)MF_SOURCE_READER_MEDIASOURCE, MF_PD_DURATION, &v))
                       ? v.uhVal.QuadPart / 1e7
                       : 0;
        }
        return (double)(flac ? flac->totalPCMFrameCount : mp3 ? drmp3_get_pcm_frame_count(mp3) : wav->totalPCMFrameCount) / hz;
    }

    bool Read() {  // the next stretch into "got", which can be empty; false: that was the end
        got.clear();
        return mf ? ReadWindows() : ReadOwn();
    }

  private:
    bool ReadOwn() {
        const int N = 4096;
        raw.resize(N * ch);
        const int n = (int)(flac  ? drflac_read_pcm_frames_f32(flac, N, raw.data())
                            : mp3 ? drmp3_read_pcm_frames_f32(mp3, N, raw.data())
                                  : drwav_read_pcm_frames_f32(wav, N, raw.data()));
        if (n <= 0) return false;
        two.resize(n * 2);
        for (int i = 0; i < n; i++) {
            const float* p = &raw[i * ch];
            // more than two: left, right, middle (the order of flac and wav), the rest is left out
            const float mid = ch == 3 || ch > 4 ? p[2] * 0.707f : 0, k = mid || ch > 4 || ch == 3 ? 0.6f : 1;
            two[i * 2] = (p[0] + mid) * k;
            two[i * 2 + 1] = (p[ch > 1] + mid) * k;
        }
        if (hz == HZ)
            got = two;
        else
            change.Run(two, got);
        return true;
    }

    bool ReadWindows() {
        DWORD f = 0, bytes = 0;
        IMFSample* s = 0;
        IMFMediaBuffer* b = 0;
        BYTE* p = 0;
        const bool more = SUCCEEDED(mf->ReadSample((DWORD)MF_SOURCE_READER_FIRST_AUDIO_STREAM, 0, 0, &f, 0, &s)) &&
                          !(f & MF_SOURCE_READERF_ENDOFSTREAM);
        if (s && SUCCEEDED(s->ConvertToContiguousBuffer(&b)) && SUCCEEDED(b->Lock(&p, 0, &bytes))) {
            if (fine)
                got.assign((float*)p, (float*)p + bytes / 8 * 2);
            else
                for (DWORD i = 0; i < bytes / 4 * 2; i++) got.push_back(((short*)p)[i] / 32768.0f);
            b->Unlock();
        }
        if (b) b->Release();
        if (s) s->Release();
        return more;
    }
};

static bool OnWine() { return GetProcAddress(GetModuleHandleA("ntdll.dll"), "wine_get_version") != 0; }

static Piece* PieceOpen(const wchar_t* file, float at) {
    static const int only = Ini("decoder", 0);
    static const bool ownFirst = OnWine() || Ini("proton", 0);
    for (int way = 0; way < 2; way++) {
        const bool own = only ? only == 1 : (way == 0) == ownFirst;
        Piece* p = new Piece;
        if ((own ? p->OpenOwn(file) : p->OpenWindows(file)) && (at <= 0 || p->Seek(at))) return p;
        delete p;
    }
    return 0;
}
