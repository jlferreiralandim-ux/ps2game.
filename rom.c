#include "rom.h"
#include <stdlib.h>
#include <string.h>

static u16 be16(const u8 *p) { return (u16)((p[0] << 8) | p[1]); }
static u32 be32(const u8 *p) { return ((u32)p[0] << 24) | ((u32)p[1] << 16) | ((u32)p[2] << 8) | p[3]; }

int rom_open(Rom *r, const char *path)
{
    u8 h[4];
    memset(r, 0, sizeof(*r));
    r->f = fopen(path, "rb");
    if (!r->f) return -1;
    if (fread(h, 1, 4, r->f) != 4) { fclose(r->f); return -2; }

    if      (h[0] == 0x80 && h[1] == 0x37 && h[2] == 0x12 && h[3] == 0x40) r->fmt = ROM_Z64;
    else if (h[0] == 0x37 && h[1] == 0x80 && h[2] == 0x40 && h[3] == 0x12) r->fmt = ROM_V64;
    else if (h[0] == 0x40 && h[1] == 0x12 && h[2] == 0x37 && h[3] == 0x80) r->fmt = ROM_N64;
    else { fclose(r->f); return -3; }   // nao parece uma ROM de N64

    fseek(r->f, 0, SEEK_END);
    r->size = (u32)ftell(r->f);
    return 0;
}

void rom_close(Rom *r) { if (r->f) fclose(r->f); r->f = NULL; }

int rom_read(Rom *r, u32 off, void *dst, u32 len)
{
    u32 a0 = off & ~3u, a1 = (off + len + 3) & ~3u, n = a1 - a0;
    if (off + len > r->size) return -1;

    u8 *tmp = malloc(n);
    if (!tmp) return -2;
    fseek(r->f, a0, SEEK_SET);
    if (fread(tmp, 1, n, r->f) != n) { free(tmp); return -3; }

    if (r->fmt == ROM_V64) {
        for (u32 i = 0; i < n; i += 2) { u8 t = tmp[i]; tmp[i] = tmp[i + 1]; tmp[i + 1] = t; }
    } else if (r->fmt == ROM_N64) {
        for (u32 i = 0; i < n; i += 4) {
            u8 a = tmp[i], b = tmp[i + 1];
            tmp[i] = tmp[i + 3]; tmp[i + 1] = tmp[i + 2]; tmp[i + 2] = b; tmp[i + 3] = a;
        }
    }
    memcpy(dst, tmp + (off - a0), len);
    free(tmp);
    return 0;
}

int rom_read_vtx(Rom *r, u32 off, N64Vtx *out, int n)
{
    u8 *raw = malloc((size_t)n * 16);
    if (!raw) return -2;
    int rc = rom_read(r, off, raw, n * 16);
    if (rc == 0) {
        for (int i = 0; i < n; i++) {
            const u8 *p = raw + i * 16;
            out[i].x = (s16)be16(p);      out[i].y = (s16)be16(p + 2);
            out[i].z = (s16)be16(p + 4);  out[i].flag = be16(p + 6);
            out[i].s = (s16)be16(p + 8);  out[i].t = (s16)be16(p + 10);
            out[i].r = p[12]; out[i].g = p[13]; out[i].b = p[14]; out[i].a = p[15];
        }
    }
    free(raw);
    return rc;
}

int rom_read_dl(Rom *r, u32 off, DLCmd *out, int n)
{
    u8 *raw = malloc((size_t)n * 8);
    if (!raw) return -2;
    int rc = rom_read(r, off, raw, n * 8);
    if (rc == 0)
        for (int i = 0; i < n; i++) { out[i].w0 = be32(raw + i * 8); out[i].w1 = be32(raw + i * 8 + 4); }
    free(raw);
    return rc;
}

void rom_get_title(Rom *r, char out[21])
{
    memset(out, 0, 21);
    rom_read(r, 0x20, out, 20);
    for (int i = 19; i >= 0 && (out[i] == ' ' || out[i] == 0); i--) out[i] = 0;
}
