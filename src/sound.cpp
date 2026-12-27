#include "sound.h"
#include <cmath>
#include <string>
#include <emscripten.h>

// The recordings are only loaded once someone turns sound on.
EM_JS(void, js_load, (), {
    if (globalThis.siteAudio || !globalThis.AudioContext) return;
    const audio = globalThis.siteAudio = { sounds: {}, turn: 0 };
    audio.ready = new Promise(done => {
        const script = document.createElement("script");
        script.src = "sounds.js";
        script.onload = done;
        document.head.append(script);
    }).then(async () => {
        const decoder = new OfflineAudioContext(1, 1, 44100);
        for (const name in soundFiles) {
            const bytes = Uint8Array.from(atob(soundFiles[name]), c => c.charCodeAt(0));
            audio.sounds[name] = await decoder.decodeAudioData(bytes.buffer);
        }
        audio.loaded = true;
    });
});

// speed also changes the pitch, 2 is an octave up. Muted ones stop short, like a hand on the bar
EM_JS(void, js_play, (const char* file, double speed, double loud, double wait, int muted), {
    const audio = globalThis.siteAudio;
    if (!audio) return;
    if (!audio.context) {
        audio.context = new AudioContext();
        audio.out = audio.context.createGain();
        audio.out.connect(audio.context.destination);
    }
    const context = audio.context;
    if (context.state !== "running") context.resume();  // phones pause it when you leave the page
    const name = UTF8ToString(file);
    const turn = audio.turn;
    const play = () => {
        if (audio.turn !== turn) return;
        const source = context.createBufferSource();
        const volume = context.createGain();
        source.buffer = audio.sounds[name];
        source.playbackRate.value = speed;
        volume.gain.value = loud;
        source.connect(volume).connect(audio.out);
        const start = context.currentTime + wait;
        source.start(start);
        if (muted) volume.gain.setTargetAtTime(0, start + 0.05, 0.05);
    };
    if (audio.loaded) play();
    else audio.ready.then(play);
});

// stops everything, even sounds that haven't started
EM_JS(void, js_hush, (), {
    const audio = globalThis.siteAudio;
    if (!audio || !audio.context) return;
    audio.turn++;
    audio.out.disconnect();
    audio.out = audio.context.createGain();
    audio.out.connect(audio.context.destination);
});

static bool on = false;

// a bit more or less than 1, so the same sound is never exactly the same twice
static double about(double range) { return 1 + range * (2 * emscripten_random() - 1); }

static void play(const std::string& file, double speed, double loud, double wait = 0, bool muted = false) {
    if (on) js_play(file.c_str(), speed, loud * about(0.12), wait, muted);
}

static void key(double loud, double wait = 0) {
    static int last = 0;
    last = (last + 1 + (int)(emscripten_random() * 4)) % 5;  // any key but the last one
    play("key" + std::to_string(last + 1), about(0.06), loud, wait);
}

// plays the closest of the four recorded notes, sped up or slowed down to the right pitch
static void note(double pitch, double loud, double wait = 0, bool muted = false) {
    static const double RECORDED[4] = {524.5, 782.9, 1395.1, 2093};
    int best = 0;
    for (int i = 1; i < 4; i++)
        if (std::abs(std::log(pitch / RECORDED[i])) < std::abs(std::log(pitch / RECORDED[best]))) best = i;
    if (wait > 0) wait += 0.012 * emscripten_random();
    play("marimba" + std::to_string(best + 1), pitch / RECORDED[best], loud, wait, muted);
}

// five notes that sound fine in any order, starting from middle C
static double pitchOf(int number) {
    static const int SCALE[5] = {0, 2, 4, 7, 9};
    int semitones = SCALE[number % 5] + 12 * (number / 5);
    return 261.6 * std::pow(2.0, semitones / 12.0);
}

bool soundOn() { return on; }

void setSound(bool yes, bool quietly) {
    if (yes) js_load();
    else js_hush();
    on = yes;
    if (on && !quietly) playRight();  // so you know it worked
}

void playSwitch(bool up) { play("switch", up ? 1.6 : 1.3, 0.3); }
void playTap() { key(0.3); }

void playRight() {
    note(pitchOf(7), 0.4);
    note(pitchOf(9), 0.45, 0.11);
}

void playWrong() {
    note(220, 0.55, 0, true);
    note(175, 0.55, 0.15, true);
}

void playMade() {
    play("switch", 1.1, 0.25);
    note(pitchOf(5), 0.4, 0.06);
    note(pitchOf(8), 0.45, 0.17);
}

void playPart(int part) {
    play("switch", 0.9, 0.4);
    for (int i = 0; i < 4; i++) note(pitchOf(part + 2 * i), 0.4, 0.12 + i * 0.11);
}

void playBar(int number) { note(pitchOf(number), 0.5); }

// someone typing, so it's a bit uneven
void playCompiler(int ticks) {
    for (int i = 0; i < ticks; i++) key(0.25, i * 0.08 + 0.03 * emscripten_random());
}

void playAnswer(int depth) { note(pitchOf(9 - 2 * depth), 0.5); }

void playTower(double wait, double step) {
    for (int i = 0; i < 4; i++) note(pitchOf(3 + 2 * i), 0.45, wait + i * step);
}

void playEnding(int layers, double wait, double step, double chordAt) {
    js_hush();  // might still be playing from last time
    for (int i = 0; i < layers; i++) note(pitchOf(i), 0.45, wait + i * step);
    int strum = 0;
    for (int i : {5, 7, 8, 10}) note(pitchOf(i), 0.35, chordAt + 0.04 * strum++);
}
