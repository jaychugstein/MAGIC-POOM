/* MAGIC POOM BALL: the part that doesn't touch any hardware. A twenty-sided die floats in dark liquid behind
   a round window. SPDX-License-Identifier: MIT. By Jay Chugstein. */
#ifndef MAGIC_CORE_H
#define MAGIC_CORE_H
#include <stdbool.h>
#include <stdint.h>

#define MG_W 128
#define MG_H 64
#define MG_LEDS 9
#define MG_TW 72            /* the picture on each face */
#define MG_TH 64
#define MG_BUBS 44
#define MG_SPECKS 14

enum { MG_A = 0, MG_B, MG_UP, MG_DOWN, MG_LEFT, MG_RIGHT };
enum { MG_YES = 0, MG_MAYBE, MG_NO, MG_HINT };
enum { MS_FLAT = 0, MS_TITLE, MS_TURN, MS_IN };

typedef struct { uint8_t px[MG_TH][MG_TW / 8]; uint8_t id, mood; bool down; } mg_face_t;
typedef struct { float x, y, r, vx, vy, age, life; } mg_bub_t;

typedef struct {
    uint8_t fb[MG_W * MG_H / 8];
    uint8_t leds[MG_LEDS][3];
    uint16_t tone; uint8_t loud;         /* what the buzzer should be doing now. 0 is quiet */
    bool quit, save_dirty, no_chip, mute;      /* save_dirty: something worth saving has changed */

    /* which way the chip sits: learned from how it's held, so it can't come out sideways */
    int8_t out, up; int8_t votes[4]; bool up_known;      /* up: 0 +x, 1 -x, 2 +y, 3 -y */

    float down[3], lin[3], lin_hi, gyro[3];      /* screen directions: right, down, into the ball */
    float zero[2], bias[3], sum[5], was[3], flat_s, done_s, state_s; uint16_t sum_n; bool still;      /* lying flat, to learn what level is */
    bool primed;
    float energy; float calm_s, stir_s, over_s;

    float R[3][3], w[3], liquid[3];      /* how the die is turned, how fast it's turning, and the liquid */
    float p[3], v[3];                    /* where its middle is: p[2] is how deep */
    float way[4], hand[3];               /* how it's being shaken: across, up and down, in and out, twisted */
    float calm, stirred;                       /* 0 to 1: light gets further in while it's being shaken */
    float tip[2]; bool crisp, touching; int front;
    bool shaken, dealt, rising, shown, resting; float rise_s, shown_s, sink_s;
    mg_face_t face[20]; uint8_t recent[12], recent_i; uint8_t answer, mood;

    mg_bub_t bub[MG_BUBS]; float speck[MG_SPECKS][3]; float air[2], airv[2]; float spawn;

    float eye[4], eye_s, dead_s; uint8_t winks;      /* the thing in the ball */
    uint8_t screen; float turn_s, spin[2], spinv[2], t;
    uint32_t now, b_ms, toast_ms; char toast[14]; uint32_t rnd;
    float snd_s, snd_len, snd_a, snd_b, snd_wob; uint8_t snd_v; float snd_wait; float snd2_a, snd2_b, snd2_len, snd2_in, snd2_wob; uint8_t snd2_v;
    float mix;
} mg_t;

void mg_init(mg_t *g, uint32_t seed, uint32_t now_ms);
void mg_motion(mg_t *g, const float acc_g[3], const float gyro_dps[3]);   /* straight from the chip */
void mg_press(mg_t *g, uint8_t button, uint32_t now_ms);
void mg_tick(mg_t *g, float dt, uint32_t now_ms);
int mg_answer_count(void);
const char *mg_answer_text(int i);
#endif
