#include "nups2.h"

/* Bring up the IOP services once. Only NUSOUND is optional. */
void NuPs2InitIOP(void)
{
    static int initialised = 0;

    if (initialised)
        return;
    initialised = 1;

    if (NuFileSifLoadModule("SIO2MAN.IRX", 0, NULL) < 0) {
        printf("Can't load module sio2man\n");
        Exit(0);
    }
    printf("Loaded module sio2man\n");

    if (NuFileSifLoadModule("PADMAN.IRX", 0, NULL) < 0) {
        printf("Can't load module padman\n");
        Exit(0);
    }
    printf("Loaded module padman\n");

    if (NuFileSifLoadModule("MCMAN.IRX", 0, NULL) < 0) {
        printf("Can't load module mcman\n");
        Exit(0);
    }
    printf("Loaded module mcman\n");

    if (NuFileSifLoadModule("MCSERV.IRX", 0, NULL) < 0) {
        printf("Can't load module mcserv\n");
        Exit(0);
    }
    printf("Loaded module mcserv\n");

    if (NuFileSifLoadModule("LIBSD.IRX", 0, NULL) < 0) {
        printf("Can't load module libsd\n");
        Exit(0);
    }
    printf("Loaded module libsd\n");

    nusound_irx_loaded = 1;
    if (NuFileSifLoadModule("NUSOUND.IRX", 0, NULL) < 0) {
        printf("Can't load module nusound - sound services will be denied\n");
        nusound_irx_loaded = 0;
    }
    printf("Loaded module nusound\n");

    if (NuFileSifLoadModule("SDRDRV.IRX", 0, NULL) < 0) {
        printf("Can't load module sdrdrv\n");
        Exit(0);
    }
    printf("Loaded module sdrdrv\n");

    printf("sceMcInit result %d\n", sceMcInit());
    scePadInit(0);
    sceSifInitIopHeap();
    sceSdRemoteInit();
}
