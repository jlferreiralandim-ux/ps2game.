EE_BIN = game.elf
EE_OBJS = main.o dl_interp.o rom.o yaz0.o usbd_irx.o usbhdfsd_irx.o
EE_LIBS = -lgskit -ldmakit -lpad -lpatches -lm -lc -lkernel

all: $(EE_BIN)

# Modulos IOP embutidos no ELF (USB), necessarios para ler a ROM do pendrive
usbd_irx.c: $(PS2SDK)/iop/irx/usbd.irx
	$(PS2SDK)/bin/bin2c $< $@ usbd_irx

usbhdfsd_irx.c: $(PS2SDK)/iop/irx/usbhdfsd.irx
	$(PS2SDK)/bin/bin2c $< $@ usbhdfsd_irx

clean:
	rm -f $(EE_BIN) $(EE_OBJS) usbd_irx.c usbhdfsd_irx.c game.iso
	rm -rf iso

# Instala em um pendrive montado em $(USB): copia o ELF para APPS/ do OPL
# uso: make install USB=/caminho/do/pendrive
install: $(EE_BIN)
	mkdir -p $(USB)/APPS/MeuJogo
	cp $(EE_BIN) $(USB)/APPS/MeuJogo/game.elf
	cp title.cfg $(USB)/APPS/MeuJogo/title.cfg

include $(PS2SDK)/samples/Makefile.pref
include $(PS2SDK)/samples/Makefile.eeglobal
