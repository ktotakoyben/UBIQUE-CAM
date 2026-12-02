#pragma once
#include <obs-module.h>
#include <stdint.h>

#define UBIQUE_CAM_VERSION "1.0.0"

#ifdef __cplusplus
extern "C" {
#endif

enum ubique_mode {
    MODE_WEBCAM = 0,
    MODE_PNGTUBER = 1
};

enum png_bg_mode {
    BG_COLOR = 0,
    BG_IMAGE = 1,
    BG_BLUR_CAM = 2,
    BG_TRANSPARENT = 3
};

enum border_style_mode {
    BORDER_SOLID = 0,
    BORDER_GRADIENT = 1,
    BORDER_ANIM_GRADIENT = 2
};

enum transition_style_mode {
    TRANS_CROSSFADE = 0,
    TRANS_BLUR = 1,
    TRANS_GLITCH = 2,
    TRANS_CRT = 3
};

enum spec_layer_mode {
    SPEC_LAYER_OFF = 0,
    SPEC_LAYER_BEHIND_AVATAR = 1,
    SPEC_LAYER_OVERLAY = 2,
    SPEC_LAYER_BORDER = 3
};

enum spec_design_mode {
    SPEC_DESIGN_BARS = 0,
    SPEC_DESIGN_WAVE = 1,
    SPEC_DESIGN_MIRROR = 2,
    SPEC_DESIGN_LED = 3,
    SPEC_DESIGN_AURORA = 4,
    SPEC_DESIGN_DOTS = 5
};

enum ubique_voice_preset {
    VOICE_PRESET_PODCAST = 0,
    VOICE_PRESET_STREAM = 1,
    VOICE_PRESET_AIR = 2,
    VOICE_PRESET_NIGHT = 3,
    VOICE_PRESET_RADIO = 4
};

enum ubique_voice_fx {
    VOICE_FX_NONE = 0,
    VOICE_FX_RADIO = 1,
    VOICE_FX_HALL = 2,
    VOICE_FX_MEGAPHONE = 3
};

enum ubique_eq_band_type {
    EQ_BAND_HPF = 0,
    EQ_BAND_LOWSHELF = 1,
    EQ_BAND_BELL = 2,
    EQ_BAND_HIGHSHELF = 3
};

#define UBIQUE_EMOTION_COUNT 4
#define UBIQUE_PROP_COUNT 3
#define UBIQUE_EQ_BANDS 6
#define UBIQUE_VOICE_RTA_BINS 48

struct ubique_eq_band_cfg {
    int type;       // enum ubique_eq_band_type
    bool enabled;
    float freq;     // Hz
    float gain_db;  // -18..+18 dB (unused for HPF)
    float q;        // 0.4..6.0
};

struct ubique_cam_data;
struct ubique_voice_data;

// Video filter (UBIQUE CAM) API
obs_source_t *ubique_get_source(struct ubique_cam_data *filter);
float ubique_get_current_db(struct ubique_cam_data *filter);
bool ubique_is_talking(struct ubique_cam_data *filter);
float ubique_get_threshold_db(struct ubique_cam_data *filter);
int ubique_get_mode(struct ubique_cam_data *filter);
bool ubique_get_privacy_blur(struct ubique_cam_data *filter);
int ubique_get_active_emotion(struct ubique_cam_data *filter);
void ubique_get_target_base_size(struct ubique_cam_data *filter, uint32_t *w, uint32_t *h);
void ubique_get_spectrum_bands(struct ubique_cam_data *filter, float out_bands[32]);
void ubique_detach_all_audio(struct ubique_cam_data *filter);
void ubique_set_sms_overlay(struct ubique_cam_data *filter, const uint8_t *rgba,
                            uint32_t w, uint32_t h, float duration_sec,
                            int pos_mode, float scale);

// Audio filter (UBIQUE VOICE) API
extern struct obs_source_info ubique_voice_filter_info;
obs_source_t *ubique_voice_get_source(struct ubique_voice_data *v);
void ubique_voice_get_meters(struct ubique_voice_data *v, float *in_db, float *in_peak_db,
                             float *out_db, float *gr_db, bool *enabled, int *preset, int *fx);
void ubique_voice_get_rta(struct ubique_voice_data *v, float out_bins[UBIQUE_VOICE_RTA_BINS]);
void ubique_voice_set_rta_active(bool active);
void ubique_voice_get_eq_bands(struct ubique_voice_data *v, struct ubique_eq_band_cfg out_bands[UBIQUE_EQ_BANDS]);

// UI lifecycle & registration
void ubique_ui_register_filter(struct ubique_cam_data *filter);
void ubique_ui_unregister_filter(struct ubique_cam_data *filter);
void ubique_ui_register_voice(struct ubique_voice_data *voice);
void ubique_ui_unregister_voice(struct ubique_voice_data *voice);
void ubique_ui_open(struct ubique_cam_data *filter);
void ubique_ui_open_voice(struct ubique_voice_data *voice);
void ubique_ui_init_dock(void);
void ubique_ui_destroy_dock(void);

#ifdef __cplusplus
}
#endif
