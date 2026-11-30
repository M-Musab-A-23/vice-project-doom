#pragma once

// Procedurally synthesised sound effects and music, so no audio files ship.
enum Sfx {
    S_JUMP, S_WHIP, S_SHOT, S_THROW, S_EXPLODE, S_HIT, S_KILL, S_HURT, S_PICKUP, S_BOLT,
    S_CRUMBLE, S_LAND, S_CLEAR, S_GAMEOVER, S_SELECT, S_DEATH, S_SPLASH, S_COUNT
};

class Audio {
public:
    bool init();
    void shutdown();
    void play(int sfx, float volume = 1.0f, float pitch = 1.0f);
    void update();
    void setTrack(int track);       // 0..6 stages, 7 title, 8 boss, -1 silence
    void toggleMute();
    bool isMuted() const { return muted; }
private:
    bool ready = false, muted = false;
};
