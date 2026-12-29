#ifndef PS2CTL_H
#define PS2CTL_H
#include "nu2.h"

#define PAD_FILE "..\\nu2.ps2\\nups2\\ps2ctl.c"
#define PAD_DMA_ALIGN 64
#define PAD_EXTRA_SPACE 2048
#define PAD_CENTRE 128
#define PAD_RANGE 255
#define PAD_DEAD_ZONE 32
#define PAD_ACTUATORS 6
#define PAD_UNUSED 0xff
#define PAD_RECORD_MARGIN 2

int scePadPortOpen(int port, int slot, void *buffer);
int scePadPortClose(int port, int slot);
int scePadSetActDirect(int port, int slot, unsigned char *motors);
int DeadZoneValue(int value);
enum {
    PAD_IDENTIFY, PAD_QUERY_MODES, PAD_SET_MODE, PAD_WAIT_MODE, PAD_ALIGN,
    PAD_WAIT_ALIGN, PAD_QUERY_PRESS, PAD_ENTER_PRESS, PAD_WAIT_PRESS, PAD_READY
};
enum { PAD_DISCONNECTED = 0, PAD_FINDCTP1 = 2, PAD_STABLE = 6 };
enum { PAD_MODE_ID = 1, PAD_MODE_EXID = 2, PAD_MODE_TABLE = 4 };
enum { PAD_DIGITAL = 4, PAD_ANALOGUE = 7 };
enum { PAD_REQ_COMPLETE, PAD_REQ_FAILED };
#define PAD_LOCK 3
#define PAD_DUALSHOCK 1
#define PAD_ALL_BUTTONS 0xffff

int scePadGetState(int port, int slot);
int scePadInfoMode(int port, int slot, int info, int index);
int scePadSetMainMode(int port, int slot, int mode, int lock);
int scePadGetReqState(int port, int slot);
int scePadInfoAct(int port, int slot, int actuator, int info);
int scePadSetActAlign(int port, int slot, u_char *map);
int scePadInfoPressMode(int port, int slot);
int scePadEnterPressMode(int port, int slot);
int scePadRead(int port, int slot, u_char *data);
#endif
