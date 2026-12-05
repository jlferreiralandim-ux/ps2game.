#ifndef DL_INTERP_H
#define DL_INTERP_H

#include <gsKit.h>
#include <tamtypes.h>

// Comando de display list: duas palavras de 32 bits (ja em little-endian)
typedef struct { u32 w0, w1; } DLCmd;

// Vertice no formato do N64 (16 bytes), apos byte swap
typedef struct {
    s16 x, y, z;
    u16 flag;
    s16 s, t;
    u8 r, g, b, a;
} N64Vtx;

// Opcodes estilo F3DEX2
enum {
    OP_NOOP    = 0x00,
    OP_VTX     = 0x01,
    OP_TRI1    = 0x05,
    OP_TRI2    = 0x06,
    OP_POPMTX  = 0xD8,
    OP_MTX     = 0xDA,
    OP_DL      = 0xDE,
    OP_ENDDL   = 0xDF,
    OP_SETCOMBINE = 0xFC,
    OP_SETTIMG = 0xFD,
};

void dl_init(GSGLOBAL *gs);
void dl_set_segment(int seg, void *base);
void dl_begin_frame(void);                       // zera a pilha de matrizes
void dl_perspective(float fovy_deg, float aspect, float znear, float zfar);
void dl_set_modelview_yrot(float angle_rad, float tx, float ty, float tz);
void dl_run(const DLCmd *list);

#endif
