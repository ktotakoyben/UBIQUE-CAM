#include "ubique-transition.h"

#include <obs-module.h>
#include <graphics/graphics.h>
#include <util/platform.h>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
static SRWLOCK g_cfg_lock = SRWLOCK_INIT;
#define CFG_LOCK()   AcquireSRWLockExclusive(&g_cfg_lock)
#define CFG_UNLOCK() ReleaseSRWLockExclusive(&g_cfg_lock)
#else
#include <pthread.h>
static pthread_mutex_t g_cfg_lock = PTHREAD_MUTEX_INITIALIZER;
#define CFG_LOCK()   pthread_mutex_lock(&g_cfg_lock)
#define CFG_UNLOCK() pthread_mutex_unlock(&g_cfg_lock)
#endif

#include <math.h>
#include <string.h>

static bool g_cfg_inited = false;
static uint32_t g_cfg_seq = 1;
static ubique_transition_cfg_t g_cfg = {
    .mode = 0,
    .sub_style = 0,
    .bar_style = 0,
    .duration_ms = 900,
    .bg_rgb = 0x0D1017,
    .accent_rgb = 0x38BDF8,
    .blur_strength = 1.0f,
    .rgb_split = 0.45f,
    .ray_count = 14,
    .ray_spin = 0.8f,
    .logo_scale = 1.0f,
    .logo_path = "",
    .bg_path = ""
};

void ubique_transition_get_config(ubique_transition_cfg_t *out)
{
    if (!out) return;
    CFG_LOCK();
    *out = g_cfg;
    CFG_UNLOCK();
}

void ubique_transition_set_config(const ubique_transition_cfg_t *cfg)
{
    if (!cfg) return;
    CFG_LOCK();
    g_cfg = *cfg;
    g_cfg_inited = true;
    g_cfg_seq++;
    CFG_UNLOCK();
}

struct ubique_transition_data {
    obs_source_t *source;
    gs_effect_t *effect;

    gs_eparam_t *p_tex_a;
    gs_eparam_t *p_tex_b;
    gs_eparam_t *p_logo_tex;
    gs_eparam_t *p_bg_tex;
    gs_eparam_t *p_t;
    gs_eparam_t *p_aspect;
    gs_eparam_t *p_mode;
    gs_eparam_t *p_sub_style;
    gs_eparam_t *p_bar_style;
    gs_eparam_t *p_bg_color;
    gs_eparam_t *p_accent_color;
    gs_eparam_t *p_blur_strength;
    gs_eparam_t *p_rgb_split;
    gs_eparam_t *p_ray_count;
    gs_eparam_t *p_ray_spin;
    gs_eparam_t *p_logo_scale;
    gs_eparam_t *p_logo_aspect;
    gs_eparam_t *p_has_logo;
    gs_eparam_t *p_has_bg_tex;

    ubique_transition_cfg_t local_cfg;
    uint32_t local_seq;

    gs_texture_t *dummy_tex;
    gs_texture_t *logo_tex;
    uint32_t logo_w;
    uint32_t logo_h;
    char loaded_logo_path[512];

    gs_texture_t *bg_tex;
    char loaded_bg_path[512];
};

static const char *tr_get_name(void *unused)
{
    UNUSED_PARAMETER(unused);
    return "UBIQUE Transition";
}

static void tr_reload_tex(gs_texture_t **tex, uint32_t *out_w, uint32_t *out_h, char *loaded_path, const char *new_path)
{
    if (strcmp(loaded_path, new_path) == 0) return;

    if (*tex) {
        gs_texture_destroy(*tex);
        *tex = NULL;
    }
    if (out_w) *out_w = 0;
    if (out_h) *out_h = 0;
    loaded_path[0] = '\0';

    if (!new_path || !new_path[0]) return;
    if (!os_file_exists(new_path)) return;

    gs_texture_t *t = gs_texture_create_from_file(new_path);
    if (t) {
        *tex = t;
        if (out_w) *out_w = gs_texture_get_width(t);
        if (out_h) *out_h = gs_texture_get_height(t);
        strncpy(loaded_path, new_path, 511);
        loaded_path[511] = '\0';
    }
}

static void tr_sync_cfg_on_gpu(struct ubique_transition_data *d)
{
    uint32_t seq;
    ubique_transition_cfg_t snap;
    CFG_LOCK();
    seq = g_cfg_seq;
    snap = g_cfg;
    CFG_UNLOCK();

    if (seq != d->local_seq) {
        d->local_cfg = snap;
        d->local_seq = seq;
        tr_reload_tex(&d->logo_tex, &d->logo_w, &d->logo_h, d->loaded_logo_path, d->local_cfg.logo_path);
        tr_reload_tex(&d->bg_tex, NULL, NULL, d->loaded_bg_path, d->local_cfg.bg_path);
    }
}

static void *tr_create(obs_data_t *settings, obs_source_t *source)
{
    UNUSED_PARAMETER(settings);
    struct ubique_transition_data *d = bzalloc(sizeof(struct ubique_transition_data));
    d->source = source;
    d->local_seq = 0;

    char *eff_path = obs_module_file("effects/ubique_transition.effect");
    if (eff_path) {
        obs_enter_graphics();
        uint32_t zero_px = 0;
        const uint8_t *px_ptr = (const uint8_t *)&zero_px;
        d->dummy_tex = gs_texture_create(1, 1, GS_RGBA, 1, &px_ptr, 0);
        char *err = NULL;
        d->effect = gs_effect_create_from_file(eff_path, &err);
        if (!d->effect) {
            blog(LOG_ERROR, "[ubique-transition] Failed to compile effect: %s", err ? err : "unknown");
            bfree(err);
        } else {
            d->p_tex_a         = gs_effect_get_param_by_name(d->effect, "tex_a");
            d->p_tex_b         = gs_effect_get_param_by_name(d->effect, "tex_b");
            d->p_logo_tex      = gs_effect_get_param_by_name(d->effect, "logo_tex");
            d->p_bg_tex        = gs_effect_get_param_by_name(d->effect, "bg_tex");
            d->p_t             = gs_effect_get_param_by_name(d->effect, "t");
            d->p_aspect        = gs_effect_get_param_by_name(d->effect, "aspect");
            d->p_mode          = gs_effect_get_param_by_name(d->effect, "mode");
            d->p_sub_style     = gs_effect_get_param_by_name(d->effect, "sub_style");
            d->p_bar_style     = gs_effect_get_param_by_name(d->effect, "bar_style");
            d->p_bg_color      = gs_effect_get_param_by_name(d->effect, "bg_color");
            d->p_accent_color  = gs_effect_get_param_by_name(d->effect, "accent_color");
            d->p_blur_strength = gs_effect_get_param_by_name(d->effect, "blur_strength");
            d->p_rgb_split     = gs_effect_get_param_by_name(d->effect, "rgb_split");
            d->p_ray_count     = gs_effect_get_param_by_name(d->effect, "ray_count");
            d->p_ray_spin      = gs_effect_get_param_by_name(d->effect, "ray_spin");
            d->p_logo_scale    = gs_effect_get_param_by_name(d->effect, "logo_scale");
            d->p_logo_aspect   = gs_effect_get_param_by_name(d->effect, "logo_aspect");
            d->p_has_logo      = gs_effect_get_param_by_name(d->effect, "has_logo");
            d->p_has_bg_tex    = gs_effect_get_param_by_name(d->effect, "has_bg_tex");
        }
        tr_sync_cfg_on_gpu(d);
        obs_leave_graphics();
        bfree(eff_path);
    }

    return d;
}

static void tr_destroy(void *data)
{
    struct ubique_transition_data *d = data;
    if (!d) return;

    obs_enter_graphics();
    if (d->logo_tex) {
        gs_texture_destroy(d->logo_tex);
        d->logo_tex = NULL;
    }
    if (d->bg_tex) {
        gs_texture_destroy(d->bg_tex);
        d->bg_tex = NULL;
    }
    if (d->dummy_tex) {
        gs_texture_destroy(d->dummy_tex);
        d->dummy_tex = NULL;
    }
    if (d->effect) {
        gs_effect_destroy(d->effect);
        d->effect = NULL;
    }
    obs_leave_graphics();

    bfree(d);
}

static void tr_callback(void *data, gs_texture_t *a, gs_texture_t *b, float t, uint32_t cx, uint32_t cy)
{
    struct ubique_transition_data *d = data;
    if (!d || !d->effect || cx == 0 || cy == 0) return;
    if (!a && !b) return;
    if (!a) a = b;
    if (!b) b = a;

    tr_sync_cfg_on_gpu(d);

    const bool prev_srgb = gs_framebuffer_srgb_enabled();
    gs_enable_framebuffer_srgb(true);

    gs_effect_set_texture_srgb(d->p_tex_a, a);
    gs_effect_set_texture_srgb(d->p_tex_b, b);
    gs_effect_set_texture_srgb(d->p_logo_tex, d->logo_tex ? d->logo_tex : d->dummy_tex);
    gs_effect_set_texture_srgb(d->p_bg_tex, d->bg_tex ? d->bg_tex : d->dummy_tex);

    float aspect = (cy > 0) ? ((float)cx / (float)cy) : (16.0f / 9.0f);
    gs_effect_set_float(d->p_t, t);
    gs_effect_set_float(d->p_aspect, aspect);
    gs_effect_set_int(d->p_mode, d->local_cfg.mode);
    gs_effect_set_int(d->p_sub_style, d->local_cfg.sub_style);
    gs_effect_set_int(d->p_bar_style, d->local_cfg.bar_style);

    struct vec4 bg_v, acc_v;
    uint32_t bg = d->local_cfg.bg_rgb;
    uint32_t ac = d->local_cfg.accent_rgb;
    vec4_set(&bg_v, ((bg >> 16) & 0xFF) / 255.0f, ((bg >> 8) & 0xFF) / 255.0f, (bg & 0xFF) / 255.0f, 1.0f);
    vec4_set(&acc_v, ((ac >> 16) & 0xFF) / 255.0f, ((ac >> 8) & 0xFF) / 255.0f, (ac & 0xFF) / 255.0f, 1.0f);
    gs_effect_set_vec4(d->p_bg_color, &bg_v);
    gs_effect_set_vec4(d->p_accent_color, &acc_v);

    gs_effect_set_float(d->p_blur_strength, d->local_cfg.blur_strength);
    gs_effect_set_float(d->p_rgb_split, d->local_cfg.rgb_split);
    gs_effect_set_float(d->p_ray_count, (float)d->local_cfg.ray_count);
    gs_effect_set_float(d->p_ray_spin, d->local_cfg.ray_spin);
    gs_effect_set_float(d->p_logo_scale, d->local_cfg.logo_scale);

    float l_asp = 1.0f;
    if (d->logo_tex && d->logo_h > 0) {
        l_asp = (float)d->logo_w / (float)d->logo_h;
    }
    gs_effect_set_float(d->p_logo_aspect, l_asp);
    gs_effect_set_int(d->p_has_logo, d->logo_tex ? 1 : 0);
    gs_effect_set_int(d->p_has_bg_tex, d->bg_tex ? 1 : 0);

    const char *tech = "LoadingStinger";
    if (d->local_cfg.mode == 1) tech = "WhipBlur";
    else if (d->local_cfg.mode == 2) tech = "LogoRays";

    while (gs_effect_loop(d->effect, tech)) {
        gs_draw_sprite(NULL, 0, cx, cy);
    }

    gs_enable_framebuffer_srgb(prev_srgb);
}

static void tr_video_render(void *data, gs_effect_t *effect)
{
    UNUSED_PARAMETER(effect);
    struct ubique_transition_data *d = data;
    obs_transition_video_render(d->source, tr_callback);
}

static float mix_a(void *data, float t)
{
    UNUSED_PARAMETER(data);
    return 1.0f - t;
}

static float mix_b(void *data, float t)
{
    UNUSED_PARAMETER(data);
    return t;
}

static bool tr_audio_render(void *data, uint64_t *ts_out, struct obs_source_audio_mix *audio,
                            uint32_t mixers, size_t channels, size_t sample_rate)
{
    struct ubique_transition_data *d = data;
    return obs_transition_audio_render(d->source, ts_out, audio, mixers, channels, sample_rate, mix_a, mix_b);
}

static struct obs_source_info ubique_transition_info = {
    .id           = UBIQUE_TRANSITION_ID,
    .type         = OBS_SOURCE_TYPE_TRANSITION,
    .get_name     = tr_get_name,
    .create       = tr_create,
    .destroy      = tr_destroy,
    .video_render = tr_video_render,
    .audio_render = tr_audio_render,
};

void ubique_transition_register(void)
{
    obs_register_source(&ubique_transition_info);
}
