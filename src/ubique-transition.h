#pragma once

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define UBIQUE_TRANSITION_ID "ubique_transition"

typedef struct ubique_transition_cfg {
    int mode;               // 0 = Loading Stinger, 1 = Whip Blur, 2 = Logo Rays
    int sub_style;          // Loading: 0=Noir,1=CyberGrid,2=NeonGrad,3=CustomBG | Whip: 0=L,1=R,2=U,3=D
    int bar_style;          // Loading bar: 0=Smooth Pill, 1=Segments, 2=Cyber Hatch
    int duration_ms;        // Recommended OBS transition duration (300..2500 ms)
    uint32_t bg_rgb;        // 0xRRGGBB
    uint32_t accent_rgb;    // 0xRRGGBB
    float blur_strength;    // 0.2..2.0
    float rgb_split;        // 0.0..1.0
    int ray_count;          // 8..24
    float ray_spin;         // -2.0..2.0
    float logo_scale;       // 0.4..1.6
    char logo_path[512];
    char bg_path[512];
} ubique_transition_cfg_t;

void ubique_transition_register(void);
void ubique_transition_get_config(ubique_transition_cfg_t *out);
void ubique_transition_set_config(const ubique_transition_cfg_t *cfg);

#ifdef __cplusplus
}
#endif
