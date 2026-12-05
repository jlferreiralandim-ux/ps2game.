// Modo ELF para o menu APPS do OPL: reseta o IOP, carrega USB + controle,
// espera o pendrive (mass:) e desenha o triangulo de teste.
#include <kernel.h>
#include <sifrpc.h>
#include <loadfile.h>
#include <iopcontrol.h>
#include <sbv_patches.h>
#include <unistd.h>
#include <stdio.h>
#include <gsKit.h>
#include <dmaKit.h>
#include <libpad.h>
#include "dl_interp.h"
#include "rom.h"

extern unsigned char usbd_irx[];      extern unsigned int size_usbd_irx;
extern unsigned char usbhdfsd_irx[];  extern unsigned int size_usbhdfsd_irx;

static char padBuf[256] __attribute__((aligned(64)));

static void init_iop(void)
{
    SifInitRpc(0);
    while (!SifIopReset("", 0)) {}
    while (!SifIopSync()) {}
    SifInitRpc(0);
    sbv_patch_enable_lmb();
    sbv_patch_disable_prefix_check();

    SifLoadModule("rom0:SIO2MAN", 0, NULL);
    SifLoadModule("rom0:PADMAN", 0, NULL);
    SifExecModuleBuffer(usbd_irx, size_usbd_irx, 0, NULL, NULL);
    SifExecModuleBuffer(usbhdfsd_irx, size_usbhdfsd_irx, 0, NULL, NULL);

    padInit(0);
    padPortOpen(0, 0, padBuf);
}

static unsigned int read_pad(void)
{
    struct padButtonStatus b;
    int state = padGetState(0, 0);
    if (state != PAD_STATE_STABLE && state != PAD_STATE_FINDCTP1) return 0;
    if (padRead(0, 0, &b) == 0) return 0;
    return 0xffff ^ b.btns;
}

// O USB demora para aparecer: tenta por ~10 s
static int open_rom_wait(Rom *rom, const char *path)
{
    for (int i = 0; i < 10; i++) {
        if (rom_open(rom, path) == 0) return 0;
        sleep(1);
    }
    return -1;
}

// Dados de teste
static N64Vtx verts[3] = {
    {  0,  60, 0, 0, 0, 0, 0xFF, 0x30, 0x30, 0xFF },
    {-60, -40, 0, 0, 0, 0, 0x30, 0xFF, 0x30, 0xFF },
    { 60, -40, 0, 0, 0, 0, 0x30, 0x30, 0xFF, 0xFF },
};

static DLCmd test_dl[] = {
    { (OP_VTX << 24) | (3 << 12) | (3 << 1), 0x01000000 },
    { (OP_TRI1 << 24) | (0 << 16) | (2 << 8) | 4, 0 },
    { (OP_ENDDL << 24), 0 },
};

int main(void)
{
    init_iop();

    GSGLOBAL *gs = gsKit_init_global();
    gs->Mode = GS_MODE_NTSC;
    gs->Width = 640;
    gs->Height = 448;
    gs->PSM = GS_PSM_CT16;
    gs->PSMZ = GS_PSMZ_16S;
    gs->DoubleBuffering = GS_SETTING_ON;
    gs->ZBuffering = GS_SETTING_OFF;

    dmaKit_init(D_CTRL_RELE_OFF, D_CTRL_MFD_OFF, D_CTRL_STS_UNSPEC,
                D_CTRL_STD_OFF, D_CTRL_RCYC_8, 1 << DMA_CHANNEL_GIF);
    dmaKit_chan_init(DMA_CHANNEL_GIF);
    gsKit_init_screen(gs);
    gsKit_mode_switch(gs, GS_ONESHOT);

    // ROM do proprio usuario, em mass:/rom.z64 (opcional neste teste)
    Rom rom;
    if (open_rom_wait(&rom, "mass:/rom.z64") == 0) {
        char title[21];
        rom_get_title(&rom, title);
        printf("ROM encontrada: %s (%u bytes)\n", title, (unsigned)rom.size);
        rom_close(&rom);
    } else {
        printf("Nenhuma ROM em mass:/rom.z64 (ok para o teste do triangulo)\n");
    }

    dl_init(gs);
    dl_set_segment(1, verts);
    dl_perspective(60.0f, 640.0f / 448.0f, 10.0f, 1000.0f);

    float ang = 0, dist = 200;
    u64 bg = GS_SETREG_RGBAQ(0x20, 0x20, 0x40, 0x80, 0);

    while (1) {
        unsigned int p = read_pad();
        if (p & PAD_UP)   dist -= 2;
        if (p & PAD_DOWN) dist += 2;
        ang += 0.02f;

        dl_begin_frame();
        dl_set_modelview_yrot(ang, 0, 0, -dist);

        gsKit_clear(gs, bg);
        dl_run(test_dl);
        gsKit_queue_exec(gs);
        gsKit_sync_flip(gs);
    }
    return 0;
}
