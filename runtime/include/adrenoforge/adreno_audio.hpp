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

// Official miniaudio v0.11.21 (MIT-0) Multi-Voice Mixer on Native Android AAudio Backend
// Supports low-latency stereo spatial panning, soft-clipping limiter, dynamic BGM & KOF impact SFX!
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
        Victory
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
    int active_voice_count() const { return active_voices_.load(std::memory_order_relaxed); }
    const char* backend_name() const { return started_ ? ma_get_backend_name(device_.pContext->backend) : "inactive"; }

    void trigger_sfx(const std::string& id, float vol, float pitch, float pan = 0.0f) {
        SfxType tp = SfxType::Slash;
        float dur = 0.16f;
        if (id.find("parry") != std::string::npos)         { tp = SfxType::Parry;      dur = 0.42f; }
        else if (id.find("ground_slam") != std::string::npos){ tp = SfxType::GroundSlam; dur = 0.44f; }
        else if (id.find("hit_heavy") != std::string::npos){ tp = SfxType::HeavyHit;   dur = 0.30f; }
        else if (id.find("guard_clang") != std::string::npos){ tp = SfxType::GuardClang; dur = 0.28f; }
        else if (id.find("overdrive") != std::string::npos){ tp = SfxType::Overdrive;  dur = 0.58f; }
        else if (id.find("dash") != std::string::npos)     { tp = SfxType::Dash;       dur = 0.18f; }
        else if (id.find("hit") != std::string::npos)      { tp = SfxType::Hit;        dur = 0.20f; }
        else if (id.find("laser") != std::string::npos)    { tp = SfxType::Laser;      dur = 0.24f; }
        else if (id.find("hurt") != std::string::npos)     { tp = SfxType::Hurt;       dur = 0.26f; }
        else if (id.find("pickup") != std::string::npos)   { tp = SfxType::Pickup;     dur = 0.28f; }
        else if (id.find("victory") != std::string::npos)  { tp = SfxType::Victory;    dur = 0.75f; }
        else                                               { tp = SfxType::Slash;      dur = 0.15f; }

        std::lock_guard<std::mutex> lk(mtx_);
        for (auto& v : voices_) {
            if (!v.active) {
                v = {true, tp, 0.0f, dur, std::clamp(vol, 0.1f, 1.0f), std::clamp(pitch, 0.5f, 2.0f), std::clamp(pan, -0.85f, 0.85f), 0.0f};
                return;
            }
        }
        voices_[0] = {true, tp, 0.0f, dur, std::clamp(vol, 0.1f, 1.0f), std::clamp(pitch, 0.5f, 2.0f), std::clamp(pan, -0.85f, 0.85f), 0.0f};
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
        const float step_sec = 60.0f / (bpm * 4.0f);
        static constexpr float bass_notes[16] = {
            73.42f, 73.42f, 110.0f, 73.42f, 87.31f, 87.31f, 110.0f, 98.00f,
            65.41f, 65.41f, 98.00f, 65.41f, 82.41f, 87.31f, 98.00f, 110.0f
        };
        static constexpr float lead_notes[8] = {
            293.66f, 349.23f, 440.00f, 523.25f, 440.00f, 392.00f, 349.23f, 329.63f
        };

        std::lock_guard<std::mutex> lk(mtx_);
        int live_v = 0;
        for (const auto& v : voices_) if (v.active) ++live_v;
        active_voices_.store(live_v, std::memory_order_relaxed);

        for (int32_t i = 0; i < frames; ++i) {
            // 1. Stereo rain bed
            float n = next_noise();
            rain_lp_l_ += 0.06f * (n - rain_lp_l_);
            rain_lp_r_ += 0.055f * (next_noise() - rain_lp_r_);
            float L = rain_lp_l_ * 0.055f;
            float R = rain_lp_r_ * 0.055f;

            // 2. Dark Synthwave BGM
            if (intensity > 0) {
                bgm_time_ += dt;
                int step = static_cast<int>(bgm_time_ / step_sec);
                float step_t = std::fmod(bgm_time_, step_sec) / step_sec;
                float bfreq = bass_notes[step & 15];
                bass_phase_ += bfreq * dt;
                if (bass_phase_ > 1.0f) bass_phase_ -= 1.0f;
                float saw = (bass_phase_ * 2.0f - 1.0f);
                float env = std::exp(-step_t * 4.2f);
                float bass = saw * env * 0.11f;

                float kick = 0.0f;
                if ((step & 3) == 0 && step_t < 0.75f) {
                    float kf = 135.0f * std::exp(-step_t * 14.0f) + 44.0f;
                    kick_phase_ += kf * dt;
                    kick = std::sin(kick_phase_ * 6.283185f) * std::exp(-step_t * 7.5f) * 0.16f;
                } else {
                    kick_phase_ = 0.0f;
                }

                float lead = 0.0f;
                if (intensity >= 2) {
                    float lf = lead_notes[(step >> 1) & 7];
                    lead_phase_ += lf * dt;
                    if (lead_phase_ > 1.0f) lead_phase_ -= 1.0f;
                    lead = (lead_phase_ < 0.5f ? 1.0f : -1.0f) * std::exp(-step_t * 5.0f) * 0.045f;
                }
                L += bass + kick + lead * 0.85f;
                R += bass + kick + lead * 1.15f;
            }

            // 3. Active Combat SFX Voices with Stereo Panning
            for (auto& v : voices_) {
                if (!v.active) continue;
                float u = v.t / v.dur;
                if (u >= 1.0f) { v.active = false; continue; }
                float s = 0.0f;
                switch (v.type) {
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
                        // Visceral KOF / Tekken punch-to-flesh sub-bass cannon (195->32Hz) + bone-crack snap + steel ring!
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
                        // Seismic Earth-Breaker concrete crater slam (128->26Hz sub drop + gravel rumble + metallic shock)!
                        float f = (128.0f * std::exp(-u * 8.5f) + 26.0f) * v.pitch;
                        v.phase += f * dt;
                        float boom = std::tanh(std::sin(v.phase * 6.283185f) * 3.8f) * std::exp(-u * 2.8f);
                        float shatter = next_noise() * (std::exp(-u * 16.0f) * 0.85f + std::exp(-u * 4.5f) * 0.32f);
                        float ring = std::sin(v.t * 6.283185f * 540.0f * v.pitch) * std::exp(-u * 8.0f) * 0.30f;
                        s = (boom * 1.05f + shatter + ring);
                        break;
                    }
                    case SfxType::GuardClang: {
                        // Crisp high-tension riot shield metallic deflect clang!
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
                        float f = (420.0f + 980.0f * (1.0f - u)) * v.pitch;
                        v.phase += f * dt;
                        s = (next_noise() * 0.65f + std::sin(v.phase * 6.283185f) * 0.35f) * std::sin(u * 3.14159f);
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
                s *= v.vol * 0.46f;
                float gl = std::sqrt(0.5f * (1.0f - v.pan));
                float gr = std::sqrt(0.5f * (1.0f + v.pan));
                L += s * gl;
                R += s * gr;
                v.t += dt;
            }

            // Soft-clipping analog limiter
            out[i * 2]     = std::tanh(L * 1.05f);
            out[i * 2 + 1] = std::tanh(R * 1.05f);
        }
    }

    ma_device device_{};
    bool started_ = false;
    float sample_rate_ = 48000.0f;
    std::atomic<bool> muted_{false};
    std::atomic<int> bgm_intensity_{1};
    std::atomic<float> custom_bpm_{0.0f};
    std::atomic<int> active_voices_{0};
    std::mutex mtx_;
    std::array<Voice, 24> voices_{};
    uint32_t rng_ = 0x12345678u;
    float rain_lp_l_ = 0.0f, rain_lp_r_ = 0.0f;
    float bgm_time_ = 0.0f, bass_phase_ = 0.0f, kick_phase_ = 0.0f, lead_phase_ = 0.0f;
};

} // namespace adrenoforge
#endif
