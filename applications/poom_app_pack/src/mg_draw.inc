/* ---------------------------------------------------------------- drawing. The chip has no hardware for
   decimals, so everything done per dot is in whole numbers */
static float s_v[12][3]; static uint8_t s_f[20][3]; static float s_n[20][3]; static float s_e1[20][3], s_e2[20][3];
static uint8_t s_ink[256]; static int8_t s_win[MG_H]; static bool s_ready;
#define WIN_R 58
static float dot3(const float *a, const float *b) { return (a[0] * b[0]) + (a[1] * b[1]) + (a[2] * b[2]); }
static void cross3(const float *a, const float *b, float *o) { const float x = (a[1] * b[2]) - (a[2] * b[1]), y = (a[2] * b[0]) - (a[0] * b[2]), z = (a[0] * b[1]) - (a[1] * b[0]); o[0] = x; o[1] = y; o[2] = z; }
static void norm3(float *a) { const float l = sqrtf(dot3(a, a)); if (l > 1e-6f) { a[0] /= l; a[1] /= l; a[2] /= l; } }
static float absf(float v) { return v < 0 ? -v : v; }
static float clampf(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }

static void tables(void)
{
    if (s_ready) return;
    const float p = 1.6180340f; int n = 0;
    for (int a = 0; a < 3; ++a) for (int i = 0; i < 4; ++i) {
        float v[3]; v[a] = 0; v[(a + 1) % 3] = (i & 1) ? -1.0f : 1.0f; v[(a + 2) % 3] = (i & 2) ? -p : p;
        for (int k = 0; k < 3; ++k) s_v[n][k] = v[k] * SIDE * 0.5f;       /* corners, as far apart as the side */
        ++n;
    }
    n = 0;
    for (int a = 0; a < 12; ++a) for (int b = a + 1; b < 12; ++b) for (int c = b + 1; c < 12; ++c) {
        bool ok = true; const int t[3] = {a, b, c};
        for (int i = 0; i < 3; ++i) { float d[3]; for (int k = 0; k < 3; ++k) d[k] = s_v[t[i]][k] - s_v[t[(i + 1) % 3]][k]; if (dot3(d, d) > SIDE * SIDE * 1.1f) ok = false; }
        if (!ok || n >= 20) continue;
        float u[3], w[3], m[3], x[3]; for (int k = 0; k < 3; ++k) { u[k] = s_v[b][k] - s_v[a][k]; w[k] = s_v[c][k] - s_v[a][k]; m[k] = s_v[a][k] + s_v[b][k] + s_v[c][k]; }
        cross3(u, w, x); const bool flip = dot3(x, m) < 0;
        s_f[n][0] = (uint8_t)a; s_f[n][1] = (uint8_t)(flip ? c : b); s_f[n][2] = (uint8_t)(flip ? b : c);
        norm3(m); memcpy(s_n[n], m, sizeof(m));
        float e[3]; for (int k = 0; k < 3; ++k) e[k] = -(s_v[a][k] - (m[k] * SIDE * 0.7557613f));
        norm3(e); memcpy(s_e2[n], e, sizeof(e));       /* the picture's 'down' runs away from the first corner */
        float ng[3] = {-m[0], -m[1], -m[2]}; cross3(e, ng, s_e1[n]); ++n;     /* and its 'right': right x down = in */
    }
    for (int i = 0; i < 256; ++i) s_ink[i] = (uint8_t)(255.0f * expf(-(float)i / 23.0f));   /* light lost with depth */
    for (int y = 0; y < MG_H; ++y) { const float d = (float)y + 0.5f - 32.0f; s_win[y] = (int8_t)sqrtf((WIN_R * WIN_R) - (d * d)); }
    s_ready = true;
}
static inline void dot_(uint8_t *fb, int x, int y, bool on) { if (x < 0 || y < 0 || x >= MG_W || y >= MG_H) return; uint8_t *q = &fb[((y >> 3) * MG_W) + x]; const uint8_t m = (uint8_t)(1U << (y & 7)); *q = on ? (uint8_t)(*q | m) : (uint8_t)(*q & ~m); }
static inline bool in_win(int x, int y) { return y >= 0 && y < MG_H && x >= 64 - s_win[y] && x < 64 + s_win[y]; }

static void text_(uint8_t *fb, const char *s, int x, int y, int k, bool on)
{
    for (; *s; ++s) { const glyph_t *q = glyph(*s); for (int Y = 0; Y < 7 * k; ++Y) for (int X = 0; X < q->w * k; ++X) if (k == 2 ? bigbit(q, X, Y) : gbit(q, X, Y)) dot_(fb, x + X, y + Y, on); x += (q->w + 1) * k; }
}

#define EYE 190.0f
static void seam(uint8_t *fb, float x0, float y0, float x1, float y1)
{
    const float dx = x1 - x0, dy = y1 - y0; float n = absf(dx) > absf(dy) ? absf(dx) : absf(dy); if (n < 1) return;
    if (n > 160) n = 160;
    const int N = (int)n; const int32_t sx = (int32_t)(dx / n * 65536), sy = (int32_t)(dy / n * 65536); int32_t x = (int32_t)(x0 * 65536), y = (int32_t)(y0 * 65536);
    for (int i = 0; i <= N; ++i, x += sx, y += sy) if (in_win(x >> 16, y >> 16)) dot_(fb, x >> 16, y >> 16, true);
}
static void draw_die(mg_t *g, const float R[3][3], const float p[3])
{
    float X[12], Y[12], Z[12]; const int thin = 256 - (int)(g->stirred * 150); uint8_t edge[30][2]; float part[30]; int n_edge = 0;
    for (int i = 0; i < 12; ++i) {
        const float z = p[2] + dot3(R[2], s_v[i]), k = EYE / (EYE + (z < -40 ? -40 : z));
        X[i] = 64.0f + ((p[0] + dot3(R[0], s_v[i])) * k); Y[i] = 32.0f + ((p[1] + dot3(R[1], s_v[i])) * k); Z[i] = z;
    }
    for (int f = 0; f < 20; ++f) {
        const int a = s_f[f][0], b = s_f[f][1], c = s_f[f][2];
        const float ar = ((X[b] - X[a]) * (Y[c] - Y[a])) - ((X[c] - X[a]) * (Y[b] - Y[a]));
        if (ar > -2.0f && ar < 2.0f) continue;
        const float nz = -dot3(R[2], s_n[f]);                 /* 1 is facing the window */
        float m[3]; for (int k = 0; k < 3; ++k) m[k] = p[k] + (dot3(R[k], s_n[f]) * SIDE * 0.7557613f);
        if (((m[0] * dot3(R[0], s_n[f])) + (m[1] * dot3(R[1], s_n[f])) + ((m[2] + EYE) * dot3(R[2], s_n[f]))) >= 0) continue;
        /* light falls off fast as a face turns away */
        float lit = clampf(nz, 0, 1); lit *= lit; lit *= lit; lit = 0.08f + (0.92f * lit);
        const int shade = (int)(lit * 256.0f);
        /* everything across the face changes evenly, so work out the steps once */
        const float ia = 1.0f / ar;
        float U[3], V[3]; const int id[3] = {a, b, c};
        for (int k = 0; k < 3; ++k) { float d[3]; for (int j = 0; j < 3; ++j) d[j] = s_v[id[k]][j] - (s_n[f][j] * SIDE * 0.7557613f); U[k] = CEN_X + dot3(d, s_e1[f]); V[k] = CEN_Y + dot3(d, s_e2[f]); }
        if (g->face[f].down) for (int k = 0; k < 3; ++k) { U[k] = (2 * CEN_X) - U[k]; V[k] = (2 * CEN_Y) - V[k]; }
#define GRADS(q0, q1, q2, gx, gy) const float gx = ((((q1) - (q0)) * (Y[c] - Y[a])) - (((q2) - (q0)) * (Y[b] - Y[a]))) * ia, gy = ((((q2) - (q0)) * (X[b] - X[a])) - (((q1) - (q0)) * (X[c] - X[a]))) * ia
        GRADS(U[0], U[1], U[2], ux, uy); GRADS(V[0], V[1], V[2], vx, vy);
        const int32_t du = (int32_t)(ux * 65536), dv = (int32_t)(vx * 65536);
        const int32_t qu = (int32_t)((ux + uy) * 16384), qv = (int32_t)((vx + vy) * 16384), ru = (int32_t)((ux - uy) * 16384), rv = (int32_t)((vx - vy) * 16384);
        int fz = (int)(((Z[a] + Z[b] + Z[c]) * 0.3333f)); fz = (fz * thin) >> 8; fz = fz < 0 ? 0 : (fz > 255 ? 255 : fz);
        int tone = (s_ink[fz] * shade) >> 8; if (f != g->front) tone -= (int)((float)tone * 0.9f * g->calm);      /* once it settles, only your answer shows */
        /* no greys on this screen, and dots look rough. So a side lights up from its middle outwards as it comes
           near, and its edges grow in from the corners. Everything's a solid shape with a clean edge */
        const float far_ = (float)s_ink[fz] * (f == g->front ? 1.0f : 1.0f - g->calm), reach = clampf((far_ - 10) / 60, 0, 1);
        if (reach <= 0) continue;
        const float full = f == g->front ? 0.88f + (0.12f * g->calm) : 0.88f, grow = clampf(((float)tone - 46) / 60, 0, 1) * full;
        if (f != g->front || g->calm < 0.95f) for (int k = 0; k < 3; ++k) {
            const int i = id[k], j = id[(k + 1) % 3]; if (n_edge < 30) { bool have = false; for (int e = 0; e < n_edge; ++e) if (edge[e][0] == j && edge[e][1] == i) { if (reach > part[e]) part[e] = reach; have = true; } if (!have) { edge[n_edge][0] = (uint8_t)i; edge[n_edge][1] = (uint8_t)j; part[n_edge++] = reach; } }
        }
        const float mx = (X[a] + X[b] + X[c]) / 3, my = (Y[a] + Y[b] + Y[c]) / 3;
        for (int pass = 0; pass < 2; ++pass) {           /* the whole side in black, then the lit part of it */
            const float sc = pass ? grow : 1; if (pass && grow < 0.04f) break;
            float Xs[3], Ys[3]; for (int k = 0; k < 3; ++k) { Xs[k] = mx + ((X[id[k]] - mx) * sc); Ys[k] = my + ((Y[id[k]] - my) * sc); }
            const float lo = fminf(Ys[0], fminf(Ys[1], Ys[2])), hi = fmaxf(Ys[0], fmaxf(Ys[1], Ys[2]));
            int y0 = (int)ceilf(lo - 0.5f), y1 = (int)ceilf(hi - 0.5f) - 1; if (y0 < 0) y0 = 0; if (y1 > MG_H - 1) y1 = MG_H - 1;
            for (int y = y0; y <= y1; ++y) {
                const float yc = (float)y + 0.5f; float l = 1e9f, r = -1e9f;
                for (int i = 0; i < 3; ++i) {
                    const int j = (i + 1) % 3;
                    if ((Ys[i] <= yc) == (Ys[j] <= yc)) continue;
                    const float x = Xs[i] + ((yc - Ys[i]) * (Xs[j] - Xs[i]) / (Ys[j] - Ys[i])); l = fminf(l, x); r = fmaxf(r, x);
                }
                int x0 = (int)ceilf(clampf(l, -9, 200) - 0.5f), x1 = (int)ceilf(clampf(r, -9, 200) - 0.5f) - 1;
                if (x0 < 64 - s_win[y]) x0 = 64 - s_win[y];
                if (x1 >= 64 + s_win[y]) x1 = 63 + s_win[y];
                if (x1 < x0) continue;
                uint8_t *q = &g->fb[(y >> 3) * MG_W]; const uint8_t bit = (uint8_t)(1U << (y & 7));
                if (!pass) { for (int x = x0; x <= x1; ++x) q[x] &= (uint8_t)~bit; continue; }
                const float ox = (float)x0 + 0.5f - X[a], oy = yc - Y[a];
                int32_t u = (int32_t)((U[0] + (ux * ox) + (uy * oy)) * 65536), v = (int32_t)((V[0] + (vx * ox) + (vy * oy)) * 65536);
                const mg_face_t *F = &g->face[f];
                for (int x = x0; x <= x1; ++x, u += du, v += dv) {
                    int n = 0;
#define TEX(uu, vv) { const int tx = (uu) >> 16, ty = (vv) >> 16; if (tx >= 0 && ty >= 0 && tx < MG_TW && ty < MG_TH) n += (F->px[ty][tx >> 3] >> (7 - (tx & 7))) & 1; }
                    TEX(u + qu, v + qv) TEX(u - qu, v - qv) TEX(u + ru, v + rv) TEX(u - ru, v - rv)
                    if (n < 2) q[x] |= bit;
                }
            }
        }
    }
    for (int e = 0; e < n_edge; ++e) {
        const int i = edge[e][0], j = edge[e][1]; const float h = part[e] * 0.5f, dx = (X[j] - X[i]) * h, dy = (Y[j] - Y[i]) * h;
        seam(g->fb, X[i], Y[i], X[i] + dx, Y[i] + dy); seam(g->fb, X[j], Y[j], X[j] - dx, Y[j] - dy);
    }
}
static void ring_(uint8_t *fb, int cx, int cy, int r, bool win)
{
    if (r <= 0) { if (!win || in_win(cx, cy)) dot_(fb, cx, cy, true); return; }
    int x = r, y = 0, e = 1 - r;
    while (x >= y) {
        const int P[8][2] = {{x,y},{y,x},{-x,y},{-y,x},{x,-y},{y,-x},{-x,-y},{-y,-x}};
        for (int i = 0; i < 8; ++i) if (!win || in_win(cx + P[i][0], cy + P[i][1])) dot_(fb, cx + P[i][0], cy + P[i][1], true);
        ++y; if (e < 0) e += (2 * y) + 1; else { --x; e += (2 * (y - x)) + 1; }
    }
}
/* the round window's edge, and the light catching the glass: worked out once, then laid over each picture */
static uint8_t s_lit[MG_W * MG_H / 8], s_dark[MG_W * MG_H / 8];
static void make_window(void)
{
    for (int y = 0; y < MG_H; ++y) {
        const int d = (2 * y) + 1 - 64;
        for (int x = 0; x < MG_W; ++x) {
            const int c = (2 * x) + 1 - 128, r2 = (c * c) + (d * d);       /* everything doubled */
            if (r2 >= 4 * 58 * 58 && r2 < 4 * 61 * 61) dot_(r2 >= 4 * 59 * 59 ? s_lit : s_dark, x, y, true);
        }
    }
    for (int i = 0; i < 21; ++i) if (i < 15 || i > 17) { const float a = 3.40f + ((float)i * 0.022f); dot_(s_lit, 64 + (int)(55.5f * cosf(a)), 32 + (int)(55.5f * sinf(a)), true); }
}
static void draw_window(uint8_t *fb) { for (int i = 0; i < MG_W * MG_H / 8; ++i) fb[i] = (uint8_t)((fb[i] & ~s_dark[i]) | s_lit[i]); }
static uint32_t isqrt_(uint32_t v) { uint32_t r = 0, b = 1UL << 24; while (b > v) b >>= 2; while (b) { if (v >= r + b) { v -= r + b; r = (r >> 1) + b; } else r >>= 1; b >>= 2; } return r; }

/* the title's own letters: thin, uneven, with thorns */
typedef struct { char c; uint8_t w; uint16_t r[15]; } thorn_t;
static const thorn_t THORN[] = {
 {'M',13,{0x1001,0x1803,0x1C07,0x0E0E,0x0B1A,0x09B2,0x08E2,0x0842,0x0842,0x0802,0x0C06,0x0C06,0x0C06,0x1E0F,0x1002}},
 {'A',11,{0x0020,0x0030,0x0070,0x0058,0x0058,0x0088,0x008C,0x008C,0x01FC,0x010C,0x0104,0x0206,0x0206,0x070F,0x0402}},
 {'G',11,{0x007A,0x018E,0x0302,0x0200,0x0600,0x0600,0x0600,0x063F,0x060C,0x060C,0x020C,0x030C,0x018C,0x00F8,0x0008}},
 {'I',5,{0x001F,0x000C,0x000C,0x000C,0x000C,0x000C,0x000C,0x000C,0x000C,0x000C,0x000C,0x000C,0x000C,0x001F,0x0004}},
 {'C',11,{0x007A,0x018E,0x0302,0x0200,0x0600,0x0600,0x0600,0x0600,0x0600,0x0600,0x0201,0x0302,0x018C,0x00F0,0x0020}},
 {'P',10,{0x03F8,0x018C,0x0186,0x0186,0x0186,0x018C,0x01F0,0x0180,0x0180,0x0180,0x0180,0x0180,0x0180,0x03C0,0x0100}},
 {'B',10,{0x03F8,0x018C,0x0186,0x0186,0x0186,0x018C,0x01F8,0x018E,0x0183,0x0183,0x0183,0x0183,0x0186,0x03FC,0x0100}},
 {'L',9,{0x01E0,0x00C0,0x00C0,0x00C0,0x00C0,0x00C0,0x00C0,0x00C0,0x00C0,0x00C0,0x00C0,0x00C1,0x00C3,0x01FF,0x0001}},
 {'O',11,{0x0070,0x0198,0x030C,0x0204,0x0606,0x0606,0x0606,0x0606,0x0606,0x0606,0x0204,0x030C,0x0198,0x00F0,0x0020}},
};
static void thorns(uint8_t *fb, const char *s, int x, int y)
{
    static const int8_t off[5] = {0, 1, -1, 1, 0};
    for (int n = 0; *s; ++s, ++n) for (unsigned i = 0; i < sizeof(THORN) / sizeof(THORN[0]); ++i) if (THORN[i].c == *s) {
        for (int Y = 0; Y < 15; ++Y) for (int X = 0; X < THORN[i].w; ++X) if ((THORN[i].r[Y] >> (THORN[i].w - 1 - X)) & 1) dot_(fb, x + X, y + Y + off[n], true);
        x += THORN[i].w + 1;
    }
}
/* the ball from outside: shiny black, with an 8 on one side and the window on the other */
static void draw_ball(uint8_t *fb, float cx, float cy, float rad, float tx, float ty, const float eye[4])
{
    const float cyw = cosf(tx), syw = sinf(tx), cp = cosf(ty), sp = sinf(ty);
    /* where the ball's front, right and down point now */
    const float F[3] = {syw * cp, sp, cyw * cp}, Rr[3] = {cyw, 0, -syw}, D[3] = {-syw * sp, cp, -cyw * sp};
    int32_t f[3], r[3], d[3]; for (int k = 0; k < 3; ++k) { f[k] = (int32_t)(F[k] * 1024); r[k] = (int32_t)(Rr[k] * 1024); d[k] = (int32_t)(D[k] * 1024); }
    const int32_t inv = (int32_t)(1024.0f * 256.0f / rad), icx = (int32_t)(cx * 256), icy = (int32_t)(cy * 256);
    /* eye: how open it is, whether it's an eye or the 8, and where it's looking */
    const int32_t lid = (int32_t)(eye[0] * 560), lx = (int32_t)(eye[2] * 130), ly = (int32_t)(eye[3] * 110); const bool alive = eye[1] > 0.5f;
    const float in_ = 1.0f - (3.0f / rad); const int32_t rim2 = (int32_t)(1024.0f * 1024.0f * in_ * in_);      /* the outline is three dots thick, whatever the size */
    for (int y = 0; y < MG_H; ++y) {
        const int32_t ny = (((y * 256) + 128 - icy) * inv) >> 16;
        if (ny > 1024 || ny < -1024) continue;
        for (int x = 0; x < MG_W; ++x) {
            const int32_t nx = (((x * 256) + 128 - icx) * inv) >> 16, rr = (nx * nx) + (ny * ny);
            if (rr >= 1024 * 1024) continue;
            const int32_t nz = (int32_t)isqrt_((uint32_t)((1024 * 1024) - rr));
            const int32_t a = ((nx * f[0]) + (ny * f[1]) + (nz * f[2])) >> 10;
            bool on;
            if (a > 890) {                          /* the white patch, and its 8 */
                const int32_t u = ((nx * r[0]) + (ny * r[1]) + (nz * r[2])) >> 10, v = ((nx * d[0]) + (ny * d[1]) + (nz * d[2])) >> 10;
                const int32_t t = v + 128, b = v - 134, o1 = (u * u) + (t * t), o2 = (u * u) + (b * b);
                const bool ink = (o1 < 158 * 158 && o1 > 66 * 66) || (o2 < 182 * 182 && o2 > 84 * 84);
                const int32_t av = v < 0 ? -v : v, edge = lid - ((lid * u / 560) * u / 560);      /* lids close to a curve */
                if (lid < 555 && av > edge) on = av < edge + 40 && lid > 8;
                else if (!alive) on = !ink;
                else {
                    const int32_t du = u - lx, dv = v - ly, q = (du * du) + (dv * dv);
                    if (q > 330 * 330) on = true;
                    else if (q > 262 * 262) on = false;
                    else on = (du * du * 6) + (dv * dv) > 235 * 235;
                }
            } else if (a < -870) on = false;        /* the window */
            else if (a < -825) on = true;
            else {
                /* a curved streak where the light catches it, with a dot after it */
                const int32_t along = ((nx * 724) - (ny * 724)) >> 10, out = ((nx * -724) + (ny * -724)) >> 10;
                const int32_t e2 = along - 420, o2 = out - 655;
                on = rr > rim2 || (out > 0 && rr > 735 * 735 && rr < 865 * 865 && along > -390 && along < 250) || ((e2 * e2) + (o2 * o2) < 70 * 70);
            }
            if (on) dot_(fb, x, y, true);
        }
    }
}
