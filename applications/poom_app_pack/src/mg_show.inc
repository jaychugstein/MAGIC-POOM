/* ---------------------------------------------------------------- the show */
static void toast(mg_t *g, const char *s) { size_t n = strlen(s); if (n > 13) n = 13; memcpy(g->toast, s, n); g->toast[n] = 0; g->toast_ms = g->now + 1300; }

void mg_init(mg_t *g, uint32_t seed, uint32_t now_ms)
{
    const bool mute = g->mute, known = g->up_known; const int8_t up = g->up;
    tables(); make_window(); memset(g, 0, sizeof(*g)); g->rnd = seed | 1U; g->now = now_ms; g->mute = mute; g->out = 1; g->up = known ? up : 2; g->up_known = known;
    for (int k = 0; k < 3; ++k) g->R[k][k] = 1;
    const float w[3] = {rs(g) * 3, rs(g) * 3, rs(g) * 3}; turn_by(g->R, w, 1);
    g->p[2] = (SIDE * 0.7557613f) + 115; g->front = -1; memset(g->recent, 255, sizeof(g->recent));
    for (int i = 0; i < MG_SPECKS; ++i) { g->speck[i][0] = rs(g) * 56; g->speck[i][1] = rs(g) * 31; g->speck[i][2] = rf(g); }
    hint(g, 0); g->down[1] = 0.7f; g->down[2] = 0.7f; g->spin[0] = -2.6f;
}
/* the chip can be mounted any way round. Out of the screen is whichever way was up when it was opened, and
   the top of the screen is whichever edge people keep higher while they read it */
static void learn(mg_t *g, const float a[3])
{
    if (g->screen == MS_TITLE && absf(a[2]) > 0.5f && !g->sum_n && g->t < 60) g->out = a[2] > 0 ? 1 : -1;
    const bool reading = (g->screen <= MS_TITLE && g->flat_s <= 0) || (g->shown && g->shown_s > 0.6f);
    if (!reading || g->energy > 0.1f) return;
    const float x = absf(a[0]), y = absf(a[1]); const int way = x > y ? (a[0] > 0 ? 0 : 1) : (a[1] > 0 ? 2 : 3);
    if ((x > y ? x : y) < 0.3f || (x > y ? y : x) > 0.6f * (x > y ? x : y)) return;
    for (int i = 0; i < 4; ++i) { int v = g->votes[i] + (i == way ? 2 : -1); g->votes[i] = (int8_t)(v < 0 ? 0 : (v > 120 ? 120 : v)); }
    if (way != g->up && g->votes[way] > (g->up_known ? 110 : 16) && g->votes[way] > g->votes[g->up]) { g->up = (int8_t)way; g->primed = false; g->save_dirty = true; }
    if (!g->up_known && g->votes[way] > 60) { g->up_known = true; g->save_dirty = true; }
}
/* lying flat and still for a moment: that's level, and that's not turning */
static void level(mg_t *g, const float a[3], const float d[3])
{
    const float r = sqrtf((a[0] * a[0]) + (a[1] * a[1])), j = absf(d[0] - g->was[0]) + absf(d[1] - g->was[1]) + absf(d[2] - g->was[2]);
    for (int k = 0; k < 3; ++k) g->was[k] = d[k];
    g->still = r < 0.14f && absf(a[2]) > 0.8f && absf(a[2]) < 1.2f && j < 5 && absf(d[0]) + absf(d[1]) + absf(d[2]) < 45;
    if (g->done_s > 0) return;
    if (!g->still) { g->flat_s = 0; g->sum_n = 0; memset(g->sum, 0, sizeof(g->sum)); return; }
    g->sum[0] += a[0]; g->sum[1] += a[1]; for (int k = 0; k < 3; ++k) g->sum[2 + k] += d[k];
    ++g->sum_n; g->out = a[2] > 0 ? 1 : -1;
}
void mg_motion(mg_t *g, const float raw[3], const float turn[3])
{
    if (g->screen == MS_FLAT) level(g, raw, turn);
    const float a[3] = {raw[0] - g->zero[0], raw[1] - g->zero[1], raw[2]}, d[3] = {turn[0] - g->bias[0], turn[1] - g->bias[1], turn[2] - g->bias[2]};
    learn(g, a);
    float U[3] = {0, 0, 0}, O[3] = {0, 0, (float)g->out}, Rt[3]; U[g->up >> 1] = (g->up & 1) ? -1.0f : 1.0f; cross3(U, O, Rt);
    const float s[3] = {dot3(a, Rt), -dot3(a, U), -dot3(a, O)};
    g->gyro[0] = dot3(d, Rt); g->gyro[1] = -dot3(d, U); g->gyro[2] = -dot3(d, O);
    /* the chip feels the hand holding it up, so down is the other way */
    if (!g->primed) { for (int k = 0; k < 3; ++k) g->down[k] = -s[k]; g->primed = true; }
    float m = 0;
    for (int k = 0; k < 3; ++k) { g->down[k] += (-s[k] - g->down[k]) * 0.09f; g->lin[k] = s[k] + g->down[k]; m += g->lin[k] * g->lin[k]; }
    m = sqrtf(m); if (m > g->lin_hi) g->lin_hi = m;
}
static void open_up(mg_t *g) { if (g->screen == MS_TITLE) { g->dead_s = 0; g->eye[0] = 1; g->eye[1] = 0; g->screen = MS_TURN; g->turn_s = 0; sound(g, 262, 139, 0.6f, 5, 44); } }
void mg_press(mg_t *g, uint8_t b, uint32_t now)
{
    g->now = now;
    if (b == MG_B) { if (now - g->b_ms < 1600 && g->b_ms) { g->quit = true; return; } g->b_ms = now; toast(g, "B AGAIN: EXIT"); return; }
    if (b == MG_UP || b == MG_DOWN) { g->mute = !g->mute; g->save_dirty = true; toast(g, g->mute ? "SOUND OFF" : "SOUND ON"); return; }
    if (g->screen == MS_FLAT) { if (b == MG_A) { g->screen = MS_TITLE; g->state_s = 0; } return; }
    if (g->screen == MS_TITLE) { open_up(g); return; }
    if (g->screen == MS_IN && b == MG_A) { g->energy = 0.75f; g->lin_hi = 1.6f; }      /* a shake, for when you can't */
}
static float ease(float x) { x = clampf(x, 0, 1); return x * x * (3 - (2 * x)); }

static void lights(mg_t *g, float dt)
{
    static const float mood[4][3] = {{10, 235, 60}, {255, 130, 0}, {255, 12, 20}, {20, 60, 255}};
    const float st = clampf(g->energy * 1.3f, 0, 1); float want = 0; if (g->shown && g->mood != MG_HINT && g->screen == MS_IN) want = 1;
    g->mix += (want - g->mix) * clampf(dt * (want > 0 ? 3 : 9), 0, 1);
    for (int i = 0; i < MG_LEDS; ++i) {
        const float ph = (float)i / MG_LEDS * 6.2832f, a = 0.5f + (0.5f * sinf((g->t * 0.9f) + ph)), b = 0.5f + (0.5f * sinf((g->t * 2.3f) - (ph * 2)));
        float c[3] = {40 * a * b, 25 + (70 * b), 110 + (120 * a)};
        if (g->rising) { const float k = clampf(g->rise_s * 0.6f, 0, 1), pulse = 0.5f + (0.5f * sinf((g->rise_s * g->rise_s * 5) + ph)); c[0] += 120 * k * pulse; c[2] = 90 + (165 * pulse); }
        if (st > 0.05f && rf(g) < st * 0.5f) { c[0] = 150 * rf(g); c[1] = 190 * rf(g); c[2] = 255; }
        const float br = g->mood < 3 ? 0.35f + (0.4f * a) + (g->shown_s < 0.9f ? (0.9f - g->shown_s) * 0.35f : 0) : 0, dim = g->screen == MS_IN ? (g->shown_s > 30 && g->shown ? 0.4f : 1) : (g->dead_s > 0 ? 0.06f : 0.7f);
        for (int k = 0; k < 3; ++k) { const float v = ((c[k] * (1 - g->mix)) + (mood[g->mood < 3 ? g->mood : 3][k] * br * g->mix)) * dim; g->leds[i][k] = (uint8_t)clampf(v, 0, 255); }
    }
}
static void inside(mg_t *g)
{
    for (int i = 0; i < MG_SPECKS; ++i) { const int x = 64 + (int)g->speck[i][0], y = 32 + (int)g->speck[i][1]; if (in_win(x, y) && sinf((g->t * 1.1f) + ((float)i * 1.9f)) > -0.5f) dot_(g->fb, x, y, true); }
    if (g->screen == MS_IN && absf(g->air[0]) + absf(g->air[1]) > 12 && !(g->shown && absf(g->air[0]) < 22)) { const int x = 64 + (int)g->air[0], y = 32 + (int)g->air[1]; ring_(g->fb, x, y, 5, true); if (in_win(x - 2, y - 2)) { dot_(g->fb, x - 2, y - 2, true); dot_(g->fb, x - 1, y - 3, true); dot_(g->fb, x - 3, y - 1, true); } }
    for (int i = 0; i < MG_BUBS; i += 2) if (g->bub[i].life > 0) ring_(g->fb, 64 + (int)g->bub[i].x, 32 + (int)g->bub[i].y, (int)g->bub[i].r, true);       /* half are behind it */
    if (g->crisp) {
        float T[3][3]; flat_on(g, g->front, T); float p[3] = {floorf(g->p[0] + 0.5f), 0, SIDE * 0.7557613f};
        p[1] = floorf(g->p[1] + 0.5f); draw_die(g, (const float (*)[3])T, p);
    } else draw_die(g, (const float (*)[3])g->R, g->p);
    for (int i = 1; i < MG_BUBS; i += 2) {
        const mg_bub_t *b = &g->bub[i]; if (b->life <= 0) continue; const int x = 64 + (int)b->x, y = 32 + (int)b->y, r = (int)b->r; if (g->crisp && r < 1) continue;
        for (int Y = -r; Y <= r; ++Y) for (int X = -r; X <= r; ++X) if ((X * X) + (Y * Y) <= (r * r) && in_win(x + X, y + Y)) dot_(g->fb, x + X, y + Y, false);
        ring_(g->fb, x, y, r, true);
    }
    draw_window(g->fb);
}
/* ---- "lay me flat" ---- */
static bool flat_(mg_t *g, float dt)
{
    const float ax = clampf(-g->down[0] * 2.2f, -1, 1) * 17, ay = clampf(-g->down[1] * 2.2f, -1, 1) * 17, r = sqrtf((ax * ax) + (ay * ay)), k = r > 17 ? 17 / r : 1;
    g->airv[0] += ((((ax * k) - g->air[0]) * 60) - (g->airv[0] * 8)) * dt; g->airv[1] += ((((ay * k) - g->air[1]) * 60) - (g->airv[1] * 8)) * dt;
    for (int i = 0; i < 2; ++i) g->air[i] += g->airv[i] * dt;
    if (g->done_s > 0) { g->done_s += dt; return g->done_s > 0.9f; }
    if (g->still) g->flat_s += dt;
    if (g->flat_s < 1.3f || g->sum_n < 20) return false;
    const float n = 1.0f / (float)g->sum_n; g->zero[0] = g->sum[0] * n; g->zero[1] = g->sum[1] * n; for (int i = 0; i < 3; ++i) g->bias[i] = g->sum[2 + i] * n;
    g->done_s = 0.01f; sound(g, 220, 247, 0.16f, 0, 40); return false;
}
static void draw_flat(mg_t *g)
{
    const int cx = 32, cy = 32; const bool done = g->done_s > 0; const float k = done ? 1 : clampf(g->flat_s / 1.3f, 0, 1);
    ring_(g->fb, cx, cy, 25, false); ring_(g->fb, cx, cy, 9, false);
    for (int i = -24; i <= 24; ++i) if ((i & 1) && (i < -9 || i > 9)) { dot_(g->fb, cx + i, cy, true); dot_(g->fb, cx, cy + i, true); }
    for (int i = 0; i < 180; ++i) if ((float)i < k * 180) { const float a = ((float)i * 0.0349066f) - 1.5708f, c = cosf(a), s = sinf(a); dot_(g->fb, cx + (int)floorf((c * 28) + 0.5f), cy + (int)floorf((s * 28) + 0.5f), true); dot_(g->fb, cx + (int)floorf((c * 29) + 0.5f), cy + (int)floorf((s * 29) + 0.5f), true); }
    const int x = cx + (int)floorf(g->air[0] + 0.5f), y = cy + (int)floorf(g->air[1] + 0.5f);
    for (int Y = -6; Y <= 6; ++Y) for (int X = -6; X <= 6; ++X) { const int q = (X * X) + (Y * Y); if (q <= 42) dot_(g->fb, x + X, y + Y, q <= 30 && !(X <= -1 && X >= -3 && Y == -3) && !(X == -3 && Y == -2)); }
    if (done) { text_(g->fb, "GOT", 77, 15, 2, true); text_(g->fb, "IT", 86, 34, 2, true); return; }
    text_(g->fb, "LAY ME", 77, 12, 1, true); text_(g->fb, "FLAT", 72, 23, 2, true); text_(g->fb, g->flat_s > 0 ? "HOLD STILL" : "A: SKIP", g->flat_s > 0 ? 69 : 78, 46, 1, true);
}
void mg_tick(mg_t *g, float dt, uint32_t now)
{
    dt = clampf(dt, 0.005f, 0.08f); if (g->no_chip) for (int k = 0; k < 3; ++k) g->lin[k] = g->gyro[k] = 0;      /* don't keep pushing on an old reading */
    g->now = now; g->t += dt; g->state_s += dt; memset(g->fb, 0, sizeof(g->fb));
    if (g->screen == MS_IN) { for (int i = 0; i < 2; ++i) float_(g, dt * 0.5f); }
    else {
        const float tw = sqrtf(dot3(g->gyro, g->gyro)) / 57.3f; g->energy += ((clampf(g->lin_hi - 0.25f, 0, 2) * 2) + (clampf(tw - 3, 0, 8) * 0.1f) - (g->energy * 2.4f)) * dt; g->lin_hi *= expf(-dt * 14);
        if (g->energy > 0.36f && g->state_s > 1.0f) open_up(g);
        if (g->screen == MS_FLAT && (g->no_chip ? g->t > 0.2f : flat_(g, dt))) { g->screen = MS_TITLE; g->state_s = 0; g->energy = 0; }
    }
    if (g->screen == MS_FLAT) draw_flat(g);
    else if (g->screen == MS_TITLE) {
        /* it rolls around to show its 8, then leans as the POOM does */
        const float tx = clampf(-g->down[0] * 1.1f, -0.8f, 0.8f) + (sinf(g->t * 0.9f) * 0.16f), ty = clampf((g->down[1] - 0.6f) * 0.7f, -0.5f, 0.5f) + (sinf(g->t * 0.7f) * 0.08f);
        g->spinv[0] += (((tx - g->spin[0]) * 9) - (g->spinv[0] * 3.2f)) * dt; g->spinv[1] += (((ty - g->spin[1]) * 9) - (g->spinv[1] * 3.2f)) * dt;
        g->spin[0] += g->spinv[0] * dt; g->spin[1] += g->spinv[1] * dt;
        /* now and then the 8 blinks, and it isn't an 8 for a moment. It looks where the POOM leans */
        g->eye_s += dt; const float c = g->eye_s - (g->winks ? 5.5f : 2.0f), hold = 2.3f;
        g->eye[0] = 1; g->eye[1] = 0;
        if (c > 0) {
            if (c < 0.16f) g->eye[0] = 1 - (c / 0.16f); else if (c < 0.34f) { g->eye[0] = 0; g->eye[1] = 1; }
            else if (c < hold) { g->eye[1] = 1; g->eye[0] = clampf((c - 0.34f) / 0.45f, 0, 1) * 0.72f; if (c > 1.55f && c < 1.69f) g->eye[0] *= absf(c - 1.62f) / 0.07f; }
            else if (c < hold + 0.14f) { g->eye[1] = 1; g->eye[0] = 0.72f * (1 - ((c - hold) / 0.14f)); }
            else if (c < hold + 0.4f) g->eye[0] = clampf((c - hold - 0.2f) / 0.2f, 0, 1); else { g->eye_s = 0; ++g->winks; }
            const float dart = c > 1.1f && c < 1.55f ? -0.9f : (c > 1.7f ? 0.0f : 0.55f);
            g->eye[2] += (clampf((-g->down[0] * 2) + dart, -1, 1) - g->eye[2]) * clampf(dt * 16, 0, 1); g->eye[3] += (clampf((g->down[1] - 0.6f) * 2, -1, 1) - g->eye[3]) * clampf(dt * 10, 0, 1);
        }
        /* and the light isn't good in here */
        g->dead_s -= dt; if (g->dead_s < -0.3f && (rnd(g) % 75U) == 0) g->dead_s = 0.05f + (rf(g) * 0.12f);
        const bool out = g->dead_s > 0;
        draw_ball(g->fb, 33, 32, 29, g->spin[0], g->spin[1], g->eye);
        if (!out) { thorns(g->fb, "MAGIC", 66, 8); thorns(g->fb, "POOM", 72, 26); }
        if (g->no_chip) text_(g->fb, "NO MOTION", 69, 50, 1, true);
        else { text_(g->fb, "SHAKE ME", 72, 50, 1, true); const int fade = (int)((sinf(g->t * 1.7f) + 0.75f) * 52); for (int y = 50; y < 57; ++y) for (int x = 70; x < 124; ++x) if (BAYER[y & 7][x & 7] >= fade) dot_(g->fb, x, y, false); }
    } else if (g->screen == MS_TURN) {
        g->turn_s += dt; const float k = ease(g->turn_s / 1.5f), z = ease((g->turn_s - 0.55f) / 1.15f), r = 29 * expf(z * 1.39f);
        if (g->turn_s > 1.72f) { g->screen = MS_IN; g->rising = true; g->energy = 0; g->lin_hi = 0; g->rise_s = 0; for (int i = 0; i < 3; ++i) g->w[i] = rs(g) * 4; inside(g); }
        else draw_ball(g->fb, 33 + (31 * ease(g->turn_s / 0.9f)), 32, r, g->spin[0] * (1 - k), (g->spin[1] * (1 - k)) + (3.14159f * k), g->eye);
    } else inside(g);
    if (g->now < g->toast_ms) { const int w = text_w(g->toast, (int)strlen(g->toast), 1); for (int y = 25; y < 39; ++y) for (int x = 60 - (w / 2); x < 69 + (w / 2); ++x) dot_(g->fb, x, y, y == 25 || y == 38 || x == 60 - (w / 2) || x == 68 + (w / 2)); text_(g->fb, g->toast, 64 - (w / 2), 29, 1, true); }
    lights(g, dt);
    if (g->snd2_len > 0) { g->snd2_in -= dt; if (g->snd2_in <= 0) { sound(g, g->snd2_a, g->snd2_b, g->snd2_len, g->snd2_wob, g->snd2_v); g->snd2_len = 0; } }
    g->snd_s += dt; g->tone = 0; g->loud = 0;
    if (!g->mute && g->snd_s < g->snd_len) { const float k = g->snd_s / g->snd_len; g->tone = (uint16_t)(g->snd_a + ((g->snd_b - g->snd_a) * k) + (sinf(g->snd_s * 48) * g->snd_wob)); g->loud = (uint8_t)((float)g->snd_v * (1 - (k * 0.5f))); }
}
