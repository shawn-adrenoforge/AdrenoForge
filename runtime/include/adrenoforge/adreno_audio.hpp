#pragma once
#ifdef ADRENOFORGE_ANDROID

#define MINIAUDIO_IMPLEMENTATION
#define MA_NO_DECODING
#define MA_NO_ENCODING
#define MA_NO_RESOURCE_MANAGER
#define MA_NO_NODE_GRAPH
#define MA_NO_ENGINE
#define MA_NO_GENERATION
#define MA_ENABLE_AAUDIO
#include "miniaudio.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <mutex>
#include <string>

namespace adrenoforge {

// Official miniaudio v0.11.21 (MIT-0) Multi-Voice Mixer & 5-Track Sidechain Synthwave Engine on Native Android AAudio
// Exposes sample-accurate beat_phase() so 3D visuals, HUD Beat Bar, and gameplay Beat-Sync lock with zero audio drift!
class AdrenoAudioEngine {
public:
    enum class SfxType : uint8_t {
        Slash = 0,
        Hit,
        HeavyHit,
        GroundSlam,
        GuardClang,
        Parry,
        Dash,
        Overdrive,
        Laser,
        Hurt,
        Pickup,
        Victory,
        DoubleJump,
        BeatPerfect,
        ShieldBreak,
        CrystalChime,
        Boing
    };

    struct Voice {
        bool active = false;
        SfxType type = SfxType::Slash;
        float t = 0.0f;
        float dur = 0.2f;
        float vol = 0.8f;
        float pitch = 1.0f;
        float pan = 0.0f; // -1 (left) .. +1 (right)
        float phase = 0.0f;
        float phase2 = 0.0f;
    };

    bool start() {
        if (started_) return true;
        ma_device_config cfg = ma_device_config_init(ma_device_type_playback);
        cfg.playback.format = ma_format_f32;
        cfg.playback.channels = 2;
        cfg.sampleRate = 48000;
        cfg.performanceProfile = ma_performance_profile_low_latency;
        cfg.dataCallback = &AdrenoAudioEngine::ma_data_cb;
        cfg.pUserData = this;

        if (ma_device_init(nullptr, &cfg, &device_) != MA_SUCCESS) {
            return false;
        }
        sample_rate_ = static_cast<float>(device_.sampleRate);
        if (sample_rate_ < 8000.0f) sample_rate_ = 48000.0f;
        if (ma_device_start(&device_) != MA_SUCCESS) {
            ma_device_uninit(&device_);
            return false;
        }
        started_ = true;
        return true;
    }

    void stop() {
        if (started_) {
            ma_device_uninit(&device_);
            started_ = false;
        }
    }

    ~AdrenoAudioEngine() { stop(); }

    void set_muted(bool m) { muted_.store(m, std::memory_order_relaxed); }
    void set_bgm_intensity(int lvl) { bgm_intensity_.store(std::clamp(lvl, 0, 2), std::memory_order_relaxed); }
    void set_rhythm_bpm(float bpm) { custom_bpm_.store(bpm, std::memory_order_relaxed); }
    void set_music_theme(int biome) { music_theme_.store(std::clamp(biome, 0, 5), std::memory_order_relaxed); }
    float beat_phase() const { return beat_phase_.load(std::memory_order_relaxed); }
    int beat_index() const { return beat_index_.load(std::memory_order_relaxed); }
    int active_voice_count() const { return active_voices_.load(std::memory_order_relaxed); }
    const char* backend_name() const { return started_ ? ma_get_backend_name(device_.pContext->backend) : "inactive"; }

    void trigger_sfx(const std::string& id, float vol, float pitch, float pan = 0.0f) {
        SfxType tp = SfxType::Slash;
        float dur = 0.16f;
        if (id.find("double_jump") != std::string::npos)       { tp = SfxType::DoubleJump;   dur = 0.28f; }
        else if (id.find("beat_perfect") != std::string::npos) { tp = SfxType::BeatPerfect;  dur = 0.34f; }
        else if (id.find("shield_break") != std::string::npos) { tp = SfxType::ShieldBreak;  dur = 0.36f; }
        else if (id.find("crystal") != std::string::npos)      { tp = SfxType::CrystalChime; dur = 0.28f; }
        else if (id.find("boing") != std::string::npos)        { tp = SfxType::Boing;        dur = 0.32f; }
        else if (id.find("parry") != std::string::npos)        { tp = SfxType::Parry;        dur = 0.42f; }
        else if (id.find("ground_slam") != std::string::npos)  { tp = SfxType::GroundSlam;   dur = 0.44f; }
        else if (id.find("hit_heavy") != std::string::npos)    { tp = SfxType::HeavyHit;     dur = 0.30f; }
        else if (id.find("guard_clang") != std::string::npos)  { tp = SfxType::GuardClang;   dur = 0.28f; }
        else if (id.find("overdrive") != std::string::npos)    { tp = SfxType::Overdrive;    dur = 0.58f; }
        else if (id.find("dash") != std::string::npos)         { tp = SfxType::Dash;         dur = 0.68f; }
        else if (id.find("hit") != std::string::npos)          { tp = SfxType::Hit;          dur = 0.20f; }
        else if (id.find("laser") != std::string::npos)        { tp = SfxType::Laser;        dur = 0.24f; }
        else if (id.find("hurt") != std::string::npos)         { tp = SfxType::Hurt;         dur = 0.26f; }
        else if (id.find("pickup") != std::string::npos)       { tp = SfxType::Pickup;       dur = 0.28f; }
        else if (id.find("victory") != std::string::npos)      { tp = SfxType::Victory;      dur = 0.75f; }
        else                                                   { tp = SfxType::Slash;        dur = 0.15f; }

        std::lock_guard<std::mutex> lk(mtx_);
        for (auto& v : voices_) {
            if (!v.active) {
                v = {true, tp, 0.0f, dur, std::clamp(vol, 0.1f, 1.0f), std::clamp(pitch, 0.5f, 2.2f), std::clamp(pan, -0.85f, 0.85f), 0.0f, 0.0f};
                return;
            }
        }
        voices_[0] = {true, tp, 0.0f, dur, std::clamp(vol, 0.1f, 1.0f), std::clamp(pitch, 0.5f, 2.2f), std::clamp(pan, -0.85f, 0.85f), 0.0f, 0.0f};
    }

private:
    static void ma_data_cb(ma_device* pDevice, void* pOutput, const void*, ma_uint32 frameCount) {
        auto* self = static_cast<AdrenoAudioEngine*>(pDevice->pUserData);
        auto* out = static_cast<float*>(pOutput);
        self->mix(out, static_cast<int32_t>(frameCount));
    }

    float next_noise() {
        rng_ ^= rng_ << 13; rng_ ^= rng_ >> 17; rng_ ^= rng_ << 5;
        return (static_cast<float>(rng_ & 0xFFFFu) / 32767.5f) - 1.0f;
    }

    static float midi_to_hz(int note) {
        return 440.0f * std::pow(2.0f, (static_cast<float>(note) - 69.0f) / 12.0f);
    }

    void mix(float* out, int32_t frames) {
        if (muted_.load(std::memory_order_relaxed)) {
            for (int32_t i = 0; i < frames * 2; ++i) out[i] = 0.0f;
            active_voices_.store(0, std::memory_order_relaxed);
            return;
        }
        const float dt = 1.0f / sample_rate_;
        const int intensity = bgm_intensity_.load(std::memory_order_relaxed);
        const float custom_bpm = custom_bpm_.load(std::memory_order_relaxed);
        const float bpm = (custom_bpm > 60.0f) ? custom_bpm : ((intensity >= 2) ? 142.0f : 118.0f);
        const int theme = music_theme_.load(std::memory_order_relaxed);
        const float beat_sec = 60.0f / bpm;
        const float step_sec = beat_sec * 0.25f; // 16th note grid

        // 6 Chapter Musical Keys (D minor, F minor, E minor, G minor, C# minor, A minor) for distinct campaign identity!
        static constexpr int kChapterRoot[6] = {38, 41, 40, 43, 37, 33};
        const int root = kChapterRoot[std::clamp(theme, 0, 5)];
        // 4-bar cyberpunk chord progression (i - VI - III - VII in semitones relative to root)
        static constexpr int kChordProg[4] = {0, -4, 3, -2};
        // Catchy 16-step synthwave lead riff intervals (semitones above root + 24, -1 = rest)
        static constexpr int kLeadPat[2][16] = {
            {12, -1, 15, 12, 19, -1, 17, 15, 12, -1, 10, 12, 15, 17, 19, -1},
            {12, 15, 19, 24, 22, 19, 17, 15, 19, 17, 15, 12, 15, 19, 22, 24}
        };
        // Pumping 16th-note octave bassline pattern
        static constexpr int kBassOct[16] = {0, 0, 12, 0, 0, 12, 0, 12, 0, 0, 12, 0, 12, 0, 10, 12};
        // Stereo 16th-note cyber arpeggio triad
        static constexpr int kArpOff[4] = {0, 3, 7, 12};

        std::lock_guard<std::mutex> lk(mtx_);
        int live_v = 0;
        for (const auto& v : voices_) if (v.active) ++live_v;
        active_voices_.store(live_v, std::memory_order_relaxed);

        for (int32_t i = 0; i < frames; ++i) {
            float L = 0.0f;
            float R = 0.0f;

            // 1. Subtle rain atmosphere (very light in NPD so punchy drums & synth lead dominate!)
            float n0 = next_noise();
            rain_lp_l_ += 0.06f * (n0 - rain_lp_l_);
            rain_lp_r_ += 0.055f * (next_noise() - rain_lp_r_);
            float rain_lvl = (custom_bpm > 60.0f) ? 0.015f : 0.045f;
            L += rain_lp_l_ * rain_lvl;
            R += rain_lp_r_ * rain_lvl;

            // 2. 5-Track Sidechain-Pumping Cyberpunk Synthwave / Electro-House Engine!
            if (intensity > 0) {
                bgm_time_ += dt;
                float beat_f = bgm_time_ / beat_sec;
                int beat_i = static_cast<int>(beat_f);
                float b_t = beat_f - static_cast<float>(beat_i); // 0..1 within current quarter-note beat

                int total_step = static_cast<int>(bgm_time_ / step_sec);
                int step16 = total_step & 15;
                int bar = (total_step >> 4) & 3;
                float st = std::fmod(bgm_time_, step_sec) / step_sec; // 0..1 within current 16th-note step
                int chord_off = kChordProg[bar];

                // Sidechain ducking envelope: dips hard on every kick (b_t near 0) and pumps back up!
                float sidechain = 1.0f - 0.72f * std::exp(-b_t * 6.5f);

                // --- TRACK 1: PUNCHY 4-ON-THE-FLOOR EDM KICK (with 4th-bar drum fill!) ---
                bool is_fill = (bar == 3 && step16 >= 12);
                bool kick_trig = ((step16 & 3) == 0) || (is_fill && (step16 == 14));
                float kick = 0.0f;
                if (kick_trig) {
                    if (step16 != last_kick_step_) {
                        last_kick_step_ = step16;
                        kick_phase_ = 0.0f;
                        kick_env_t_ = 0.0f;
                    }
                }
                if (kick_env_t_ < 0.28f) {
                    float kt = kick_env_t_;
                    float kf = 185.0f * std::exp(-kt * 26.0f) + 46.0f;
                    kick_phase_ += kf * dt;
                    float body = std::tanh(std::sin(kick_phase_ * 6.283185f) * 2.4f) * std::exp(-kt * 9.5f);
                    float click = std::sin(kt * 6.283185f * 1650.0f) * std::exp(-kt * 140.0f) * 0.45f;
                    kick = (body * 0.85f + click) * 0.44f;
                    kick_env_t_ += dt;
                }

                // --- TRACK 2: CRISP SNARE / CLAP ON BEATS 2 & 4 + BAR-4 ROLL ---
                bool snare_trig = (step16 == 4 || step16 == 12) || (is_fill && (step16 == 13 || step16 == 15));
                if (snare_trig && step16 != last_snare_step_) {
                    last_snare_step_ = step16;
                    snare_env_t_ = 0.0f;
                }
                float snare_l = 0.0f, snare_r = 0.0f;
                if (snare_env_t_ < 0.22f) {
                    float snt = snare_env_t_;
                    float snap = std::sin(snt * 6.283185f * (210.0f * std::exp(-snt * 12.0f) + 120.0f)) * std::exp(-snt * 20.0f);
                    // High-passed crisp noise clap with slight stereo width
                    float wn_l = next_noise();
                    float wn_r = next_noise();
                    snare_hp_l_ = wn_l - 0.65f * snare_prev_l_; snare_prev_l_ = wn_l;
                    snare_hp_r_ = wn_r - 0.65f * snare_prev_r_; snare_prev_r_ = wn_r;
                    float clap_env = std::exp(-snt * 18.0f) * (1.0f + 0.45f * std::exp(-std::fabs(snt - 0.012f) * 220.0f));
                    snare_l = (snap * 0.48f + snare_hp_l_ * clap_env * 0.52f) * 0.32f;
                    snare_r = (snap * 0.48f + snare_hp_r_ * clap_env * 0.52f) * 0.32f;
                    snare_env_t_ += dt;
                }

                // --- TRACK 3: DRIVING 16TH-NOTE HI-HATS & OFFBEAT OPEN HAT ---
                bool open_hat = ((step16 & 3) == 2);
                float hat_decay = open_hat ? 14.0f : 42.0f;
                float hat_gain = open_hat ? 0.14f : ((step16 & 1) ? 0.085f : 0.045f);
                float hat_raw = next_noise();
                hat_hp_ = hat_raw - 0.82f * hat_prev_;
                hat_prev_ = hat_raw;
                float hat = hat_hp_ * std::exp(-st * hat_decay * (step_sec * 8.0f)) * hat_gain;

                // --- TRACK 4: SIDECHAINED ACID SAWTOOTH CYBERPUNK BASSLINE ---
                int bass_midi = root + chord_off + kBassOct[step16];
                float bfreq = midi_to_hz(bass_midi);
                bass_phase_ += bfreq * dt;
                if (bass_phase_ > 1.0f) bass_phase_ -= 1.0f;
                bass_sub_phase_ += (bfreq * 0.5f) * dt;
                if (bass_sub_phase_ > 1.0f) bass_sub_phase_ -= 1.0f;
                float raw_saw = (bass_phase_ * 2.0f - 1.0f);
                // Resonant lowpass filter sweep per 16th note for punchy synthwave grit!
                float cut = 0.09f + 0.24f * std::exp(-st * 4.5f) + (intensity >= 2 ? 0.08f : 0.0f);
                bass_lp_ += cut * (raw_saw - bass_lp_);
                float sub_s = std::sin(bass_sub_phase_ * 6.283185f) * 0.55f;
                float bass_env = (0.35f + 0.65f * std::exp(-st * 3.8f)) * sidechain;
                float bass = std::tanh((bass_lp_ * 1.45f + sub_s) * 1.35f) * bass_env * 0.28f;

                // --- TRACK 5: CATCHY STEREO SYNTH LEAD + 16TH ARPEGGIO (PLAYS FROM ACT 1!) ---
                int pat_idx = (intensity >= 2 || bar >= 2) ? 1 : 0;
                int lead_int = kLeadPat[pat_idx][step16];
                float lead_l = 0.0f, lead_r = 0.0f;
                if (lead_int >= 0) {
                    float lfreq = midi_to_hz(root + 24 + chord_off + lead_int);
                    lead_phase_ += lfreq * dt;
                    if (lead_phase_ > 1.0f) lead_phase_ -= 1.0f;
                    lead_phase2_ += (lfreq * 1.006f) * dt; // Supersaw stereo detune!
                    if (lead_phase2_ > 1.0f) lead_phase2_ -= 1.0f;
                    float ls1 = (lead_phase_ * 2.0f - 1.0f) * 0.6f + (lead_phase_ < 0.5f ? 0.4f : -0.4f);
                    float ls2 = (lead_phase2_ * 2.0f - 1.0f) * 0.6f + (lead_phase2_ < 0.5f ? 0.4f : -0.4f);
                    lead_lp_l_ += 0.28f * (ls1 - lead_lp_l_);
                    lead_lp_r_ += 0.28f * (ls2 - lead_lp_r_);
                    float lenv = std::exp(-st * 3.2f) * (0.55f + 0.45f * sidechain) * (intensity >= 2 ? 0.165f : 0.125f);
                    lead_l = lead_lp_l_ * lenv;
                    lead_r = lead_lp_r_ * lenv;
                }

                // Shimmering 16th-note stereo arp pulse
                float afreq = midi_to_hz(root + 12 + chord_off + kArpOff[step16 & 3]);
                arp_phase_ += afreq * dt;
                if (arp_phase_ > 1.0f) arp_phase_ -= 1.0f;
                float arp_sig = (arp_phase_ < 0.35f ? 1.0f : -1.0f) * std::exp(-st * 6.5f) * sidechain * 0.055f;
                float arp_pan = (step16 & 1) ? 0.32f : -0.32f;

                L += kick + snare_l + hat * 0.88f + bass + lead_l + arp_sig * (1.0f - arp_pan);
                R += kick + snare_r + hat * 1.12f + bass + lead_r + arp_sig * (1.0f + arp_pan);
            }

            // 3. Active Gameplay & Rhythm SFX Voices with Stereo Panning
            for (auto& v : voices_) {
                if (!v.active) continue;
                float u = v.t / v.dur;
                if (u >= 1.0f) { v.active = false; continue; }
                float s = 0.0f;
                switch (v.type) {
                    case SfxType::DoubleJump: {
                        // Crisp aerospace twin-jet upward fifth chord + airy turbo whoosh!
                        float f1 = (380.0f + 560.0f * u) * v.pitch;
                        float f2 = f1 * 1.498f; // Musical fifth harmonic
                        v.phase += f1 * dt;
                        v.phase2 += f2 * dt;
                        float chord = (std::sin(v.phase * 6.283185f) * 0.60f + std::sin(v.phase2 * 6.283185f) * 0.42f);
                        float jet = next_noise() * std::exp(-u * 6.5f) * 0.45f;
                        s = (chord * std::exp(-u * 3.8f) + jet);
                        break;
                    }
                    case SfxType::BeatPerfect: {
                        // Sparkling triumphant major-9th harmonic chime when landing a Beat-Sync move!
                        float p = v.t * 6.283185f * v.pitch;
                        float chime = (std::sin(p * 880.0f) * 0.45f +
                                       std::sin(p * 1108.73f) * 0.35f +
                                       std::sin(p * 1318.51f) * 0.32f +
                                       std::sin(p * 1760.0f) * 0.22f) * std::exp(-u * 5.2f);
                        s = chime;
                        break;
                    }
                    case SfxType::ShieldBreak: {
                        // Crystalline holographic barrier shatter + protective bass discharge!
                        float f = (620.0f * std::exp(-u * 7.5f) + 75.0f) * v.pitch;
                        v.phase += f * dt;
                        float glass = (std::sin(v.t * 6.283185f * 2420.0f) * 0.4f +
                                       std::sin(v.t * 6.283185f * 3680.0f) * 0.3f + next_noise() * 0.65f) * std::exp(-u * 8.5f);
                        float pulse = std::sin(v.phase * 6.283185f) * std::exp(-u * 4.0f) * 0.7f;
                        s = glass + pulse;
                        break;
                    }
                    case SfxType::CrystalChime: {
                        // Sparkling C5 Music-Box / Marimba Bell (plays Do-Re-Mi-Fa-So-La-Ti-Do via v.pitch!)
                        float f = 523.25f * v.pitch;
                        v.phase += f * dt;
                        float env = std::exp(-u * 5.2f);
                        float bell = std::sin(v.phase * 6.283185f) * 0.68f
                                   + std::sin(v.phase * 12.56637f) * 0.24f * std::exp(-u * 9.0f)
                                   + std::sin(v.phase * 18.84955f) * 0.14f * std::exp(-u * 14.0f);
                        s = bell * env;
                        break;
                    }
                    case SfxType::Boing: {
                        // Playful rubbery Mario-style cartoon spring boing for gentle Kids Mode bumps!
                        float wobble = 1.0f + 0.18f * std::sin(v.t * 42.0f) * (1.0f - u);
                        float f = (210.0f + 380.0f * (1.0f - std::exp(-u * 5.5f))) * wobble * v.pitch;
                        v.phase += f * dt;
                        s = (std::sin(v.phase * 6.283185f) * 0.80f + std::sin(v.phase * 12.56637f) * 0.18f) * std::exp(-u * 3.4f);
                        break;
                    }
                    case SfxType::Slash: {
                        float f = (1200.0f - 950.0f * u) * v.pitch;
                        v.phase += f * dt;
                        s = (next_noise() * 0.55f + std::sin(v.phase * 6.283185f) * 0.45f) * (1.0f - u) * (1.0f - u);
                        break;
                    }
                    case SfxType::Hit: {
                        float f = (220.0f * std::exp(-u * 14.0f) + 38.0f) * v.pitch;
                        v.phase += f * dt;
                        float sub = std::tanh(std::sin(v.phase * 6.283185f) * 2.4f) * std::exp(-u * 4.8f);
                        float crunch = next_noise() * std::exp(-u * 18.0f) * 0.78f;
                        float clang = std::sin(v.t * 6.283185f * 1180.0f * v.pitch) * std::exp(-u * 14.0f) * 0.35f;
                        s = (sub * 0.85f + crunch + clang);
                        break;
                    }
                    case SfxType::HeavyHit: {
                        float f = (195.0f * std::exp(-u * 11.5f) + 32.0f) * v.pitch;
                        v.phase += f * dt;
                        float sub = std::tanh(std::sin(v.phase * 6.283185f) * 3.4f) * std::exp(-u * 3.6f);
                        float crack = next_noise() * std::exp(-u * 22.0f) * 0.95f;
                        float steel = (std::sin(v.t * 6.283185f * 920.0f * v.pitch) * 0.42f +
                                       std::sin(v.t * 6.283185f * 1680.0f * v.pitch) * 0.28f) * std::exp(-u * 11.0f);
                        s = (sub * 0.95f + crack + steel);
                        break;
                    }
                    case SfxType::GroundSlam: {
                        float f = (128.0f * std::exp(-u * 8.5f) + 26.0f) * v.pitch;
                        v.phase += f * dt;
                        float boom = std::tanh(std::sin(v.phase * 6.283185f) * 3.8f) * std::exp(-u * 2.8f);
                        float shatter = next_noise() * (std::exp(-u * 16.0f) * 0.85f + std::exp(-u * 4.5f) * 0.32f);
                        float ring = std::sin(v.t * 6.283185f * 540.0f * v.pitch) * std::exp(-u * 8.0f) * 0.30f;
                        s = (boom * 1.05f + shatter + ring);
                        break;
                    }
                    case SfxType::GuardClang: {
                        float p = v.t * 6.283185f;
                        float metallic = (std::sin(p * 1340.0f * v.pitch) * 0.50f +
                                          std::sin(p * 2180.0f * v.pitch) * 0.38f +
                                          std::sin(p * 3310.0f * v.pitch) * 0.24f) * std::exp(-u * 9.5f);
                        float spark = next_noise() * std::exp(-u * 30.0f) * 0.55f;
                        s = metallic + spark;
                        break;
                    }
                    case SfxType::Parry: {
                        float f1 = 1580.0f * v.pitch, f2 = 2490.0f * v.pitch, f3 = 3720.0f * v.pitch;
                        float p = v.t * 6.283185f;
                        s = (std::sin(p * f1) * 0.55f + std::sin(p * f2) * 0.35f + std::sin(p * f3) * 0.25f) * std::exp(-u * 5.5f)
                          + next_noise() * std::exp(-u * 28.0f) * 0.5f;
                        break;
                    }
                    case SfxType::Dash: {
                        // 4-Layer Mario-Kart Super Nitro Boost:
                        // 1) Sub-bass sonic boom punch (185Hz -> 42Hz) on ignition
                        float boom_f = (185.0f * std::exp(-u * 16.0f) + 42.0f) * v.pitch;
                        v.phase += boom_f * dt;
                        float sub_boom = std::tanh(std::sin(v.phase * 6.283185f) * 3.2f) * std::exp(-u * 5.2f) * 0.92f;
                        // 2) Rising jet-turbine afterburner whoosh (260Hz -> 1240Hz)
                        float turb_f = (260.0f + 980.0f * std::pow(u, 0.55f)) * v.pitch;
                        v.phase2 += turb_f * dt;
                        float jet_env = std::sin(std::min(1.0f, u * 1.15f) * 3.14159f) * std::exp(-u * 1.4f);
                        float turbine = (std::sin(v.phase2 * 6.283185f) * 0.42f +
                                         std::sin(v.phase2 * 12.56637f) * 0.20f +
                                         next_noise() * 0.58f) * jet_env;
                        // 3) Joyful Mario-Kart ascending C-major9 turbo power chord (C5-E5-G5-D6)
                        float tp = v.t * 6.283185f * v.pitch;
                        float sweep = 1.0f + 0.16f * std::min(1.0f, u * 2.4f);
                        float chord = (std::sin(tp * 523.25f * sweep) * 0.34f +
                                       std::sin(tp * 659.25f * sweep) * 0.28f +
                                       std::sin(tp * 783.99f * sweep) * 0.24f +
                                       std::sin(tp * 1174.66f * sweep) * 0.18f) * std::exp(-u * 2.6f);
                        // 4) Glittering rainbow star shimmer tail
                        float sparkle = std::sin(tp * 2093.0f) * std::exp(-u * 4.2f) * (0.5f + 0.5f * std::sin(u * 48.0f)) * 0.22f;
                        s = sub_boom + turbine * 0.78f + chord * 0.82f + sparkle;
                        break;
                    }
                    case SfxType::Overdrive: {
                        float f = (90.0f + 620.0f * std::exp(-u * 5.0f)) * v.pitch;
                        v.phase += f * dt;
                        s = (std::sin(v.phase * 6.283185f) * 0.7f + std::sin(v.phase * 18.849f) * 0.3f + next_noise() * 0.3f) * std::exp(-u * 3.2f);
                        break;
                    }
                    case SfxType::Laser: {
                        float f = (1800.0f * std::exp(-u * 5.5f) + 220.0f) * v.pitch;
                        v.phase += f * dt;
                        s = ((std::fmod(v.phase, 1.0f) < 0.5f) ? 0.6f : -0.6f) * (1.0f - u);
                        break;
                    }
                    case SfxType::Hurt: {
                        float f = 110.0f * (1.0f - 0.4f * u);
                        v.phase += f * dt;
                        s = std::tanh((std::sin(v.phase * 6.283185f) + next_noise() * 0.5f) * 2.5f) * (1.0f - u);
                        break;
                    }
                    case SfxType::Pickup: {
                        float f = (u < 0.5f ? 660.0f : 990.0f) * v.pitch;
                        v.phase += f * dt;
                        s = std::sin(v.phase * 6.283185f) * (1.0f - u);
                        break;
                    }
                    case SfxType::Victory: {
                        float f = (u < 0.33f ? 440.0f : (u < 0.66f ? 554.37f : 659.25f));
                        v.phase += f * dt;
                        s = (std::sin(v.phase * 6.283185f) * 0.7f + std::sin(v.phase * 12.566f) * 0.3f) * std::exp(-u * 2.2f);
                        break;
                    }
                }
                s *= v.vol * 0.48f;
                float gl = std::sqrt(0.5f * (1.0f - v.pan));
                float gr = std::sqrt(0.5f * (1.0f + v.pan));
                L += s * gl;
                R += s * gr;
                v.t += dt;
            }

            // Warm analog mastering soft-clipper
            out[i * 2]     = std::tanh(L * 1.18f);
            out[i * 2 + 1] = std::tanh(R * 1.18f);
        }

        // Publish sample-accurate beat phase & beat index once per audio buffer!
        if (intensity > 0) {
            float bf = bgm_time_ / beat_sec;
            int bi = static_cast<int>(bf);
            beat_phase_.store(bf - static_cast<float>(bi), std::memory_order_relaxed);
            beat_index_.store(bi, std::memory_order_relaxed);
        }
    }

    ma_device device_{};
    bool started_ = false;
    float sample_rate_ = 48000.0f;
    std::atomic<bool> muted_{false};
    std::atomic<int> bgm_intensity_{1};
    std::atomic<float> custom_bpm_{0.0f};
    std::atomic<int> music_theme_{0};
    std::atomic<float> beat_phase_{0.0f};
    std::atomic<int> beat_index_{0};
    std::atomic<int> active_voices_{0};
    std::mutex mtx_;
    std::array<Voice, 28> voices_{};
    uint32_t rng_ = 0x12345678u;
    float rain_lp_l_ = 0.0f, rain_lp_r_ = 0.0f;
    float bgm_time_ = 0.0f;
    float bass_phase_ = 0.0f, bass_sub_phase_ = 0.0f, bass_lp_ = 0.0f;
    float kick_phase_ = 0.0f, kick_env_t_ = 1.0f;
    float snare_env_t_ = 1.0f, snare_hp_l_ = 0.0f, snare_hp_r_ = 0.0f, snare_prev_l_ = 0.0f, snare_prev_r_ = 0.0f;
    float hat_hp_ = 0.0f, hat_prev_ = 0.0f;
    float lead_phase_ = 0.0f, lead_phase2_ = 0.0f, lead_lp_l_ = 0.0f, lead_lp_r_ = 0.0f;
    float arp_phase_ = 0.0f;
    int last_kick_step_ = -1, last_snare_step_ = -1;
};

} // namespace adrenoforge
#endif
