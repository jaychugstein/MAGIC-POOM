/* ---------------------------------------------------------------- letters and answers */
typedef struct { char c; uint8_t w; uint8_t r[7]; } glyph_t;
static const glyph_t FONT[] = {
 {'A',5,{0x0E,0x11,0x11,0x1F,0x11,0x11,0x11}}, {'B',5,{0x1E,0x11,0x11,0x1E,0x11,0x11,0x1E}}, {'C',5,{0x0E,0x11,0x10,0x10,0x10,0x11,0x0E}},
 {'D',5,{0x1E,0x11,0x11,0x11,0x11,0x11,0x1E}}, {'E',5,{0x1F,0x10,0x10,0x1E,0x10,0x10,0x1F}}, {'F',5,{0x1F,0x10,0x10,0x1E,0x10,0x10,0x10}},
 {'G',5,{0x0E,0x11,0x10,0x17,0x11,0x11,0x0E}}, {'H',5,{0x11,0x11,0x11,0x1F,0x11,0x11,0x11}}, {'I',3,{0x07,0x02,0x02,0x02,0x02,0x02,0x07}},
 {'J',5,{0x07,0x02,0x02,0x02,0x02,0x12,0x0C}}, {'K',5,{0x11,0x12,0x14,0x18,0x14,0x12,0x11}}, {'L',5,{0x10,0x10,0x10,0x10,0x10,0x10,0x1F}},
 {'M',7,{0x41,0x63,0x55,0x49,0x41,0x41,0x41}}, {'N',6,{0x21,0x31,0x29,0x25,0x23,0x21,0x21}}, {'O',5,{0x0E,0x11,0x11,0x11,0x11,0x11,0x0E}},
 {'P',5,{0x1E,0x11,0x11,0x1E,0x10,0x10,0x10}}, {'Q',5,{0x0E,0x11,0x11,0x11,0x15,0x12,0x0D}}, {'R',5,{0x1E,0x11,0x11,0x1E,0x14,0x12,0x11}},
 {'S',5,{0x0F,0x10,0x10,0x0E,0x01,0x01,0x1E}}, {'T',5,{0x1F,0x04,0x04,0x04,0x04,0x04,0x04}}, {'U',5,{0x11,0x11,0x11,0x11,0x11,0x11,0x0E}},
 {'V',5,{0x11,0x11,0x11,0x0A,0x0A,0x0A,0x04}}, {'W',7,{0x41,0x41,0x41,0x49,0x55,0x63,0x41}}, {'X',5,{0x11,0x11,0x0A,0x04,0x0A,0x11,0x11}},
 {'Y',5,{0x11,0x11,0x0A,0x04,0x04,0x04,0x04}}, {'Z',5,{0x1F,0x01,0x02,0x04,0x08,0x10,0x1F}}, {'0',5,{0x0E,0x11,0x13,0x15,0x19,0x11,0x0E}},
 {'5',5,{0x1F,0x10,0x1E,0x01,0x01,0x11,0x0E}}, {'\'',1,{1,1,0,0,0,0,0}}, {'!',1,{1,1,1,1,1,0,1}}, {'-',3,{0,0,0,7,0,0,0}},
 {'/',3,{1,1,2,2,2,4,4}}, {' ',2,{0}}, {'.',1,{0,0,0,0,0,0,1}}, {':',1,{0,0,1,0,1,0,0}},
};
static const glyph_t *glyph(char c) { for (unsigned i = 0; i < sizeof(FONT) / sizeof(FONT[0]); ++i) if (FONT[i].c == c) return &FONT[i]; return &FONT[32]; }
static int text_w(const char *s, int n, int k) { int w = 0; for (int i = 0; i < n; ++i) w += (glyph(s[i])->w + 1) * k; return w - k; }

/* each line is its own row on the die. A star makes that row big */
typedef struct { uint8_t mood; const char *s; } answer_t;
static const answer_t ANSWERS[] = {
 {MG_YES,"*YES"}, {MG_YES,"YES|CHILD"}, {MG_YES,"IT IS|DONE"}, {MG_YES,"IT HAS|BEGUN"}, {MG_YES,"IT IS|WRITTEN"},
 {MG_YES,"IT IS|COMING"}, {MG_YES,"I HAVE|SEEN IT"}, {MG_YES,"SO IT|SHALL BE"}, {MG_YES,"THE|SPIRITS|SAY YES"}, {MG_YES,"THE BONES|SAY YES"},
 {MG_YES,"THE DARK|SAYS YES"}, {MG_YES,"THE DEAD|SAY YES"}, {MG_YES,"YES. WE|PROMISE"}, {MG_YES,"YES. IT|SMILED"}, {MG_YES,"YES.|LOOK|BEHIND|YOU"},
 {MG_YES,"YES. BUT|AT A|PRICE"}, {MG_YES,"YES. AND|SOON"}, {MG_YES,"IT WAS|ALWAYS|YES"}, {MG_YES,"YES. IT|IS HERE"}, {MG_YES,"YES. THEY|TOLD ME"},
 {MG_MAYBE,"THE MIST|IS TOO|THICK"}, {MG_MAYBE,"SHH.|THEY ARE|NEAR"}, {MG_MAYBE,"THE|SPIRITS|SLEEP"}, {MG_MAYBE,"ASK AGAIN|AFTER|DARK"},
 {MG_NO,"*NO"}, {MG_NO,"*NEVER"}, {MG_NO,"NO|CHILD"}, {MG_NO,"IT IS|DOOMED"}, {MG_NO,"IT IS|FORBIDDEN"},
 {MG_NO,"TURN|BACK"}, {MG_NO,"LET IT|REST"}, {MG_NO,"BURY|THE IDEA"}, {MG_NO,"THE|SPIRITS|SAY NO"}, {MG_NO,"THE BONES|SAY NO"},
 {MG_NO,"NO.|IT IS|TOO LATE"}, {MG_NO,"THE DEAD|SAY NO"}, {MG_NO,"NO. WE|TRIED"}, {MG_NO,"THEY ALL|SAY NO"}, {MG_NO,"NO.|THEY|HEARD|YOU"},
 {MG_NO,"NO.|DO NOT|ASK|AGAIN"}, {MG_NO,"IT WAS|ALWAYS|NO"}, {MG_NO,"THE DOOR|IS SHUT"}, {MG_NO,"NOT IN|THIS LIFE"}, {MG_NO,"NO. IT|KNOWS"},
};
#define N_ANS ((int)(sizeof(ANSWERS) / sizeof(ANSWERS[0])))
static const char *const HINTS[2] = { "SPEAK|THEN|SHAKE", "ASK ME|AGAIN" };
int mg_answer_count(void) { return N_ANS; }
const char *mg_answer_text(int i) { return ANSWERS[i].s; }

/* big letters: twice the size, with the corners rounded off so they don't look like blocks */
static bool gbit(const glyph_t *q, int x, int y) { return x >= 0 && y >= 0 && x < q->w && y < 7 && ((q->r[y] >> (q->w - 1 - x)) & 1); }
static bool bigbit(const glyph_t *q, int X, int Y)
{
    const int x = X >> 1, y = Y >> 1, sx = (X & 1) ? 1 : -1, sy = (Y & 1) ? 1 : -1;
    const bool c = gbit(q, x, y), h = gbit(q, x + sx, y), v = gbit(q, x, y + sy), h2 = gbit(q, x - sx, y), v2 = gbit(q, x, y - sy);
    if (X < 2 && (q->c == 'D' || q->c == 'B' || q->c == 'P' || q->c == 'R' || q->c == 'E' || q->c == 'F' || q->c == 'L')) return c;      /* square on the left, or a D looks like an O */
    if (h == v && h != h2 && v != v2) return h;
    return c;
}
#define SIDE 70.0f
#define TRI_H (SIDE * 0.8660254f)
#define CEN_X 36.0f                      /* the middle of the triangle, in the picture */
#define CEN_Y 32.0f

/* how far in from the triangle's edge a point is. Positive is inside. Point up, unless 'down' */
static int tri_in(int hw2, int y, bool down)      /* in 256ths. hw2 is twice how far out from the middle */
{
    if (down) y = -y;
    const int r = (int)(TRI_H * 256.0f / 3.0f), b = r - (y * 256), s = r + (y * 128) - (hw2 * 111);
    return b < s ? b : s;
}
static bool lay_out(const char *s, int big, bool down, mg_face_t *f, float *room)
{
    const char *ln[5]; int len[5], k[5], wd[5], n = 0;
    while (*s && n < 5) {
        k[n] = ((big >> n) & 1) ? 2 : 1; if (*s == '*') ++s;
        ln[n] = s; len[n] = 0; while (*s && *s != '|') { ++s; ++len[n]; }
        if (*s) ++s;
        wd[n] = text_w(ln[n], len[n], k[n]); ++n;
    }
    int best = -99999, by = 0;
    for (int top = -42; top < 20; ++top) {
        int m = 99999, y = top;
        for (int i = 0; i < n && m > best; ++i) {
            const int a = tri_in(wd[i], y, down), b = tri_in(wd[i], y + (7 * k[i]), down);
            m = m < a ? m : a; m = m < b ? m : b; y += (7 * k[i]) + 3;
        }
        if (m > best) { best = m; by = top; }
    }
    *room = (float)best / 256.0f;
    if (!f) return true;
    memset(f->px, 0, sizeof(f->px)); f->down = down;
    int y = (int)CEN_Y + by;
    for (int i = 0; i < n; ++i) {
        int x = (int)CEN_X - (wd[i] / 2);
        for (int c = 0; c < len[i]; ++c) {
            const glyph_t *q = glyph(ln[i][c]);
            for (int Y = 0; Y < 7 * k[i]; ++Y) for (int X = 0; X < q->w * k[i]; ++X)
                if ((k[i] == 2 ? bigbit(q, X, Y) : gbit(q, X, Y)) && x + X >= 0 && x + X < MG_TW && y + Y >= 0 && y + Y < MG_TH) f->px[y + Y][(x + X) >> 3] |= (uint8_t)(0x80 >> ((x + X) & 7));
            x += (q->w + 1) * k[i];
        }
        y += (7 * k[i]) + 3;
    }
    return true;
}
static void set_face(mg_face_t *f, uint8_t id, uint8_t mood, const char *s)
{
    /* the biggest letters that fit, point up or point down. A line with a star counts for more */
    int n = 1, star = 0, best = 0; bool dn = false; float top = -99, u;
    for (const char *p = s; *p; ++p) { if (*p == '*') star |= 1 << (n - 1); if (*p == '|') ++n; }
    for (int b = 0; b < (1 << n); ++b) for (int d = 0; d < 2; ++d) {
        if (n > 1 && !star && b && b != (1 << n) - 1) continue;      /* all one size, unless one's the star */
        (void)lay_out(s, b, d != 0, NULL, &u); if (u < (b ? 1.9f : 1.0f)) continue;
        int big = 0; for (int i = 0; i < n; ++i) if ((b >> i) & 1) big += ((star >> i) & 1) ? 5 : 1;
        const float v = ((float)big * 20) + (u > 6 ? 6 : u); if (v > top + (d ? 0.6f : 0)) { top = v; best = b; dn = d != 0; }
    }
    (void)lay_out(s, best, dn, f, &u); f->id = id; f->mood = mood;
}
