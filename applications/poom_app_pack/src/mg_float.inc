/* ---------------------------------------------------------------- how the die floats */
static uint32_t rnd(mg_t *g) { g->rnd ^= g->rnd << 13; g->rnd ^= g->rnd >> 17; g->rnd ^= g->rnd << 5; return g->rnd; }
static float rf(mg_t *g) { return (float)(rnd(g) & 0xFFFFU) / 65536.0f; }
static float rs(mg_t *g) { return (rf(g) * 2.0f) - 1.0f; }

static void turn_by(float R[3][3], const float w[3], float dt)
{
    float a[3] = {w[0] * dt, w[1] * dt, w[2] * dt}; const float ang = sqrtf(dot3(a, a)); if (ang < 1e-6f) return;
    norm3(a); const float c = cosf(ang), s = sinf(ang);
    for (int j = 0; j < 3; ++j) {
        float v[3] = {R[0][j], R[1][j], R[2][j]}, x[3]; cross3(a, v, x); const float d = dot3(a, v) * (1.0f - c);
        for (int k = 0; k < 3; ++k) R[k][j] = (v[k] * c) + (x[k] * s) + (a[k] * d);
    }
}
static void tidy(float R[3][3])      /* keeps the turning exact, however long it runs */
{
    norm3(R[0]); const float d = dot3(R[0], R[1]); for (int k = 0; k < 3; ++k) R[1][k] -= d * R[0][k];
    norm3(R[1]); cross3(R[0], R[1], R[2]);
}
/* the turn that puts a face flat against the window, with its words level */
static void flat_on(const mg_t *g, int f, float T[3][3])
{
    const float q = g->face[f].down ? -1.0f : 1.0f;
    for (int k = 0; k < 3; ++k) { T[0][k] = s_e1[f][k] * q; T[1][k] = s_e2[f][k] * q; T[2][k] = -s_n[f][k]; }
}
/* new answers, on all twenty faces: ten yes, eight no and two that won't say, and none you've seen lately */
static void deal(mg_t *g)
{
    static const uint8_t want[3] = {10, 2, 8}; uint8_t set[20]; int n = 0;
    for (int m = 0; m < 3; ++m) {
        uint8_t pool[N_ANS]; int c = 0;
        for (int i = 0; i < N_ANS; ++i) {
            if (ANSWERS[i].mood != m) continue;
            bool seen = false; const int back = m == MG_YES ? 8 : (m == MG_NO ? 7 : 2);
            for (int k = 0, hit = 0; k < 12 && hit < back; ++k) { const uint8_t r = g->recent[(g->recent_i + 11 - k) % 12]; if (r < N_ANS && ANSWERS[r].mood == m) { ++hit; if (r == i) seen = true; } }
            if (!seen) pool[c++] = (uint8_t)i;
        }
        for (int k = 0; k < want[m]; ++k) { if (!c) break; const int j = (int)(rnd(g) % (uint32_t)c); set[n++] = pool[j]; pool[j] = pool[--c]; }
    }
    while (n < 20) set[n++] = (uint8_t)(rnd(g) % N_ANS);
    for (int i = 19; i > 0; --i) { const int j = (int)(rnd(g) % (uint32_t)(i + 1)); const uint8_t t = set[i]; set[i] = set[j]; set[j] = t; }
    for (int i = 0; i < 20; ++i) set_face(&g->face[i], set[i], ANSWERS[set[i]].mood, ANSWERS[set[i]].s);
}
static void hint(mg_t *g, int which) { for (int i = 0; i < 20; ++i) set_face(&g->face[i], 255, MG_HINT, HINTS[which]); }

static void sound(mg_t *g, float from, float to, float len, float wob, uint8_t vol) { g->snd_a = from; g->snd_b = to; g->snd_len = len; g->snd_s = 0; g->snd_wob = wob; g->snd_v = vol; }
/* a second note, a moment after the first */
static void then_(mg_t *g, float from, float to, float len, float in, uint8_t vol) { g->snd2_a = from; g->snd2_b = to; g->snd2_len = len; g->snd2_in = in; g->snd2_v = vol; }
static void bubble(mg_t *g, float x, float y, float r)
{
    for (int i = 0; i < MG_BUBS; ++i) if (g->bub[i].life <= 0) { mg_bub_t *b = &g->bub[i]; b->x = x; b->y = y; b->r = r; b->vx = rs(g) * 25; b->vy = rs(g) * 25; b->age = rf(g) * 3; b->life = 1.0f + (rf(g) * 2.2f); return; }
}

static void float_(mg_t *g, float dt)
{
    const float rin = SIDE * 0.7557613f;
    /* ---- how is it being shaken? ----
       Across rolls the die sideways. Up and down tumbles it end over end. Pushed and pulled, it lunges at the
       glass. Twisted, it's caught in a whirlpool */
    for (int k = 0; k < 4; ++k) { const float v = k < 3 ? clampf(absf(g->lin[k]), 0, 2) : clampf((absf(g->gyro[2]) - 60) / 260, 0, 2); g->way[k] += (v - g->way[k]) * clampf(dt * 7, 0, 1); }
    /* ---- is it being shaken? ---- */
    const float tw = sqrtf(dot3(g->gyro, g->gyro)) / 57.3f;              /* turning, radians a second */
    const float push = clampf(g->lin_hi - 0.22f, 0, 2.5f) + (clampf(tw - 2.6f, 0, 8) * 0.14f); g->lin_hi *= expf(-dt * 14);
    g->energy += ((push * 2.2f) - (g->energy * (push > 0.02f ? 2.1f : 9.0f))) * dt;      /* stops as soon as your hand does */
    g->energy = clampf(g->energy, 0, 1.6f);
    g->stirred += (((g->energy > 0.145f ? 1.0f : 0.0f) - g->stirred) * clampf(dt * 5, 0, 1));
    g->calm += (((g->shown ? 1.0f : 0.0f) - g->calm) * clampf(dt * 7, 0, 1));
    const bool stir = g->energy > 0.145f; const bool over = g->down[2] < -0.45f;       /* the window is facing the floor */
    g->over_s = over ? g->over_s + dt : 0;
    if (stir) { g->stir_s += dt; g->calm_s = 0; } else { g->calm_s += dt; if (g->calm_s > 0.5f) g->stir_s = 0; }
    if (!g->shaken && (g->stir_s > 0.05f || g->over_s > 0.45f)) {
        g->shaken = true; g->rising = false; g->shown = false; g->touching = false; g->crisp = false; g->sink_s = 0; g->dealt = g->resting = false;
        for (int k = 0; k < 3; ++k) g->hand[k] = absf(g->w[k]) > 0.5f ? (g->w[k] > 0 ? 1.0f : -1.0f) : ((rnd(g) & 16U) ? 1.0f : -1.0f);
    }
    if (g->shaken) {
        g->sink_s += dt;
        if (!g->dealt && g->sink_s > 0.3f && g->p[2] > rin + 24) { deal(g); g->dealt = true; }
        if (g->dealt && g->calm_s > 0.1f && !over) { g->rising = true; g->shaken = false; g->rise_s = 0; }
    }
    /* left alone for a while, it drifts back down, and comes up asking for another */
    if (g->shown && g->mood != MG_HINT && g->shown_s > 75) { g->shown = g->touching = g->crisp = false; g->resting = true; g->sink_s = 0; }
    if (g->resting) { g->sink_s += dt; if (g->sink_s > 3) { hint(g, 1); g->rising = true; g->rise_s = 0; g->resting = false; } }

    /* ---- the liquid keeps still while the ball turns around it, then gets dragged along ---- */
    for (int k = 0; k < 3; ++k) {
        const float wd = g->gyro[k] / 57.3f; g->liquid[k] += (wd - g->liquid[k]) * clampf(dt * 1.5f, 0, 1);
        const float rel = g->liquid[k] - wd, grip = g->touching ? 2.2f : 4.0f;
        g->w[k] += (rel - g->w[k]) * clampf(dt * grip, 0, 1);
        if (g->shaken) g->w[k] += rs(g) * (0.3f + g->energy) * 42 * dt;
    }
    if (g->shaken && stir) {
        const float all = g->way[0] + g->way[1] + g->way[2] + g->way[3] + 0.05f, go = 3.5f + (g->energy * 6.5f);      /* harder is faster */
        const float spin[3] = {g->way[1] + (g->way[2] * 0.35f), g->way[0] + (g->way[2] * 0.35f), g->way[3] * 1.6f};
        for (int k = 0; k < 3; ++k) g->w[k] += ((g->hand[k] * spin[k] / all * go) - g->w[k]) * clampf(dt * 5.5f, 0, 1);
    }
    /* ---- where it is ---- */
    const bool up = g->rising || g->shown;
    /* it floats, so it heads for whichever side is highest. Lying back, it's pressed up against the glass. The
       closer the window gets to upright the less it's pressed, until it comes away, and tipped forward it sinks */
    const float press = g->down[2], off_glass = clampf((0.30f - press) / 0.30f, 0, 1) * 9 + (press < 0 ? -press * 75 : 0);
    float want[3] = { clampf(-g->down[0] * 24, -17, 17), 0, up ? (off_glass > 0 ? rin + off_glass : -30) : (g->energy > 0.17f ? rin + 23 + (sinf(g->t * 6) * (9 + (48 * clampf(g->way[2], 0, 1)))) : rin + 88) };
    float tip = 0; if (g->front >= 0) tip = g->face[g->front].down ? -TRI_H / 6 : TRI_H / 6;      /* a triangle's middle isn't halfway up it */
    const bool pd = tip < 0; want[1] = (up ? tip : 0) + clampf((0.55f - g->down[1]) * 13, pd ? 0 : -8, pd ? 8 : 0);      /* never so far that the words go off the edge */
    const float kz = up ? 24.0f : 7.5f + (30 * clampf(g->way[2], 0, 1)); const float bob = sinf(g->t * 1.35f) * 1.3f, swy = sinf((g->t * 0.83f) + 1) * 1.2f;
    const float kick = g->shown ? 260.0f : 420.0f;
    g->v[0] += (((want[0] + swy - g->p[0]) * 20.0f) - (g->v[0] * 5.5f) - (clampf(g->lin[0], -2, 2) * kick)) * dt;
    g->v[1] += (((want[1] + bob - g->p[1]) * 20.0f) - (g->v[1] * 5.5f) - (clampf(g->lin[1], -2, 2) * kick)) * dt;
    g->v[2] += (((want[2] - g->p[2]) * kz) - (g->v[2] * (up ? 7.0f : 3.5f)) - (clampf(g->lin[2], -2, 2) * kick * 0.6f)) * dt;
    const float lim[2] = {g->shown ? 19.0f : 42.0f, g->shown ? 20.0f : 24.0f};
    for (int k = 0; k < 3; ++k) g->p[k] += g->v[k] * dt;
    for (int k = 0; k < 2; ++k) if (absf(g->p[k]) > lim[k]) { g->p[k] = g->p[k] > 0 ? lim[k] : -lim[k]; g->v[k] *= -0.45f; }
    if (g->p[2] > rin + 125) { g->p[2] = rin + 125; g->v[2] *= -0.3f; }

    /* ---- which face is nearest, and the glass ---- */
    int f = 0; float bz = 9; for (int i = 0; i < 20; ++i) { const float z = dot3(g->R[2], s_n[i]) - (i == g->front ? 0.06f : 0); if (z < bz) { bz = z; f = i; } }
    g->front = f;
    float near_ = 0; for (int i = 0; i < 12; ++i) near_ = fminf(near_, dot3(g->R[2], s_v[i]));
    if (g->p[2] < -near_) {
        const float hit = g->v[2]; g->p[2] = -near_;
        if (!g->touching && up) { if (hit < -14) { g->v[2] = -hit * 0.42f; sound(g, 420, 300, 0.035f, 0, 34); for (int i = 0; i < 4; ++i) bubble(g, g->p[0] + (rs(g) * 30), g->p[1] + (rs(g) * 20), rf(g) * 2.4f); } }
        else if (g->v[2] < 0) g->v[2] = 0;
        g->touching = true;
    } else if (g->p[2] > -near_ + 14) g->touching = false;

    /* ---- it lies flat against the glass, because it's being pushed up into it. As it slides it drags
       on the glass and tips, more so when it's barely touching ---- */
    const float loose = clampf((0.55f - g->down[2]) * 1.6f, 0, 1);
    const float tx = clampf(-g->v[1] * 0.012f, -0.2f, 0.2f) + (loose * (0.16f * g->down[1])), ty = clampf(g->v[0] * 0.012f, -0.2f, 0.2f) - (loose * 0.16f * g->down[0]);
    g->tip[0] += (tx - g->tip[0]) * clampf(dt * 6, 0, 1); g->tip[1] += (ty - g->tip[1]) * clampf(dt * 6, 0, 1);
    float off = 9;
    if (up) {
        g->rise_s += dt; const float close = clampf(1.0f - ((g->p[2] - rin) / 95.0f), 0, 1);
        float T[3][3], e[3] = {0, 0, 0}; flat_on(g, f, T); { const float q[3] = {g->tip[0], g->tip[1], 0}; turn_by(T, q, 1); }
        const float hold = close * close;
        for (int j = 0; j < 3; ++j) { const float a[3] = {g->R[0][j], g->R[1][j], g->R[2][j]}, b[3] = {T[0][j], T[1][j], T[2][j]}; float x[3]; cross3(a, b, x); for (int k = 0; k < 3; ++k) e[k] += x[k] * 0.5f; }
        float tr = 0; for (int k = 0; k < 3; ++k) tr += dot3(g->R[k], T[k]);
        if (tr < -0.2f) { const float l = sqrtf(dot3(e, e)); if (l < 0.5f) e[2] += 0.5f; }      /* upside down: give it a push one way */
        off = sqrtf(dot3(e, e)) + (tr < 1 ? 1.0f : 0);
        const float late = clampf((g->rise_s - 0.7f) * 2, 0, 3);      /* never keeps you waiting too long */
        const float stiff = 210.0f * hold * (1 + late), drag = 1.2f + (20.0f * hold * (1 + (late * 0.5f)));
        for (int k = 0; k < 3; ++k) g->w[k] += ((e[k] * stiff) - (g->w[k] * drag)) * dt;
        /* it doesn't have to be dead straight to count. As soon as you can read it, that's your answer, and it
           finishes straightening up while you do */
        const bool seen = g->p[2] < rin + 12 && tr > 1.6f && absf(e[0]) < 0.24f && absf(e[1]) < 0.24f && absf(e[2]) < 0.5f;
        if (seen && !g->shown && g->rise_s > 0.25f) {
            g->shown = true; g->rising = false; g->shown_s = 0; g->answer = g->face[f].id; g->mood = g->face[f].mood;
            if (g->mood != MG_HINT) { g->recent[g->recent_i] = g->answer; g->recent_i = (uint8_t)((g->recent_i + 1) % 12); }
            /* low and slow, with a shiver in it. Yes climbs, no sinks, and the others can't settle */
            if (g->mood == MG_YES) { sound(g, 220, 233, 0.24f, 5, 46); then_(g, 311, 330, 0.5f, 0.3f, 46); g->snd2_wob = 9; }
            else if (g->mood == MG_NO) { sound(g, 233, 220, 0.24f, 5, 48); then_(g, 165, 131, 0.65f, 0.3f, 54); g->snd2_wob = 6; }
            else if (g->mood == MG_MAYBE) { sound(g, 247, 262, 0.22f, 8, 44); then_(g, 262, 247, 0.5f, 0.3f, 42); g->snd2_wob = 24; }
        }
    }
    const float sp = sqrtf(dot3(g->w, g->w)); if (sp > 9) for (int k = 0; k < 3; ++k) g->w[k] *= 9 / sp;
    turn_by(g->R, g->w, dt); tidy(g->R);
    if (g->shown) g->shown_s += dt;
    /* once it's as good as still, line it up with the screen's dots so the words are sharp */
    g->crisp = g->shown && absf(g->tip[0]) + absf(g->tip[1]) < (g->crisp ? 0.5f : 0.4f) && g->p[2] < rin + 3 && off < (g->crisp ? 0.55f : 0.42f) && sp < (g->crisp ? 3.0f : 1.3f);

    /* ---- bubbles, specks, and the pocket of air that's always at the top ---- */
    g->spawn += dt * ((g->energy > 0.12f ? 14 + (g->energy * 60) : 0.35f) + (g->rising ? 7 : 0));
    while (g->spawn > 1) { g->spawn -= 1; if (g->rising) bubble(g, g->p[0] + (rs(g) * 34), g->p[1] + (rs(g) * 26), rf(g) * 2.6f); else bubble(g, rs(g) * 54, (rs(g) * 24) + (g->energy > 0.12f ? 0 : 24 * (g->down[1] > 0 ? 1 : -1)), rf(g) * (g->energy > 0.12f ? 4.2f : 1.6f)); }
    for (int i = 0; i < MG_BUBS; ++i) {
        mg_bub_t *b = &g->bub[i]; if (b->life <= 0) continue;
        b->life -= dt; b->age += dt; const float lift = 34 + (b->r * 16), ph = b->age * 1.1140846f, q = ((ph - floorf(ph)) * 4) - 2, wb = q * (2 - absf(q)) * -8;
        b->vx += (((-g->down[0] * lift) + wb - (g->w[2] * b->y * 0.8f) - b->vx) * 4 - (g->lin[0] * 300)) * dt; b->vy += (((-g->down[1] * lift) + (g->w[2] * b->x * 0.8f) - b->vy) * 4 - (g->lin[1] * 300)) * dt;
        b->x += b->vx * dt; b->y += b->vy * dt; if ((b->x * b->x) + (b->y * b->y) > 57 * 57 || b->y < -35 || b->y > 35) b->life = 0;
    }
    for (int i = 0; i < MG_SPECKS; ++i) {
        float *s = g->speck[i]; const float k = 0.35f + (0.65f * s[2]);
        s[0] += ((sinf((g->t * 0.4f) + (float)i) * 1.6f) - (g->w[2] * s[1]) + (g->w[1] * 14 * k) - (g->lin[0] * 60 * k)) * dt;
        s[1] += ((cosf((g->t * 0.31f) + ((float)i * 2)) * 1.4f) + (g->w[2] * s[0]) - (g->w[0] * 14 * k) - (g->lin[1] * 60 * k)) * dt;
        if (s[0] > 57) s[0] -= 114;
        if (s[0] < -57) s[0] += 114;
        if (s[1] > 32) s[1] -= 64;
        if (s[1] < -32) s[1] += 64;
    }
    const float ax = clampf(-g->down[0] * 1.5f, -1, 1) * 47, ay = clampf(-g->down[1] * 1.8f, -1, 1) * 22;
    g->airv[0] += (((ax - g->air[0]) * 20) - (g->airv[0] * 5) - (g->lin[0] * 500)) * dt; g->airv[1] += (((ay - g->air[1]) * 20) - (g->airv[1] * 5) - (g->lin[1] * 500)) * dt;
    for (int k = 0; k < 2; ++k) { g->air[k] += g->airv[k] * dt; const float m = k ? 25.0f : 49.0f; if (absf(g->air[k]) > m) { g->air[k] = g->air[k] > 0 ? m : -m; g->airv[k] *= -0.3f; } }

    /* ---- the sound of it ---- */
    g->snd_wait -= dt;
    if (g->snd_wait <= 0 && g->snd_s >= g->snd_len) {
        /* soft, low glugs, with room between them */
        if (g->energy > 0.14f) { const float b = 210 + (rf(g) * 230); sound(g, b, b * 1.55f, 0.04f + (rf(g) * 0.04f), 0, 30); g->snd_wait = 0.17f + (rf(g) * 0.24f); }
        else if (g->rising && g->rise_s < 1.3f) { const float b = 260 + (g->rise_s * 110); sound(g, b, b * 1.35f, 0.04f, 0, 17); g->snd_wait = 0.34f + (rf(g) * 0.3f); }
    }
}
