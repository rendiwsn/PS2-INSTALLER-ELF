#include <tamtypes.h>
#include <kernel.h>
#include <sifrpc.h>
#include <iopcontrol.h>
#include <iopheap.h>
#include <loadfile.h>
#include <sbv_patches.h>
#include <libpad.h>
#include <elf-loader.h>
#include <debug.h>
#include <stdio.h>
#include <unistd.h>

#define IRX(n) extern unsigned char n##_irx[]; extern unsigned int size_##n##_irx;
IRX(iomanX) IRX(bdm) IRX(bdmfs_fatfs) IRX(usbd) IRX(usbmass_bd)
#define LOAD(n) SifExecModuleBuffer(n##_irx, size_##n##_irx, 0, NULL, NULL)

typedef struct { const char *label; const char *file; } Item;

/* Ubah nama file di sini sesuai installer milikmu */
static const Item items[] = {
    {"FMCBinst-1953", "FMCBinst-1953/FMCBInstaller.elf"},
    {"FMCBinst-1963", "FMCBinst-1963/FMCBInstaller.elf"},
    {"FMCBinst-1964", "FMCBinst-1964/FMCBInstaller.elf"},
    {"FMCBinst-1965", "FMCBinst-1965/FMCBInstaller.elf"},
    {"FMCBinst-1966", "FMCBinst-1966/FMCBInstaller.elf"},
    {"Free_McBoot_1.8b", "Free_McBoot_1.8b/FREE_MCBOOT.ELF"},
    {"FunTuna-Fork_Installer", "FunTuna-Fork_Installer.ELF"},
    {"OPENGATE OPL 1.2", "OPENGATE OPL 1.2.ELF"},
    {"OPENGATE_INSTALLER", "OPENGATE_INSTALLER.ELF"},
    {"OPENGATE_PS2LAUNCHER", "OPENGATE_PS2LAUNCHER.ELF"},
};
#define COUNT ((int)(sizeof(items) / sizeof(items[0])))

static const char *folders[] = {"mass:/INSTALLER/", "mc0:/INSTALLER/", "mc1:/INSTALLER/"};

static char padBuf[256] __attribute__((aligned(64)));

static void init(void)
{
    SifInitRpc(0);
    while (!SifIopReset("", 0)) {}
    while (!SifIopSync()) {}
    SifInitRpc(0);
    SifLoadFileInit();
    SifInitIopHeap();
    sbv_patch_enable_lmb();

    SifLoadModule("rom0:SIO2MAN", 0, NULL);
    SifLoadModule("rom0:MCMAN", 0, NULL);
    SifLoadModule("rom0:MCSERV", 0, NULL);
    SifLoadModule("rom0:PADMAN", 0, NULL);

    LOAD(iomanX);
    LOAD(bdm);
    LOAD(bdmfs_fatfs);
    LOAD(usbd);
    LOAD(usbmass_bd);
    sleep(2); /* tunggu USB terbaca */

    padInit(0);
    padPortOpen(0, 0, padBuf);
}

static u16 readPad(void)
{
    struct padButtonStatus b;
    int state = padGetState(0, 0);

    if (state != PAD_STATE_STABLE && state != PAD_STATE_FINDCTP1)
        return 0;
    if (!padRead(0, 0, &b))
        return 0;
    return 0xffff ^ b.btns;
}

static void draw(int sel, const char *msg)
{
    int i;

    scr_clear();
    scr_printf("\n\n   MENU INSTALLER PS2\n\n");
    for (i = 0; i < COUNT; i++)
        scr_printf("   %s %s\n", i == sel ? ">" : " ", items[i].label);
    scr_printf("\n   Atas/Bawah: pilih   X: jalankan\n\n   %s\n", msg);
}

static void launch(const Item *it)
{
    char path[128];
    unsigned int i;

    for (i = 0; i < sizeof(folders) / sizeof(folders[0]); i++) {
        FILE *f;

        snprintf(path, sizeof(path), "%s%s", folders[i], it->file);
        f = fopen(path, "rb");
        if (f != NULL) {
            fclose(f);
            padPortClose(0, 0);
            padEnd();
            LoadELFFromFile(path, 0, NULL);
            /* sampai di sini berarti gagal */
            padInit(0);
            padPortOpen(0, 0, padBuf);
            return;
        }
    }
}

int main(void)
{
    int sel = 0;
    u16 old = 0;
    const char *msg = "";

    init();
    init_scr();
    draw(sel, msg);

    for (;;) {
        u16 now = readPad();
        u16 pressed = now & ~old;
        old = now;

        if (pressed & PAD_UP) {
            sel = (sel + COUNT - 1) % COUNT;
            draw(sel, msg = "");
        }
        if (pressed & PAD_DOWN) {
            sel = (sel + 1) % COUNT;
            draw(sel, msg = "");
        }
        if (pressed & PAD_CROSS) {
            draw(sel, "Memuat...");
            launch(&items[sel]);
            draw(sel, msg = "Gagal: file tidak ada atau tidak bisa dimuat.");
        }
        usleep(16000);
    }
    return 0;
}
