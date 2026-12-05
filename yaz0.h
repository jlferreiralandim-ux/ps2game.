#ifndef YAZ0_H
#define YAZ0_H

#include <tamtypes.h>

// Tamanho descomprimido declarado no cabecalho, ou -1 se nao for Yaz0
int yaz0_size(const u8 *src, u32 src_len);

// Descomprime para dst. Retorna o tamanho gerado ou um codigo negativo em caso de erro.
int yaz0_decompress(const u8 *src, u32 src_len, u8 *dst, u32 dst_len);

#endif
