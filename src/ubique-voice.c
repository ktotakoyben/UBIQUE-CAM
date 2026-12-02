#include "ubique-common.h"
#include <media-io/audio-io.h>
#include <util/threading.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define VOICE_MAX_CH 8
#define VOICE_RTA_N 512
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// Schroeder Hall Reverb delay line sizes (prime-ish at 48kHz)
#define COMB1_LEN 1559
#define COMB2_LEN 1699
#define COMB3_LEN 1861
#define COMB4_LEN 2027
#define AP1_LEN   241
#define AP2_LEN   557

struct biquad {
    float b0, b1, b2, a1, a2;
    float z1[VOICE_MAX_CH];
    float z2[VOICE_MAX_CH];
};

static void biquad_reset(struct biquad *bq)
{
    memset(bq->z1, 0, sizeof(bq->z1));
    memset(bq->z2, 0, sizeof(bq->z2));
}

static void biquad_set_identity(struct biquad *bq)
{
    bq->b0 = 1.0f; bq->b1 = 0.0f; bq->b2 = 0.0f;
    bq->a1 = 0.0f; bq->a2 = 0.0f;
}

static void biquad_calc_hpf(struct biquad *bq, float sr, float freq, float q)
{
    if (freq < 18.0f) freq = 18.0f;
    if (freq > sr * 0.45f) freq = sr * 0.45f;
    if (q < 0.3f) q = 0.3f;
    float w0 = 2.0f * (float)M_PI * freq / sr;
    float cw = cosf(w0);
    float alpha = sinf(w0) / (2.0f * q);
    float a0 = 1.0f + alpha;
    bq->b0 = ((1.0f + cw) * 0.5f) / a0;
    bq->b1 = (-(1.0f + cw)) / a0;
    bq->b2 = ((1.0f + cw) * 0.5f) / a0;
    bq->a1 = (-2.0f * cw) / a0;
    bq->a2 = (1.0f - alpha) / a0;
}

static void biquad_calc_lpf(struct biquad *bq, float sr, float freq, float q)
{
    if (freq < 40.0f) freq = 40.0f;
    if (freq > sr * 0.45f) freq = sr * 0.45f;
    if (q < 0.3f) q = 0.3f;
    float w0 = 2.0f * (float)M_PI * freq / sr;
    float cw = cosf(w0);
    float alpha = sinf(w0) / (2.0f * q);
    float a0 = 1.0f + alpha;
    bq->b0 = ((1.0f - cw) * 0.5f) / a0;
    bq->b1 = (1.0f - cw) / a0;
    bq->b2 = ((1.0f - cw) * 0.5f) / a0;
    bq->a1 = (-2.0f * cw) / a0;
    bq->a2 = (1.0f - alpha) / a0;
}

static void biquad_calc_bpf(struct biquad *bq, float sr, float freq, float q)
{
    if (freq < 40.0f) freq = 40.0f;
    if (freq > sr * 0.45f) freq = sr * 0.45f;
    if (q < 0.3f) q = 0.3f;
    float w0 = 2.0f * (float)M_PI * freq / sr;
    float cw = cosf(w0);
    float alpha = sinf(w0) / (2.0f * q);
    float a0 = 1.0f + alpha;
    bq->b0 = alpha / a0;
    bq->b1 = 0.0f;
    bq->b2 = -alpha / a0;
    bq->a1 = (-2.0f * cw) / a0;
    bq->a2 = (1.0f - alpha) / a0;
}

static void biquad_calc_peaking(struct biquad *bq, float sr, float freq, float q, float gain_db)
{
    if (fabsf(gain_db) < 0.05f) {
        biquad_set_identity(bq);
        return;
    }
    if (freq < 20.0f) freq = 20.0f;
    if (freq > sr * 0.45f) freq = sr * 0.45f;
    if (q < 0.3f) q = 0.3f;
    float A = powf(10.0f, gain_db / 40.0f);
    float w0 = 2.0f * (float)M_PI * freq / sr;
    float cw = cosf(w0);
    float alpha = sinf(w0) / (2.0f * q);
    float a0 = 1.0f + alpha / A;
    bq->b0 = (1.0f + alpha * A) / a0;
    bq->b1 = (-2.0f * cw) / a0;
    bq->b2 = (1.0f - alpha * A) / a0;
    bq->a1 = (-2.0f * cw) / a0;
    bq->a2 = (1.0f - alpha / A) / a0;
}

static void biquad_calc_lowshelf(struct biquad *bq, float sr, float freq, float q, float gain_db)
{
    if (fabsf(gain_db) < 0.05f) {
        biquad_set_identity(bq);
        return;
    }
    if (freq < 20.0f) freq = 20.0f;
    if (freq > sr * 0.45f) freq = sr * 0.45f;
    if (q < 0.35f) q = 0.35f;
    float A = powf(10.0f, gain_db / 40.0f);
    float w0 = 2.0f * (float)M_PI * freq / sr;
    float cw = cosf(w0);
    float sw = sinf(w0);
    float alpha = sw / (2.0f * q);
    float two_sqrtA_alpha = 2.0f * sqrtf(A) * alpha;
    float a0 = (A + 1.0f) + (A - 1.0f) * cw + two_sqrtA_alpha;
    bq->b0 = (A * ((A + 1.0f) - (A - 1.0f) * cw + two_sqrtA_alpha)) / a0;
    bq->b1 = (2.0f * A * ((A - 1.0f) - (A + 1.0f) * cw)) / a0;
    bq->b2 = (A * ((A + 1.0f) - (A - 1.0f) * cw - two_sqrtA_alpha)) / a0;
    bq->a1 = (-2.0f * ((A - 1.0f) + (A + 1.0f) * cw)) / a0;
    bq->a2 = ((A + 1.0f) + (A - 1.0f) * cw - two_sqrtA_alpha) / a0;
}

static void biquad_calc_highshelf(struct biquad *bq, float sr, float freq, float q, float gain_db)
{
    if (fabsf(gain_db) < 0.05f) {
        biquad_set_identity(bq);
        return;
    }
    if (freq < 20.0f) freq = 20.0f;
    if (freq > sr * 0.45f) freq = sr * 0.45f;
    if (q < 0.35f) q = 0.35f;
    float A = powf(10.0f, gain_db / 40.0f);
    float w0 = 2.0f * (float)M_PI * freq / sr;
    float cw = cosf(w0);
    float sw = sinf(w0);
    float alpha = sw / (2.0f * q);
    float two_sqrtA_alpha = 2.0f * sqrtf(A) * alpha;
    float a0 = (A + 1.0f) - (A - 1.0f) * cw + two_sqrtA_alpha;
    bq->b0 = (A * ((A + 1.0f) + (A - 1.0f) * cw + two_sqrtA_alpha)) / a0;
    bq->b1 = (-2.0f * A * ((A - 1.0f) + (A + 1.0f) * cw)) / a0;
    bq->b2 = (A * ((A + 1.0f) + (A - 1.0f) * cw - two_sqrtA_alpha)) / a0;
    bq->a1 = (2.0f * ((A - 1.0f) - (A + 1.0f) * cw)) / a0;
    bq->a2 = ((A + 1.0f) - (A - 1.0f) * cw - two_sqrtA_alpha) / a0;
}

static volatile long g_voice_rta_active = 0;

void ubique_voice_set_rta_active(bool active)
{
    os_atomic_set_long(&g_voice_rta_active, active ? 1 : 0);
}

static inline float flush_denormal(float x)
{
    if (!isfinite(x) || fabsf(x) < 1e-20f) return 0.0f;
    return x;
}

static inline float biquad_process(struct biquad *bq, int ch, float x)
{
    float y = flush_denormal(bq->b0 * x + bq->z1[ch]);
    bq->z1[ch] = flush_denormal(bq->b1 * x - bq->a1 * y + bq->z2[ch]);
    bq->z2[ch] = flush_denormal(bq->b2 * x - bq->a2 * y);
    return y;
}

static inline float db_to_lin(float db)
{
    return powf(10.0f, db * 0.05f);
}

static inline float lin_to_db(float lin)
{
    return (lin > 1e-6f) ? (20.0f * log10f(lin)) : -100.0f;
}

struct ubique_voice_data {
    obs_source_t *context;
    pthread_mutex_t mutex;

    float sample_rate;
    uint32_t channels;

    // Simple Mode parameters
    bool enabled;
    bool pro_mode;
    int preset;
    int fx_mode;
    float clean_amount;   // 0..1
    float tone_amount;    // 0..1
    float punch_amount;   // 0..1
    float noise_floor_db; // -70..-25 dB
    float voice_gain_db;  // -12..+18 dB

    // Pro Studio 6-Band Parametric EQ
    struct ubique_eq_band_cfg eq_cfg[UBIQUE_EQ_BANDS];
    struct biquad eq_bq[UBIQUE_EQ_BANDS];

    // Pro Studio Dynamics
    float pro_comp_thresh;   // -40..0 dB
    float pro_comp_ratio;    // 1..10
    float pro_comp_atk_ms;   // 1..60 ms
    float pro_comp_rel_ms;   // 20..400 ms
    float pro_comp_makeup;   // 0..18 dB
    float pro_gate_thresh;   // -70..-10 dB
    float pro_gate_range;    // -60..0 dB
    float pro_gate_hold_ms;  // 0..500 ms
    float pro_deess_freq;    // 4000..10000 Hz
    float pro_deess_amt;     // 0..1
    float pro_lim_ceil_db;   // -6..0 dB

    // FX filters & Schroeder Hall Reverb buffers
    struct biquad fx_hpf;
    struct biquad fx_lpf;
    struct biquad fx_peak;
    struct biquad deess_sc;

    float comb1[COMB1_LEN], comb2[COMB2_LEN], comb3[COMB3_LEN], comb4[COMB4_LEN];
    float comb_lp[4];
    int comb_idx[4];
    float ap1[AP1_LEN], ap2[AP2_LEN];
    int ap_idx[2];

    // Dynamic envelopes
    float gate_env;
    float gate_gain;
    float gate_hold_samples;
    float comp_env;
    float comp_gain;
    float deess_env;
    float lim_gain;

    // Live RTA 48-band logarithmic spectrum (30 Hz .. 18 kHz)
    float rta_ring[VOICE_RTA_N];
    uint32_t rta_pos;
    float rta_hann[VOICE_RTA_N];
    float rta_coeff[UBIQUE_VOICE_RTA_BINS];
    float rta_bins[UBIQUE_VOICE_RTA_BINS];
    uint32_t rta_frame_acc;

    // Live meters
    float meter_in_db;
    float meter_in_peak_db;
    float meter_out_db;
    float meter_gr_db;
};

static const int kDefaultEqTypes[UBIQUE_EQ_BANDS] = {
    EQ_BAND_HPF, EQ_BAND_LOWSHELF, EQ_BAND_BELL, EQ_BAND_BELL, EQ_BAND_BELL, EQ_BAND_HIGHSHELF
};
static const float kDefaultEqFreqs[UBIQUE_EQ_BANDS] = {
    85.0f, 130.0f, 340.0f, 1200.0f, 3400.0f, 10500.0f
};
static const float kDefaultEqGains[UBIQUE_EQ_BANDS] = {
    0.0f, 2.5f, -2.5f, 0.0f, 2.5f, 2.5f
};
static const float kDefaultEqQs[UBIQUE_EQ_BANDS] = {
    0.71f, 0.71f, 1.4f, 1.2f, 1.1f, 0.71f
};

static void voice_init_rta(struct ubique_voice_data *v)
{
    float sr = (v->sample_rate >= 8000.0f) ? v->sample_rate : 48000.0f;
    float f_min = 30.0f;
    float f_max = fminf(18000.0f, sr * 0.45f);
    for (int b = 0; b < UBIQUE_VOICE_RTA_BINS; b++) {
        float t = (float)b / (float)(UBIQUE_VOICE_RTA_BINS - 1);
        float freq = f_min * powf(f_max / f_min, t);
        float omega = 2.0f * (float)M_PI * freq / sr;
        v->rta_coeff[b] = 2.0f * cosf(omega);
    }
    const float inv_n = 1.0f / (float)VOICE_RTA_N;
    for (int i = 0; i < VOICE_RTA_N; i++) {
        v->rta_hann[i] = 0.5f * (1.0f - cosf(2.0f * (float)M_PI * (float)i * inv_n));
    }
}

static void voice_compute_rta_locked(struct ubique_voice_data *v)
{
    float windowed[VOICE_RTA_N];
    uint32_t pos = v->rta_pos;
    for (uint32_t i = 0; i < VOICE_RTA_N; i++) {
        uint32_t idx = (pos + i) & (VOICE_RTA_N - 1);
        windowed[i] = v->rta_ring[idx] * v->rta_hann[i];
    }
    const float inv_n = 1.0f / (float)VOICE_RTA_N;
    for (int b = 0; b < UBIQUE_VOICE_RTA_BINS; b++) {
        float coeff = v->rta_coeff[b];
        float s0 = 0.0f, s1 = 0.0f, s2 = 0.0f;
        for (uint32_t i = 0; i < VOICE_RTA_N; i++) {
            s0 = windowed[i] + coeff * s1 - s2;
            s2 = s1;
            s1 = s0;
        }
        float power = s1 * s1 + s2 * s2 - coeff * s1 * s2;
        if (power < 0.0f) power = 0.0f;
        float mag = sqrtf(power) * inv_n * 4.0f;
        float db = lin_to_db(mag);
        // Normalize -75..0 dB -> 0..1
        float norm = (db + 75.0f) / 75.0f;
        if (norm < 0.0f) norm = 0.0f;
        if (norm > 1.0f) norm = 1.0f;
        float k = (norm > v->rta_bins[b]) ? 0.55f : 0.22f;
        v->rta_bins[b] += (norm - v->rta_bins[b]) * k;
    }
}

static void voice_apply_band_biquad(struct biquad *bq, float sr, const struct ubique_eq_band_cfg *cfg)
{
    if (!cfg->enabled) {
        biquad_set_identity(bq);
        return;
    }
    switch (cfg->type) {
    case EQ_BAND_HPF:       biquad_calc_hpf(bq, sr, cfg->freq, cfg->q); break;
    case EQ_BAND_LOWSHELF:  biquad_calc_lowshelf(bq, sr, cfg->freq, cfg->q, cfg->gain_db); break;
    case EQ_BAND_HIGHSHELF: biquad_calc_highshelf(bq, sr, cfg->freq, cfg->q, cfg->gain_db); break;
    default:                biquad_calc_peaking(bq, sr, cfg->freq, cfg->q, cfg->gain_db); break;
    }
}

static void voice_recalc_filters_locked(struct ubique_voice_data *v)
{
    float sr = (v->sample_rate >= 8000.0f) ? v->sample_rate : 48000.0f;

    if (v->pro_mode) {
        for (int i = 0; i < UBIQUE_EQ_BANDS; i++) {
            voice_apply_band_biquad(&v->eq_bq[i], sr, &v->eq_cfg[i]);
        }
        biquad_calc_bpf(&v->deess_sc, sr, v->pro_deess_freq, 2.2f);
    } else {
        float t = v->tone_amount;
        float hpf_f = 85.0f, low_db = 0.0f, mud_db = 0.0f, pres_db = 0.0f, air_db = 0.0f;
        switch (v->preset) {
        case VOICE_PRESET_PODCAST:
            hpf_f = 80.0f;  low_db = 4.2f * t; mud_db = -3.2f * t; pres_db = 2.6f * t; air_db = 3.0f * t; break;
        case VOICE_PRESET_STREAM:
            hpf_f = 100.0f; low_db = 2.2f * t; mud_db = -3.8f * t; pres_db = 4.0f * t; air_db = 3.4f * t; break;
        case VOICE_PRESET_AIR:
            hpf_f = 85.0f;  low_db = 1.0f * t; mud_db = -2.0f * t; pres_db = 2.2f * t; air_db = 5.2f * t; break;
        case VOICE_PRESET_NIGHT:
            hpf_f = 75.0f;  low_db = 3.0f * t; mud_db = -2.4f * t; pres_db = 3.2f * t; air_db = 2.4f * t; break;
        case VOICE_PRESET_RADIO:
            hpf_f = 340.0f; low_db = -4.0f;    mud_db = 0.0f;      pres_db = 5.5f;     air_db = -6.0f;    break;
        default: break;
        }
        // Populate effective eq_cfg so Pro-Q3 preview reflects Simple Mode too
        struct ubique_eq_band_cfg eff[UBIQUE_EQ_BANDS] = {
            {EQ_BAND_HPF,       true,  hpf_f,    0.0f,    0.71f},
            {EQ_BAND_LOWSHELF,  true,  125.0f,   low_db,  0.71f},
            {EQ_BAND_BELL,      true,  340.0f,   mud_db,  1.35f},
            {EQ_BAND_BELL,      false, 1200.0f,  0.0f,    1.20f},
            {EQ_BAND_BELL,      true,  3300.0f,  pres_db, 1.10f},
            {EQ_BAND_HIGHSHELF, true,  10500.0f, air_db,  0.71f},
        };
        for (int i = 0; i < UBIQUE_EQ_BANDS; i++) {
            voice_apply_band_biquad(&v->eq_bq[i], sr, &eff[i]);
        }
        biquad_calc_bpf(&v->deess_sc, sr, 6800.0f, 2.2f);
    }

    // FX filter bank
    if (v->fx_mode == VOICE_FX_RADIO || (!v->pro_mode && v->preset == VOICE_PRESET_RADIO)) {
        biquad_calc_hpf(&v->fx_hpf, sr, 380.0f, 0.85f);
        biquad_calc_lpf(&v->fx_lpf, sr, 3000.0f, 0.90f);
        biquad_calc_peaking(&v->fx_peak, sr, 1800.0f, 1.5f, 5.0f);
    } else if (v->fx_mode == VOICE_FX_MEGAPHONE) {
        biquad_calc_hpf(&v->fx_hpf, sr, 620.0f, 1.1f);
        biquad_calc_lpf(&v->fx_lpf, sr, 2600.0f, 1.2f);
        biquad_calc_peaking(&v->fx_peak, sr, 1450.0f, 2.4f, 9.0f);
    } else {
        biquad_set_identity(&v->fx_hpf);
        biquad_set_identity(&v->fx_lpf);
        biquad_set_identity(&v->fx_peak);
    }
}

static inline float process_hall_reverb(struct ubique_voice_data *v, float in)
{
    const float fb = 0.78f;
    const float damp = 0.28f;
    float *bufs[4] = {v->comb1, v->comb2, v->comb3, v->comb4};
    const int lens[4] = {COMB1_LEN, COMB2_LEN, COMB3_LEN, COMB4_LEN};

    float sum = 0.0f;
    for (int k = 0; k < 4; k++) {
        int idx = v->comb_idx[k];
        float out = bufs[k][idx];
        v->comb_lp[k] = flush_denormal(out * (1.0f - damp) + v->comb_lp[k] * damp);
        bufs[k][idx] = flush_denormal(in + v->comb_lp[k] * fb);
        if (++idx >= lens[k]) idx = 0;
        v->comb_idx[k] = idx;
        sum += out;
    }
    float y = sum * 0.25f;

    // 2 All-pass diffusers
    int i1 = v->ap_idx[0];
    float b1 = v->ap1[i1];
    float y1 = -y + b1;
    v->ap1[i1] = y + b1 * 0.5f;
    if (++i1 >= AP1_LEN) i1 = 0;
    v->ap_idx[0] = i1;

    int i2 = v->ap_idx[1];
    float b2 = v->ap2[i2];
    float y2 = -y1 + b2;
    v->ap2[i2] = y1 + b2 * 0.5f;
    if (++i2 >= AP2_LEN) i2 = 0;
    v->ap_idx[1] = i2;

    return y2;
}

obs_source_t *ubique_voice_get_source(struct ubique_voice_data *v)
{
    return v ? v->context : NULL;
}

void ubique_voice_get_meters(struct ubique_voice_data *v, float *in_db, float *in_peak_db,
                             float *out_db, float *gr_db, bool *enabled, int *preset, int *fx)
{
    if (!v) {
        if (in_db) *in_db = -100.0f;
        if (in_peak_db) *in_peak_db = -100.0f;
        if (out_db) *out_db = -100.0f;
        if (gr_db) *gr_db = 0.0f;
        if (enabled) *enabled = false;
        if (preset) *preset = VOICE_PRESET_PODCAST;
        if (fx) *fx = VOICE_FX_NONE;
        return;
    }
    pthread_mutex_lock(&v->mutex);
    if (in_db) *in_db = v->meter_in_db;
    if (in_peak_db) *in_peak_db = v->meter_in_peak_db;
    if (out_db) *out_db = v->meter_out_db;
    if (gr_db) *gr_db = v->meter_gr_db;
    if (enabled) *enabled = v->enabled;
    if (preset) *preset = v->preset;
    if (fx) *fx = v->fx_mode;
    pthread_mutex_unlock(&v->mutex);
}

void ubique_voice_get_rta(struct ubique_voice_data *v, float out_bins[UBIQUE_VOICE_RTA_BINS])
{
    if (!out_bins) return;
    if (!v) {
        memset(out_bins, 0, sizeof(float) * UBIQUE_VOICE_RTA_BINS);
        return;
    }
    pthread_mutex_lock(&v->mutex);
    memcpy(out_bins, v->rta_bins, sizeof(float) * UBIQUE_VOICE_RTA_BINS);
    pthread_mutex_unlock(&v->mutex);
}

void ubique_voice_get_eq_bands(struct ubique_voice_data *v, struct ubique_eq_band_cfg out_bands[UBIQUE_EQ_BANDS])
{
    if (!out_bands) return;
    if (!v) {
        for (int i = 0; i < UBIQUE_EQ_BANDS; i++) {
            out_bands[i].type = kDefaultEqTypes[i];
            out_bands[i].enabled = true;
            out_bands[i].freq = kDefaultEqFreqs[i];
            out_bands[i].gain_db = kDefaultEqGains[i];
            out_bands[i].q = kDefaultEqQs[i];
        }
        return;
    }
    pthread_mutex_lock(&v->mutex);
    memcpy(out_bands, v->eq_cfg, sizeof(v->eq_cfg));
    pthread_mutex_unlock(&v->mutex);
}

static const char *voice_get_name(void *unused)
{
    UNUSED_PARAMETER(unused);
    return obs_module_text("UbiqueVoiceFilter");
}

static void voice_update(void *data, obs_data_t *settings)
{
    struct ubique_voice_data *v = data;
    pthread_mutex_lock(&v->mutex);
    v->enabled        = obs_data_get_bool(settings, "voice_enabled");
    v->pro_mode       = obs_data_get_bool(settings, "voice_pro_mode");
    v->preset         = (int)obs_data_get_int(settings, "voice_preset");
    v->fx_mode        = (int)obs_data_get_int(settings, "voice_fx");
    v->clean_amount   = fminf(fmaxf((float)obs_data_get_double(settings, "voice_clean") / 100.0f, 0.0f), 1.0f);
    v->tone_amount    = fminf(fmaxf((float)obs_data_get_double(settings, "voice_tone") / 100.0f, 0.0f), 1.0f);
    v->punch_amount   = fminf(fmaxf((float)obs_data_get_double(settings, "voice_punch") / 100.0f, 0.0f), 1.0f);
    v->noise_floor_db = fminf(fmaxf((float)obs_data_get_double(settings, "voice_noise_floor"), -80.0f), -10.0f);
    v->voice_gain_db  = fminf(fmaxf((float)obs_data_get_double(settings, "voice_gain_db"), -24.0f), 24.0f);

    for (int i = 0; i < UBIQUE_EQ_BANDS; i++) {
        char key[32];
        v->eq_cfg[i].type = kDefaultEqTypes[i];
        snprintf(key, sizeof(key), "eq_%d_en", i);
        v->eq_cfg[i].enabled = obs_data_get_bool(settings, key);
        snprintf(key, sizeof(key), "eq_%d_freq", i);
        v->eq_cfg[i].freq = (float)obs_data_get_double(settings, key);
        snprintf(key, sizeof(key), "eq_%d_gain", i);
        v->eq_cfg[i].gain_db = (float)obs_data_get_double(settings, key);
        snprintf(key, sizeof(key), "eq_%d_q", i);
        v->eq_cfg[i].q = (float)obs_data_get_double(settings, key);
    }

    v->pro_comp_thresh = (float)obs_data_get_double(settings, "pro_comp_thresh");
    v->pro_comp_ratio  = (float)obs_data_get_double(settings, "pro_comp_ratio");
    v->pro_comp_atk_ms = (float)obs_data_get_double(settings, "pro_comp_atk_ms");
    v->pro_comp_rel_ms = (float)obs_data_get_double(settings, "pro_comp_rel_ms");
    v->pro_comp_makeup = (float)obs_data_get_double(settings, "pro_comp_makeup");
    v->pro_gate_thresh = (float)obs_data_get_double(settings, "pro_gate_thresh");
    v->pro_gate_range  = (float)obs_data_get_double(settings, "pro_gate_range");
    v->pro_gate_hold_ms= (float)obs_data_get_double(settings, "pro_gate_hold_ms");
    v->pro_deess_freq  = (float)obs_data_get_double(settings, "pro_deess_freq");
    v->pro_deess_amt   = fminf(fmaxf((float)obs_data_get_double(settings, "pro_deess_amt") / 100.0f, 0.0f), 1.0f);
    v->pro_lim_ceil_db = fminf(fmaxf((float)obs_data_get_double(settings, "pro_lim_ceil_db"), -12.0f), 0.0f);

    voice_recalc_filters_locked(v);
    pthread_mutex_unlock(&v->mutex);
}

static void *voice_create(obs_data_t *settings, obs_source_t *context)
{
    struct ubique_voice_data *v = bzalloc(sizeof(struct ubique_voice_data));
    pthread_mutex_init(&v->mutex, NULL);
    v->context = context;
    v->sample_rate = 48000.0f;
    v->channels = 2;
    v->gate_gain = 1.0f;
    v->comp_gain = 1.0f;
    v->lim_gain = 1.0f;
    v->meter_in_db = -100.0f;
    v->meter_in_peak_db = -100.0f;
    v->meter_out_db = -100.0f;
    v->meter_gr_db = 0.0f;

    audio_t *audio = obs_get_audio();
    if (audio) {
        uint32_t sr = audio_output_get_sample_rate(audio);
        if (sr >= 8000 && sr <= 192000) v->sample_rate = (float)sr;
        v->channels = (uint32_t)audio_output_get_channels(audio);
        if (v->channels > VOICE_MAX_CH) v->channels = VOICE_MAX_CH;
        if (v->channels == 0) v->channels = 1;
    }

    voice_init_rta(v);
    for (int i = 0; i < UBIQUE_EQ_BANDS; i++) biquad_reset(&v->eq_bq[i]);
    biquad_reset(&v->fx_hpf);
    biquad_reset(&v->fx_lpf);
    biquad_reset(&v->fx_peak);
    biquad_reset(&v->deess_sc);

    voice_update(v, settings);
    ubique_ui_register_voice(v);
    return v;
}

static void voice_destroy(void *data)
{
    struct ubique_voice_data *v = data;
    ubique_ui_unregister_voice(v);
    pthread_mutex_destroy(&v->mutex);
    bfree(v);
}

static struct obs_audio_data *voice_filter_audio(void *data, struct obs_audio_data *audio)
{
    struct ubique_voice_data *v = data;
    if (!audio || audio->frames == 0 || !audio->data[0]) return audio;

    uint32_t frames = audio->frames;
    uint32_t ch_count = 0;
    float *ch_ptrs[VOICE_MAX_CH];
    for (uint32_t c = 0; c < VOICE_MAX_CH; c++) {
        if (audio->data[c]) ch_ptrs[ch_count++] = (float *)audio->data[c];
        else break;
    }
    if (ch_count == 0) return audio;

    pthread_mutex_lock(&v->mutex);
    bool enabled = v->enabled;
    bool pro = v->pro_mode;
    int preset = v->preset;
    int fx = v->fx_mode;
    float clean = v->clean_amount;
    float tone = v->tone_amount;
    float punch = v->punch_amount;
    float sr = v->sample_rate;

    // Input RMS & Peak + feed RTA ring buffer ONLY when Studio UI is visible
    const bool rta_on = (os_atomic_load_long(&g_voice_rta_active) != 0);
    double in_sum_sq = 0.0;
    float in_peak = 0.0f;
    for (uint32_t i = 0; i < frames; i++) {
        float mono = ch_ptrs[0][i];
        if (ch_count > 1) mono = 0.5f * (mono + ch_ptrs[1][i]);
        in_sum_sq += (double)mono * (double)mono;
        float a = fabsf(mono);
        if (a > in_peak) in_peak = a;

        if (rta_on) {
            v->rta_ring[v->rta_pos] = mono;
            v->rta_pos = (v->rta_pos + 1) & (VOICE_RTA_N - 1);
        }
    }
    if (rta_on) {
        v->rta_frame_acc += frames;
        if (v->rta_frame_acc >= 512) {
            v->rta_frame_acc = 0;
            voice_compute_rta_locked(v);
        }
    }

    float in_rms = (float)sqrt(in_sum_sq / (double)frames);
    float in_db = lin_to_db(in_rms);
    float in_peak_db = lin_to_db(in_peak);

    if (!enabled) {
        v->meter_in_db = in_db;
        v->meter_in_peak_db = in_peak_db;
        v->meter_out_db = in_db;
        v->meter_gr_db = 0.0f;
        pthread_mutex_unlock(&v->mutex);
        return audio;
    }

    // Dynamics parameters (Simple vs Pro Studio)
    float gate_thresh_db    = pro ? v->pro_gate_thresh : (v->noise_floor_db + 4.0f + clean * 12.0f);
    float gate_max_atten_db = pro ? v->pro_gate_range  : (-30.0f * clean);
    bool  gate_active       = pro ? (gate_max_atten_db < -0.5f) : (clean > 0.01f);
    float gate_atk          = 1.0f - expf(-1.0f / (0.004f * sr));
    float gate_rel          = 1.0f - expf(-1.0f / (0.140f * sr));
    float gate_hold_max     = (pro ? (v->pro_gate_hold_ms / 1000.0f) : 0.160f) * sr;

    float comp_thresh_db = pro ? v->pro_comp_thresh : ((preset == VOICE_PRESET_NIGHT) ? (-26.0f - punch * 6.0f) : (-18.0f - punch * 8.0f));
    float comp_ratio     = pro ? fmaxf(v->pro_comp_ratio, 1.0f) : (1.5f + punch * 3.5f);
    float comp_atk       = 1.0f - expf(-1.0f / ((pro ? fmaxf(v->pro_comp_atk_ms, 0.5f) / 1000.0f : 0.008f) * sr));
    float comp_rel       = 1.0f - expf(-1.0f / ((pro ? fmaxf(v->pro_comp_rel_ms, 10.0f) / 1000.0f : 0.110f) * sr));
    float makeup_db      = pro ? (v->pro_comp_makeup + v->voice_gain_db)
                               : (punch * ((preset == VOICE_PRESET_NIGHT) ? 8.5f : 5.5f) + v->voice_gain_db);
    float makeup_lin     = db_to_lin(makeup_db);

    float deess_amt      = pro ? v->pro_deess_amt : punch;
    float deess_thresh   = db_to_lin(-22.0f);
    float deess_rel      = 1.0f - expf(-1.0f / (0.040f * sr));

    float lim_ceil       = db_to_lin(pro ? v->pro_lim_ceil_db : -1.0f);
    float lim_rel        = 1.0f - expf(-1.0f / (0.060f * sr));

    bool is_radio = (fx == VOICE_FX_RADIO) || (!pro && preset == VOICE_PRESET_RADIO);
    bool is_mega  = (fx == VOICE_FX_MEGAPHONE);
    bool is_hall  = (fx == VOICE_FX_HALL);

    double out_sum_sq = 0.0;
    float max_gr_db = 0.0f;

    for (uint32_t i = 0; i < frames; i++) {
        // 1. HPF (Band 0) first for clean rumble-free gate detection
        float mono_det = 0.0f;
        for (uint32_t c = 0; c < ch_count; c++) {
            float x = biquad_process(&v->eq_bq[0], (int)c, ch_ptrs[c][i]);
            ch_ptrs[c][i] = x;
            mono_det += fabsf(x);
        }
        mono_det /= (float)ch_count;

        // 2. Soft Downward Expander / Noise Gate
        if (gate_active) {
            if (mono_det > v->gate_env) v->gate_env += (mono_det - v->gate_env) * gate_atk;
            else v->gate_env += (mono_det - v->gate_env) * gate_rel;

            float env_db = lin_to_db(v->gate_env);
            float target_g = 1.0f;
            if (env_db >= gate_thresh_db) {
                v->gate_hold_samples = gate_hold_max;
                target_g = 1.0f;
            } else if (v->gate_hold_samples > 0.0f) {
                v->gate_hold_samples -= 1.0f;
                target_g = 1.0f;
            } else {
                float diff = gate_thresh_db - env_db;
                float atten_db = -diff * (pro ? 2.2f : (1.2f + clean * 1.4f));
                if (atten_db < gate_max_atten_db) atten_db = gate_max_atten_db;
                target_g = db_to_lin(atten_db);
            }
            float g_coeff = (target_g > v->gate_gain) ? gate_atk : gate_rel;
            v->gate_gain += (target_g - v->gate_gain) * g_coeff;
        } else {
            v->gate_gain = 1.0f;
        }

        // 3. 5 remaining EQ bands + Optional Saturation / Radio / Megaphone FX
        float mono_eq = 0.0f;
        float peak_ch_eq = 0.0f;
        float sc_sib = 0.0f;
        for (uint32_t c = 0; c < ch_count; c++) {
            float x = ch_ptrs[c][i] * v->gate_gain;
            for (int b = 1; b < UBIQUE_EQ_BANDS; b++) {
                x = biquad_process(&v->eq_bq[b], (int)c, x);
            }
            if (is_radio) {
                x = biquad_process(&v->fx_hpf, (int)c, x);
                x = biquad_process(&v->fx_lpf, (int)c, x);
                x = biquad_process(&v->fx_peak, (int)c, x);
                x = tanhf(x * 2.5f) * 0.65f;
            } else if (is_mega) {
                x = biquad_process(&v->fx_hpf, (int)c, x);
                x = biquad_process(&v->fx_lpf, (int)c, x);
                x = biquad_process(&v->fx_peak, (int)c, x);
                x = tanhf(x * 4.2f) * 0.58f;
            } else if (!pro && tone > 0.1f) {
                float drive = 1.0f + tone * 0.32f;
                x = tanhf(x * drive) / drive;
            }
            sc_sib += fabsf(biquad_process(&v->deess_sc, (int)c, x));
            ch_ptrs[c][i] = x;
            float ax = fabsf(x);
            mono_eq += ax;
            if (ax > peak_ch_eq) peak_ch_eq = ax;
        }
        mono_eq /= (float)ch_count;
        sc_sib /= (float)ch_count;

        // 4. De-Esser
        if (sc_sib > v->deess_env) v->deess_env = sc_sib;
        else v->deess_env += (sc_sib - v->deess_env) * deess_rel;
        float deess_g = 1.0f;
        if (v->deess_env > deess_thresh && deess_amt > 0.05f) {
            float over = v->deess_env / deess_thresh;
            deess_g = 1.0f / (1.0f + (over - 1.0f) * (0.5f * deess_amt));
            if (deess_g < 0.42f) deess_g = 0.42f;
        }

        // 5. Compressor
        if (mono_eq > v->comp_env) v->comp_env += (mono_eq - v->comp_env) * comp_atk;
        else v->comp_env += (mono_eq - v->comp_env) * comp_rel;
        float c_db = lin_to_db(v->comp_env);
        float gr_db = 0.0f;
        if ((pro ? (comp_ratio > 1.05f) : (punch > 0.01f)) && c_db > comp_thresh_db) {
            float over_db = c_db - comp_thresh_db;
            gr_db = over_db * (1.0f - 1.0f / comp_ratio);
        }
        float target_cg = db_to_lin(-gr_db);
        float c_coeff = (target_cg < v->comp_gain) ? comp_atk : comp_rel;
        v->comp_gain += (target_cg - v->comp_gain) * c_coeff;

        // 6. Brickwall Scream Limiter (true per-channel peak so 1-channel XLR interfaces never clip +6 dB)
        float pre_gain = v->comp_gain * deess_g * makeup_lin;
        float peak_after = peak_ch_eq * pre_gain;
        float target_lim = (peak_after > lim_ceil) ? (lim_ceil / peak_after) : 1.0f;
        if (target_lim < v->lim_gain) v->lim_gain = target_lim;
        else v->lim_gain += (target_lim - v->lim_gain) * lim_rel;

        float total_g = pre_gain * v->lim_gain;
        float total_gr = -lin_to_db(v->comp_gain * v->lim_gain);
        if (total_gr > max_gr_db) max_gr_db = total_gr;

        // 7. Optional Hall Reverb FX (applied post-dynamics for epic tail)
        float rev_wet = 0.0f;
        if (is_hall) {
            float mono_post = ch_ptrs[0][i] * total_g;
            if (ch_count > 1) mono_post = 0.5f * (mono_post + ch_ptrs[1][i] * total_g);
            rev_wet = process_hall_reverb(v, mono_post);
        }

        float out_mono = 0.0f;
        for (uint32_t c = 0; c < ch_count; c++) {
            float y = ch_ptrs[c][i] * total_g;
            if (is_hall) y = y * 0.72f + rev_wet * 0.48f;
            if (y > 0.98f) y = 0.98f;
            if (y < -0.98f) y = -0.98f;
            ch_ptrs[c][i] = y;
            out_mono += y;
        }
        out_mono /= (float)ch_count;
        out_sum_sq += (double)out_mono * (double)out_mono;
    }

    float out_rms = (float)sqrt(out_sum_sq / (double)frames);
    v->meter_in_db = in_db;
    v->meter_in_peak_db = in_peak_db;
    v->meter_out_db = lin_to_db(out_rms);
    v->meter_gr_db = max_gr_db;
    pthread_mutex_unlock(&v->mutex);

    return audio;
}

static void voice_get_defaults(obs_data_t *settings)
{
    obs_data_set_default_bool(settings, "voice_enabled", true);
    obs_data_set_default_bool(settings, "voice_pro_mode", false);
    obs_data_set_default_int(settings, "voice_preset", VOICE_PRESET_PODCAST);
    obs_data_set_default_int(settings, "voice_fx", VOICE_FX_NONE);
    obs_data_set_default_double(settings, "voice_clean", 45.0);
    obs_data_set_default_double(settings, "voice_tone", 65.0);
    obs_data_set_default_double(settings, "voice_punch", 55.0);
    obs_data_set_default_double(settings, "voice_noise_floor", -54.0);
    obs_data_set_default_double(settings, "voice_gain_db", 0.0);

    for (int i = 0; i < UBIQUE_EQ_BANDS; i++) {
        char key[32];
        snprintf(key, sizeof(key), "eq_%d_en", i);   obs_data_set_default_bool(settings, key, i != 3);
        snprintf(key, sizeof(key), "eq_%d_freq", i); obs_data_set_default_double(settings, key, kDefaultEqFreqs[i]);
        snprintf(key, sizeof(key), "eq_%d_gain", i); obs_data_set_default_double(settings, key, kDefaultEqGains[i]);
        snprintf(key, sizeof(key), "eq_%d_q", i);    obs_data_set_default_double(settings, key, kDefaultEqQs[i]);
    }

    obs_data_set_default_double(settings, "pro_comp_thresh", -22.0);
    obs_data_set_default_double(settings, "pro_comp_ratio", 3.5);
    obs_data_set_default_double(settings, "pro_comp_atk_ms", 8.0);
    obs_data_set_default_double(settings, "pro_comp_rel_ms", 120.0);
    obs_data_set_default_double(settings, "pro_comp_makeup", 3.5);
    obs_data_set_default_double(settings, "pro_gate_thresh", -46.0);
    obs_data_set_default_double(settings, "pro_gate_range", -24.0);
    obs_data_set_default_double(settings, "pro_gate_hold_ms", 150.0);
    obs_data_set_default_double(settings, "pro_deess_freq", 6800.0);
    obs_data_set_default_double(settings, "pro_deess_amt", 50.0);
    obs_data_set_default_double(settings, "pro_lim_ceil_db", -1.0);
}

static bool voice_open_ui_cb(obs_properties_t *props, obs_property_t *prop, void *data)
{
    UNUSED_PARAMETER(props);
    UNUSED_PARAMETER(prop);
    ubique_ui_open_voice((struct ubique_voice_data *)data);
    return false;
}

static obs_properties_t *voice_get_properties(void *data)
{
    obs_properties_t *props = obs_properties_create();
    obs_properties_add_bool(props, "voice_enabled", obs_module_text("VoiceEnabled"));
    obs_property_t *pr = obs_properties_add_list(
        props, "voice_preset", obs_module_text("VoicePreset"),
        OBS_COMBO_TYPE_LIST, OBS_COMBO_FORMAT_INT);
    obs_property_list_add_int(pr, "Подкаст / Радио", VOICE_PRESET_PODCAST);
    obs_property_list_add_int(pr, "Стрим / Игры", VOICE_PRESET_STREAM);
    obs_property_list_add_int(pr, "Воздух (Clean Air)", VOICE_PRESET_AIR);
    obs_property_list_add_int(pr, "Тихий / Ночной", VOICE_PRESET_NIGHT);
    obs_property_list_add_int(pr, "Рация (Lo-Fi)", VOICE_PRESET_RADIO);
    obs_properties_add_button2(props, "open_voice_ui", obs_module_text("OpenSettingsBtn"),
                               voice_open_ui_cb, data);
    return props;
}

struct obs_source_info ubique_voice_filter_info = {
    .id             = "ubique_voice_filter",
    .type           = OBS_SOURCE_TYPE_FILTER,
    .output_flags   = OBS_SOURCE_AUDIO,
    .get_name       = voice_get_name,
    .create         = voice_create,
    .destroy        = voice_destroy,
    .update         = voice_update,
    .get_defaults   = voice_get_defaults,
    .get_properties = voice_get_properties,
    .filter_audio   = voice_filter_audio,
};
