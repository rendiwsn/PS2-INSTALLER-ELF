EE_BIN = MENU.ELF
IRX = iomanX bdm bdmfs_fatfs usbd usbmass_bd
EE_OBJS = main.o $(IRX:=_irx.o)
EE_LIBS = -ldebug -lpad -lpatches -lelf-loader

all: $(EE_BIN)

# ubah driver IOP (.irx) menjadi file C agar tertanam di dalam ELF
%_irx.c:
	$(PS2SDK)/bin/bin2c $(PS2SDK)/iop/irx/$*.irx $@ $*_irx

clean:
	rm -f $(EE_BIN) $(EE_OBJS) *_irx.c

include $(PS2SDK)/samples/Makefile.pref
include $(PS2SDK)/samples/Makefile.eeglobal
