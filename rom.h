#ifndef ROM_H
#define ROM_H

#include <stdio.h>
#include <tamtypes.h>
#include "dl_interp.h"

// Leitor de ROM do N64 por streaming (o arquivo e grande demais para os 32 MB de RAM).
// Aceita os tres formatos comuns e converte para big-endian ao ler:
//   .z64 (big-endian), .v64 (bytes trocados de 2 em 2), .n64 (palavras de 4 bytes invertidas)
typedef enum { ROM_Z64, ROM_V64, ROM_N64 } RomFmt;

typedef struct {
    FILE *f;
    RomFmt fmt;
    u32 size;
} Rom;

int  rom_open(Rom *r, const char *path);                 // 0 = ok
void rom_close(Rom *r);
int  rom_read(Rom *r, u32 off, void *dst, u32 len);      // bytes crus em ordem big-endian
int  rom_read_vtx(Rom *r, u32 off, N64Vtx *out, int n);  // converte para a struct nativa
int  rom_read_dl(Rom *r, u32 off, DLCmd *out, int n);    // converte comandos de 8 bytes
void rom_get_title(Rom *r, char out[21]);                // nome interno (offset 0x20)

#endif
