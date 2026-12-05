// Interpretador de display lists sobre o gsKit (esqueleto funcional).
// Ja faz: segmentos, vertices, triangulos, sub-listas, pilha de matrizes e perspectiva.
// Falta: texturas, combinador de cores, iluminacao, z-buffer, clipping completo.
#include "dl_interp.h"
#include <gsKit.h>
#include <math.h>
#include <string.h>

#define MAX_VTX    32
#define MAX_DEPTH  18
#define MTX_STACK  10

typedef struct { float m[4][4]; } Mat4;   // convencao N64: vetor-linha (v * M)

typedef struct {
    float sx, sy, sz;
    int ok;            // 0 = atras da camera
    u64 col;
} ScrVtx;

static GSGLOBAL *g_gs;
static u8 *g_seg[16];
static ScrVtx g_vtx[MAX_VTX];
static Mat4 g_mv, g_proj, g_mvp, g_stack[MTX_STACK];
static int g_sp, g_dirty = 1;

static void mat_identity(Mat4 *o) { memset(o, 0, sizeof(*o)); for (int i = 0; i < 4; i++) o->m[i][i] = 1.0f; }

static void mat_mul(Mat4 *o, const Mat4 *a, const Mat4 *b)   // o = a * b
{
    Mat4 t;
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++) {
            float s = 0;
            for (int k = 0; k < 4; k++) s += a->m[i][k] * b->m[k][j];
            t.m[i][j] = s;
        }
    *o = t;
}

// Matriz fixa do N64: 16 s16 de parte inteira + 16 u16 de parte fracionaria
// (assume byte swap feito em unidades de 16 bits)
static void mat_from_n64(Mat4 *o, const u16 *p)
{
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++)
            o->m[i][j] = (float)(s16)p[i * 4 + j] + (float)p[16 + i * 4 + j] / 65536.0f;
}

void dl_init(GSGLOBAL *gs)
{
    g_gs = gs;
    memset(g_seg, 0, sizeof(g_seg));
    mat_identity(&g_mv);
    mat_identity(&g_proj);
    g_sp = 0; g_dirty = 1;
}

void dl_set_segment(int seg, void *base) { g_seg[seg & 0xF] = (u8 *)base; }

void dl_begin_frame(void) { g_sp = 0; }

void dl_perspective(float fovy_deg, float aspect, float zn, float zf)
{
    float f = 1.0f / tanf(fovy_deg * 3.14159265f / 360.0f);
    memset(&g_proj, 0, sizeof(g_proj));
    g_proj.m[0][0] = f / aspect;
    g_proj.m[1][1] = f;
    g_proj.m[2][2] = (zf + zn) / (zn - zf);
    g_proj.m[2][3] = -1.0f;
    g_proj.m[3][2] = 2.0f * zf * zn / (zn - zf);
    g_dirty = 1;
}

void dl_set_modelview_yrot(float a, float tx, float ty, float tz)
{
    float c = cosf(a), s = sinf(a);
    mat_identity(&g_mv);
    g_mv.m[0][0] = c;  g_mv.m[0][2] = -s;
    g_mv.m[2][0] = s;  g_mv.m[2][2] = c;
    g_mv.m[3][0] = tx; g_mv.m[3][1] = ty; g_mv.m[3][2] = tz;
    g_dirty = 1;
}

static void *seg_to_ptr(u32 addr)
{
    u8 *base = g_seg[(addr >> 24) & 0xF];
    return base ? base + (addr & 0x00FFFFFF) : NULL;
}

static void update_mvp(void)
{
    if (g_dirty) { mat_mul(&g_mvp, &g_mv, &g_proj); g_dirty = 0; }
}

static void load_vertices(int v0, int n, const N64Vtx *src)
{
    update_mvp();
    for (int i = 0; i < n; i++) {
        const N64Vtx *v = &src[i];
        const float (*m)[4] = g_mvp.m;
        float x = v->x, y = v->y, z = v->z;
        float cx = x * m[0][0] + y * m[1][0] + z * m[2][0] + m[3][0];
        float cy = x * m[0][1] + y * m[1][1] + z * m[2][1] + m[3][1];
        float cz = x * m[0][2] + y * m[1][2] + z * m[2][2] + m[3][2];
        float cw = x * m[0][3] + y * m[1][3] + z * m[2][3] + m[3][3];
        ScrVtx *o = &g_vtx[v0 + i];
        o->ok = cw > 0.01f;
        if (o->ok) {
            o->sx = 320.0f + (cx / cw) * 320.0f;
            o->sy = 224.0f - (cy / cw) * 224.0f;
            o->sz = cz / cw;
        }
        o->col = GS_SETREG_RGBAQ(v->r, v->g, v->b, 0x80, 0);
    }
}

static void draw_tri(int i0, int i1, int i2)
{
    const ScrVtx *a = &g_vtx[i0], *b = &g_vtx[i1], *c = &g_vtx[i2];
    if (!(a->ok && b->ok && c->ok)) return;   // TODO: clipping de verdade
    gsKit_prim_triangle_gouraud_3d(g_gs,
        a->sx, a->sy, 1, b->sx, b->sy, 1, c->sx, c->sy, 1,
        a->col, b->col, c->col);
}

static void run(const DLCmd *pc, int depth)
{
    if (depth > MAX_DEPTH) return;

    for (;; pc++) {
        u32 w0 = pc->w0, w1 = pc->w1;
        switch (w0 >> 24) {
        case OP_VTX: {
            int n = (w0 >> 12) & 0xFF, vend = (w0 >> 1) & 0x7F, v0 = vend - n;
            const N64Vtx *src = seg_to_ptr(w1);
            if (src && v0 >= 0 && vend <= MAX_VTX) load_vertices(v0, n, src);
            break;
        }
        case OP_TRI1:
            draw_tri(((w0 >> 16) & 0xFF) / 2, ((w0 >> 8) & 0xFF) / 2, (w0 & 0xFF) / 2);
            break;
        case OP_TRI2:
            draw_tri(((w0 >> 16) & 0xFF) / 2, ((w0 >> 8) & 0xFF) / 2, (w0 & 0xFF) / 2);
            draw_tri(((w1 >> 16) & 0xFF) / 2, ((w1 >> 8) & 0xFF) / 2, (w1 & 0xFF) / 2);
            break;
        case OP_MTX: {
            u8 p = (w0 & 0xFF) ^ 0x01;            // F3DEX2 inverte o bit PUSH
            const u16 *src = seg_to_ptr(w1);
            if (!src) break;
            Mat4 m; mat_from_n64(&m, src);
            if (p & 0x04) {                        // projecao
                if (p & 0x02) g_proj = m; else mat_mul(&g_proj, &m, &g_proj);
            } else {                               // modelview
                if ((p & 0x01) && g_sp < MTX_STACK) g_stack[g_sp++] = g_mv;
                if (p & 0x02) g_mv = m; else mat_mul(&g_mv, &m, &g_mv);
            }
            g_dirty = 1;
            break;
        }
        case OP_POPMTX: {
            int n = (int)(w1 / 64);
            while (n-- > 0 && g_sp > 0) g_mv = g_stack[--g_sp];
            g_dirty = 1;
            break;
        }
        case OP_DL: {
            const DLCmd *sub = seg_to_ptr(w1);
            if (sub) run(sub, depth + 1);
            if ((w0 >> 16) & 0xFF) return;         // flag != 0: branch
            break;
        }
        case OP_ENDDL:
            return;
        case OP_SETTIMG:    /* TODO: registrar textura fonte */ break;
        case OP_SETCOMBINE: /* TODO: aproximar combinador */    break;
        default: break;
        }
    }
}

void dl_run(const DLCmd *list) { run(list, 0); }
