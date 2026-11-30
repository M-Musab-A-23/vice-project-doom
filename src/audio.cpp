#include "audio.h"
#include "raylib.h"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdlib>
#include <vector>

namespace {
const int RATE = 44100;
const float TAU = 6.2831853f;
const int VOICES = 4;
Sound sounds[S_COUNT];
Sound aliases[S_COUNT][VOICES];
int nextVoice[S_COUNT] = {};
AudioStream music;
std::atomic<int> requestedTrack{-1};
std::atomic<bool> musicMuted{false};

float rnd() { return float(std::rand()) / float(RAND_MAX) * 2.0f - 1.0f; }
float noteHz(float midi) { return 440.0f * std::pow(2.0f, (midi - 69.0f) / 12.0f); }
float square(float ph) { return std::fmod(ph, 1.0f) < 0.5f ? 1.0f : -1.0f; }
float saw(float ph) { return std::fmod(ph, 1.0f) * 2.0f - 1.0f; }
float tri(float ph) { float f = std::fmod(ph, 1.0f); return f < 0.5f ? f * 4 - 1 : 3 - f * 4; }

Sound makeSound(const std::vector<float>& s) {
    std::vector<short> pcm(s.size());
    for (size_t i = 0; i < s.size(); i++) {
        float v = std::tanh(s[i] * 1.2f);
        pcm[i] = short(v * 30000.0f);
    }
    Wave w{};
    w.frameCount = (unsigned)pcm.size();
    w.sampleRate = RATE; w.sampleSize = 16; w.channels = 1;
    w.data = pcm.data();
    return LoadSoundFromWave(w);
}

std::vector<float> synth(int sfx) {
    auto len = [](float sec) { return std::vector<float>(size_t(sec * RATE)); };
    std::vector<float> s;
    float ph = 0, ph2 = 0, lp = 0;
    switch (sfx) {
    case S_JUMP:
        s = len(0.16f);
        for (size_t i = 0; i < s.size(); i++) {
            float t = float(i) / RATE, k = t / 0.16f;
            ph += (280 + 520 * k) / RATE;
            s[i] = square(ph) * 0.25f * (1 - k);
        }
        break;
    case S_WHIP:
        s = len(0.24f);
        for (size_t i = 0; i < s.size(); i++) {
            float t = float(i) / RATE, k = t / 0.24f;
            float f = 2600 * std::exp(-k * 5) + 180;
            ph += f / RATE; ph2 += f * 1.5f / RATE;
            lp += (rnd() - lp) * 0.35f;
            s[i] = (std::sin(TAU * ph + 2.5f * std::sin(TAU * ph2)) * 0.5f + lp * 0.35f) * std::pow(1 - k, 1.5f);
        }
        break;
    case S_SHOT:
        s = len(0.32f);
        for (size_t i = 0; i < s.size(); i++) {
            float t = float(i) / RATE;
            lp += (rnd() - lp) * (0.6f - std::fmin(0.55f, t * 3));
            ph += (140 * std::exp(-t * 18) + 45) / RATE;
            s[i] = lp * std::exp(-t * 16) * 1.1f + std::sin(TAU * ph) * std::exp(-t * 10) * 0.9f;
        }
        break;
    case S_THROW:
        s = len(0.28f);
        for (size_t i = 0; i < s.size(); i++) {
            float t = float(i) / RATE, k = t / 0.28f;
            lp += (rnd() - lp) * (0.05f + k * 0.25f);
            s[i] = lp * std::sin(k * 3.14159f) * 0.8f;
        }
        break;
    case S_EXPLODE:
        s = len(1.4f);
        for (size_t i = 0; i < s.size(); i++) {
            float t = float(i) / RATE;
            lp += (rnd() - lp) * (0.25f * std::exp(-t * 2) + 0.03f);
            ph += (70 * std::exp(-t * 3) + 28) / RATE;
            s[i] = lp * std::exp(-t * 2.6f) * 2.2f + std::sin(TAU * ph) * std::exp(-t * 3.5f) * 1.0f;
        }
        break;
    case S_HIT:
        s = len(0.07f);
        for (size_t i = 0; i < s.size(); i++) {
            float t = float(i) / RATE;
            ph += (900 - t * 6000) / RATE;
            s[i] = (square(ph) * 0.3f + rnd() * 0.25f) * std::exp(-t * 50);
        }
        break;
    case S_KILL:
        s = len(0.42f);
        for (size_t i = 0; i < s.size(); i++) {
            float t = float(i) / RATE;
            int step = int(t / 0.05f);
            ph += noteHz(84.0f - step * 4) / RATE;
            lp += (rnd() - lp) * 0.4f;
            s[i] = (square(ph) * 0.22f + lp * 0.5f * std::exp(-t * 12)) * std::exp(-t * 5);
        }
        break;
    case S_HURT:
        s = len(0.32f);
        for (size_t i = 0; i < s.size(); i++) {
            float t = float(i) / RATE, k = t / 0.32f;
            ph += (210 - 120 * k) / RATE;
            s[i] = std::tanh(saw(ph) * 3) * 0.35f * (1 - k);
        }
        break;
    case S_PICKUP: {
        s = len(0.42f);
        const float notes[] = {72, 76, 79, 84, 88};
        for (size_t i = 0; i < s.size(); i++) {
            float t = float(i) / RATE;
            int n = std::min(4, int(t / 0.06f));
            float lt = t - n * 0.06f;
            ph += noteHz(notes[n]) / RATE;
            s[i] = (std::sin(TAU * ph) * 0.4f + tri(ph * 2) * 0.12f) * std::exp(-lt * 14) * (n == 4 ? 1.0f : 0.8f);
        }
        break;
    }
    case S_BOLT:
        s = len(0.22f);
        for (size_t i = 0; i < s.size(); i++) {
            float t = float(i) / RATE, k = t / 0.22f;
            ph += (1500 * std::exp(-k * 3) + 260 + 40 * std::sin(t * 220)) / RATE;
            s[i] = (std::sin(TAU * ph) * 0.35f + square(ph) * 0.08f) * (1 - k);
        }
        break;
    case S_CRUMBLE:
        s = len(0.6f);
        for (size_t i = 0; i < s.size(); i++) {
            float t = float(i) / RATE;
            lp += (rnd() * (std::rand() % 40 == 0 ? 3.0f : 1.0f) - lp) * 0.08f;
            s[i] = lp * std::exp(-t * 4) * 2.0f;
        }
        break;
    case S_LAND:
        s = len(0.09f);
        for (size_t i = 0; i < s.size(); i++) {
            float t = float(i) / RATE;
            lp += (rnd() - lp) * 0.06f;
            ph += 70.0f / RATE;
            s[i] = (lp * 1.6f + std::sin(TAU * ph) * 0.4f) * std::exp(-t * 40);
        }
        break;
    case S_CLEAR: {
        s = len(1.5f);
        const float notes[] = {60, 64, 67, 72, 76, 79, 84};
        for (size_t i = 0; i < s.size(); i++) {
            float t = float(i) / RATE;
            int n = std::min(6, int(t / 0.11f));
            float lt = t - n * 0.11f;
            ph += noteHz(notes[n]) / RATE; ph2 += noteHz(notes[n] - 12) / RATE;
            float sustain = n == 6 ? std::exp(-lt * 1.6f) : std::exp(-lt * 6);
            s[i] = (square(ph) * 0.18f + tri(ph2) * 0.25f) * sustain;
        }
        break;
    }
    case S_GAMEOVER: {
        s = len(1.8f);
        const float notes[] = {69, 67, 64, 60, 57};
        for (size_t i = 0; i < s.size(); i++) {
            float t = float(i) / RATE;
            int n = std::min(4, int(t / 0.28f));
            float lt = t - n * 0.28f;
            ph += noteHz(notes[n]) / RATE;
            s[i] = (tri(ph) * 0.35f + square(ph * 0.5f) * 0.08f) * (n == 4 ? std::exp(-lt * 1.2f) : std::exp(-lt * 4));
        }
        break;
    }
    case S_SELECT:
        s = len(0.06f);
        for (size_t i = 0; i < s.size(); i++) {
            float t = float(i) / RATE;
            ph += 1250.0f / RATE;
            s[i] = square(ph) * 0.18f * std::exp(-t * 60);
        }
        break;
    case S_DEATH:
        s = len(1.0f);
        for (size_t i = 0; i < s.size(); i++) {
            float t = float(i) / RATE;
            ph += (500 * std::exp(-t * 2.5f) + 40) / RATE;
            lp += (rnd() - lp) * 0.2f;
            s[i] = (saw(ph) * 0.3f + lp * 0.4f) * std::exp(-t * 3);
        }
        break;
    case S_SPLASH:
        s = len(0.35f);
        for (size_t i = 0; i < s.size(); i++) {
            float t = float(i) / RATE;
            float n = rnd();
            lp += (n - lp) * 0.5f;
            s[i] = (n - lp) * std::exp(-t * 9) * 0.9f;
        }
        break;
    }
    return s;
}

// ---------------------------------------------------------------------------
// Procedural music: drums, bass and arpeggio per stage.
// ---------------------------------------------------------------------------
struct Song { float bpm; int root; int chords[4][3]; int arpStyle; bool tribal; };
const int SONG_COUNT = 9;
const Song songs[SONG_COUNT] = {
    {118, 45, {{0, 3, 7}, {-4, 0, 3}, {3, 7, 10}, {-2, 2, 5}}, 0, false},   // A minor, construction
    {124, 50, {{0, 3, 7}, {-4, 0, 3}, {3, 7, 10}, {-2, 2, 5}}, 1, false},   // D minor, port
    {132, 52, {{0, 3, 7}, {-4, -1, 3}, {-2, 2, 5}, {-5, -1, 2}}, 2, true},  // E minor, jungle
    {128, 49, {{0, 3, 7}, {-2, 2, 5}, {-4, 0, 3}, {-5, -1, 2}}, 0, false},  // C# minor, neon district
    {104, 47, {{0, 3, 7}, {5, 8, 12}, {3, 7, 10}, {-2, 2, 5}}, 3, false},   // B minor, frozen dam
    {112, 40, {{0, 3, 7}, {1, 5, 8}, {0, 3, 7}, {-2, 1, 5}}, 2, true},     // E minor (low), volcanic mine
    {138, 46, {{0, 3, 6}, {-1, 3, 6}, {0, 3, 7}, {1, 4, 8}}, 1, false},    // tense, syndicate lab
    {86, 45, {{0, 3, 7}, {-4, 0, 3}, {3, 7, 10}, {-5, -1, 2}}, 3, false},   // title
    {150, 45, {{0, 3, 6}, {1, 4, 7}, {0, 3, 6}, {-2, 1, 5}}, 0, false},    // boss
};

struct MusicState {
    int track = -1;
    long long sample = 0;
    float fade = 0;
    float bassPh = 0, arpPh = 0, padPh[3] = {0, 0, 0}, kickPh = 0, bassLp = 0, hatHp = 0, hatLp = 0, echo[RATE / 2] = {};
    int echoPos = 0;
} ms;

float envelope(float t, float decay) { return t < 0 ? 0 : std::exp(-t * decay); }

void musicCallback(void* buffer, unsigned int frames) {
    short* out = (short*)buffer;
    for (unsigned int i = 0; i < frames; i++) {
        int want = requestedTrack.load();
        if (want != ms.track) {
            ms.fade -= 1.0f / (RATE * 0.4f);
            if (ms.fade <= 0) { ms.fade = 0; ms.track = want; ms.sample = 0; }
        } else if (ms.fade < 1) ms.fade = std::fmin(1.0f, ms.fade + 1.0f / (RATE * 0.8f));
        float v = 0;
        if (ms.track >= 0 && ms.track < SONG_COUNT) {
            const Song& sg = songs[ms.track];
            double t = double(ms.sample) / RATE;
            double beat = t * sg.bpm / 60.0;
            int bar = int(beat / 4) % 4;
            double sixteenth = beat * 4;
            int step = int(sixteenth) % 16;
            float st = float((sixteenth - std::floor(sixteenth)) * 60.0 / sg.bpm / 4.0); // seconds into step
            float bt = float((beat - std::floor(beat)) * 60.0 / sg.bpm);                 // seconds into beat
            const int* ch = sg.chords[bar];
            if (ms.track == 7) {
                // Title: soft pad and slow arpeggio
                for (int k = 0; k < 3; k++) {
                    ms.padPh[k] += noteHz(float(sg.root + 12 + ch[k])) * 1.003f / RATE;
                    v += (saw(ms.padPh[k]) * 0.5f + saw(ms.padPh[k] * 1.005f) * 0.5f) * 0.045f;
                }
                if (step % 2 == 0) {
                    ms.arpPh += noteHz(float(sg.root + 24 + ch[(step / 2) % 3] + ((step / 6) % 2) * 12)) / RATE;
                    v += std::sin(TAU * ms.arpPh) * 0.12f * envelope(st, 6);
                }
                ms.bassPh += noteHz(float(sg.root - 12 + ch[0])) / RATE;
                v += std::sin(TAU * ms.bassPh) * 0.18f;
            } else {
                // Kick / tribal toms
                if (!sg.tribal) {
                    float kt = bt;
                    ms.kickPh += (50 + 120 * envelope(kt, 30)) / RATE;
                    v += std::sin(TAU * ms.kickPh) * envelope(kt, 9) * 0.55f;
                } else {
                    bool hit = step == 0 || step == 3 || step == 6 || step == 8 || step == 11 || step == 14;
                    if (hit) {
                        ms.kickPh += (80 + 90 * envelope(st, 20) + (step % 3) * 25) / RATE;
                        v += std::sin(TAU * ms.kickPh) * envelope(st, 10) * 0.5f;
                    }
                }
                // Snare on 2 and 4, hats on off-beats
                if (step == 4 || step == 12) {
                    float n = rnd();
                    v += n * envelope(st, 18) * 0.22f;
                }
                {
                    float n = rnd();
                    ms.hatLp += (n - ms.hatLp) * 0.5f;
                    float hp = n - ms.hatLp;
                    float amp = (step % 4 == 2) ? 0.11f : (step % 2 ? 0.035f : 0.0f);
                    v += hp * envelope(st, 45) * amp;
                }
                // Bass on eighths
                int bassNote = sg.root - 12 + ch[0] + ((step % 8 == 6) ? 12 : 0);
                ms.bassPh += noteHz(float(bassNote)) / RATE;
                float bs = saw(ms.bassPh);
                ms.bassLp += (bs - ms.bassLp) * (0.05f + 0.25f * envelope(st, 12));
                v += ms.bassLp * 0.32f * (0.6f + 0.4f * envelope(float(std::fmod(st + (step % 2) * 60.0 / sg.bpm / 4.0, 1.0)), 5));
                // Arpeggio
                int pattern[4][8] = {{0, 1, 2, 1, 0, 2, 1, 2}, {0, 2, 1, 2, 0, 1, 2, 1}, {0, 1, 2, 0, 2, 1, 0, 2}, {0, 1, 2, 1, 0, 1, 2, 1}};
                int idx = pattern[sg.arpStyle][step % 8];
                float an = float(sg.root + 12 + ch[idx] + (step >= 8 ? 12 : 0));
                ms.arpPh += noteHz(an) / RATE;
                float tone = sg.tribal ? std::sin(TAU * ms.arpPh) * envelope(st, 14) * 0.16f
                                       : (square(ms.arpPh) * 0.06f + tri(ms.arpPh) * 0.06f) * envelope(st, 9);
                v += tone;
                // Sustained pad under the chorus bars
                for (int k = 0; k < 3; k++) {
                    ms.padPh[k] += noteHz(float(sg.root + ch[k])) / RATE;
                    v += tri(ms.padPh[k]) * 0.025f;
                }
            }
        }
        // Light echo for space
        float e = ms.echo[ms.echoPos];
        ms.echo[ms.echoPos] = v + e * 0.35f;
        ms.echoPos = (ms.echoPos + 1) % (RATE * 3 / 8);
        v = (v + e * 0.25f) * ms.fade * (musicMuted.load() ? 0.0f : 0.55f);
        out[i] = short(std::tanh(v) * 26000.0f);
        ms.sample++;
    }
}
} // namespace

bool Audio::init() {
    InitAudioDevice();
    if (!IsAudioDeviceReady()) return false;
    for (int i = 0; i < S_COUNT; i++) {
        sounds[i] = makeSound(synth(i));
        for (int v = 0; v < VOICES; v++) aliases[i][v] = LoadSoundAlias(sounds[i]);
    }
    SetAudioStreamBufferSizeDefault(2048);
    music = LoadAudioStream(RATE, 16, 1);
    SetAudioStreamCallback(music, musicCallback);
    PlayAudioStream(music);
    ready = true;
    return true;
}

void Audio::shutdown() {
    if (!ready) return;
    StopAudioStream(music);
    UnloadAudioStream(music);
    for (int i = 0; i < S_COUNT; i++) {
        for (int v = 0; v < VOICES; v++) UnloadSoundAlias(aliases[i][v]);
        UnloadSound(sounds[i]);
    }
    CloseAudioDevice();
    ready = false;
}

void Audio::play(int sfx, float volume, float pitch) {
    if (!ready || muted || sfx < 0 || sfx >= S_COUNT) return;
    // Round-robin aliases so rapid repeats overlap instead of cutting off.
    Sound& s = aliases[sfx][nextVoice[sfx]];
    nextVoice[sfx] = (nextVoice[sfx] + 1) % VOICES;
    SetSoundVolume(s, volume);
    SetSoundPitch(s, pitch);
    PlaySound(s);
}

void Audio::update() {}

void Audio::setTrack(int track) { requestedTrack.store(track); }

void Audio::toggleMute() { muted = !muted; musicMuted.store(muted); }
