#include "ps2ctl.h"

PadRecType *PadRecInfo = NULL;
static int PadDemoEnd_BUTTONS = PAD_ALL_BUTTONS;
int PadDemoEnd = 0;

/* Close the port and release the pad and its DMA buffer. */
void NuPs2ClosePad(NUPAD *pad)
{
    scePadPortClose(pad->port, pad->slot);
    NuMemFreeFn(pad, PAD_FILE, 142);
}

/* Initialise the sticks and actuator map, then open the port. */
NUPAD *NuPs2OpenPad(int port, int slot)
{
    NUPAD *pad;
    int i;
    void *buffer;

    NuPs2InitIOP();
    pad = NuMemAllocFn(sizeof(NUPAD) + PAD_EXTRA_SPACE, PAD_FILE, 164);
    if (pad) {
        memset(pad, 0, sizeof(NUPAD));
        pad->port = port;
        pad->slot = slot;
        pad->stage = PAD_IDENTIFY;
        pad->l_rx = 1.0f;
        pad->l_dx = 0.1f;
        pad->l_ry = 1.0f;
        pad->l_dy = 0.1f;
        pad->r_rx = 1.0f;
        pad->r_dx = 0.1f;
        pad->r_ry = 1.0f;
        pad->r_dy = 0.1f;
        for (i = 0; i < PAD_ACTUATORS; i++) {
            pad->act_direct[i] = 0;
            pad->act_align[i] = PAD_UNUSED;
        }
        pad->act_align[0] = 0;
        pad->act_align[1] = 1;
        buffer = (void *)(((unsigned int)pad->dmabuff + PAD_DMA_ALIGN - 1) & -PAD_DMA_ALIGN);
        if (!scePadPortOpen(pad->port, pad->slot, buffer)) {
            NuMemFreeFn(pad, PAD_FILE, 194);
            pad = NULL;
        }
    }
    return pad;
}

/* Apply the fixed dead zone to a centred reading. */
static inline int FixedDeadZone(int value)
{
    if (value > 0) {
        if (value < PAD_DEAD_ZONE)
            value = 0;
        else
            value = (value - PAD_DEAD_ZONE) * PAD_RANGE / (PAD_RANGE - PAD_DEAD_ZONE);
    } else {
        if (value > -PAD_DEAD_ZONE)
            value = 0;
        else
            value = (value + PAD_DEAD_ZONE) * PAD_RANGE / (PAD_RANGE - PAD_DEAD_ZONE);
    }
    return value;
}

/* Update button edges from the two active-low controller bytes. */
static inline void ReadButtons(NUPAD *pad)
{
    u_int changed;

    pad->paddata = (pad->buttons_lo | (pad->buttons_hi << 8)) ^ PAD_ALL_BUTTONS;
    changed = pad->paddata ^ pad->oldpaddata;
    pad->paddata_db = pad->paddata & changed;
    pad->paddata_dbr = pad->oldpaddata & changed;
    pad->oldpaddata = pad->paddata;
}

/* Clamp the positive half of a stick axis at the dead zone. */
static inline float Positive(float value)
{
    return value < 0.0f ? 0.0f : value;
}

/* Clamp the negative half of a stick axis at the dead zone. */
static inline float Negative(float value)
{
    return value > 0.0f ? 0.0f : value;
}

/* Scale the stick axes and remove the neutral region on each side of zero. */
static inline void ReadSticks(NUPAD *pad)
{
    pad->ldx = pad->l_alg_x - PAD_CENTRE;
    pad->ldy = PAD_CENTRE - pad->l_alg_y;
    pad->rdx = pad->r_alg_x - PAD_CENTRE;
    pad->rdy = PAD_CENTRE - pad->r_alg_y;
    if (pad->deadzone) {
        pad->ldx = FixedDeadZone(pad->ldx);
        pad->ldy = FixedDeadZone(pad->ldy);
        pad->rdx = FixedDeadZone(pad->rdx);
        pad->rdy = FixedDeadZone(pad->rdy);
    }

    pad->l_nx = pad->ldx * (pad->l_rx + pad->l_dx) / PAD_CENTRE;
    pad->l_ny = pad->ldy * (pad->l_ry + pad->l_dy) / PAD_CENTRE;
    if (pad->l_nx > 0.0f) {
        pad->l_nx = Positive(pad->l_nx - pad->l_dx);
    }
    if (pad->l_nx < 0.0f) {
        pad->l_nx = Negative(pad->l_nx + pad->l_dx);
    }
    if (pad->l_ny > 0.0f) {
        pad->l_ny = Positive(pad->l_ny - pad->l_dy);
    }
    if (pad->l_ny < 0.0f) {
        pad->l_ny = Negative(pad->l_ny + pad->l_dy);
    }

    pad->r_nx = pad->rdx * (pad->r_rx + pad->r_dx) / PAD_CENTRE;
    pad->r_ny = pad->rdy * (pad->r_ry + pad->r_dy) / PAD_CENTRE;
    if (pad->r_nx > 0.0f) {
        pad->r_nx = Positive(pad->r_nx - pad->r_dx);
    }
    if (pad->r_nx < 0.0f) {
        pad->r_nx = Negative(pad->r_nx + pad->r_dx);
    }
    if (pad->r_ny > 0.0f) {
        pad->r_ny = Positive(pad->r_ny - pad->r_dy);
    }
    if (pad->r_ny < 0.0f) {
        pad->r_ny = Negative(pad->r_ny + pad->r_dy);
    }
}

/* Advance the controller handshake, poll input, and record or replay port zero. */
int NuPs2ReadPad(NUPAD *pad)
{
    int state, id, previous_id;
    u_int previous = pad->oldpaddata;
    int playback;

    state = scePadGetState(pad->port, pad->slot);
    if (state == PAD_DISCONNECTED) {
        pad->stage = PAD_IDENTIFY;
        pad->analogue_sticks = 0;
        pad->analogue_buttons = 0;
        pad->valid = 0;
    } else {
        switch (pad->stage) {
        case PAD_IDENTIFY:
            pad->analogue_sticks = 0;
            pad->analogue_buttons = 0;
            pad->valid = 0;
            pad->id = scePadInfoMode(pad->port, pad->slot, PAD_MODE_ID, 0);
            if (!pad->id)
                break;
            id = scePadInfoMode(pad->port, pad->slot, PAD_MODE_EXID, 0);
            if (id > 0)
                pad->id = id;
            switch (pad->id) {
            case PAD_DIGITAL: pad->stage = PAD_QUERY_MODES; break;
            case PAD_ANALOGUE: pad->stage = PAD_ALIGN; break;
            default: pad->stage = PAD_READY; break;
            }
            break;
        case PAD_QUERY_MODES:
            if (scePadInfoMode(pad->port, pad->slot, PAD_MODE_TABLE, -1))
                pad->stage = PAD_SET_MODE;
            else
                pad->stage = PAD_READY;
            break;
        case PAD_SET_MODE:
            if (scePadSetMainMode(pad->port, pad->slot, PAD_DUALSHOCK, PAD_LOCK) == 1)
                pad->stage = PAD_WAIT_MODE;
            break;
        case PAD_WAIT_MODE:
            if (scePadGetReqState(pad->port, pad->slot) == PAD_REQ_FAILED)
                pad->stage = PAD_SET_MODE;
            if (scePadGetReqState(pad->port, pad->slot) == PAD_REQ_COMPLETE)
                pad->stage = PAD_IDENTIFY;
            break;
        case PAD_ALIGN:
            if (!scePadInfoAct(pad->port, pad->slot, -1, 0))
                pad->stage = PAD_READY;
            else if (scePadSetActAlign(pad->port, pad->slot, pad->act_align))
                pad->stage = PAD_WAIT_ALIGN;
            break;
        case PAD_WAIT_ALIGN:
            if (scePadGetReqState(pad->port, pad->slot) == PAD_REQ_FAILED)
                pad->stage = PAD_ALIGN;
            if (scePadGetReqState(pad->port, pad->slot) == PAD_REQ_COMPLETE)
                pad->stage = PAD_QUERY_PRESS;
            break;
        case PAD_QUERY_PRESS:
            pad->analogue_sticks = 1;
            if (scePadInfoPressMode(pad->port, pad->slot) == 1)
                pad->stage = PAD_ENTER_PRESS;
            else
                pad->stage = PAD_READY;
            break;
        case PAD_ENTER_PRESS:
            if (scePadEnterPressMode(pad->port, pad->slot) == 1)
                pad->stage = PAD_WAIT_PRESS;
            break;
        case PAD_WAIT_PRESS:
            if (scePadGetReqState(pad->port, pad->slot) == PAD_REQ_FAILED)
                pad->stage = PAD_ENTER_PRESS;
            if (scePadGetReqState(pad->port, pad->slot) == PAD_REQ_COMPLETE) {
                pad->analogue_buttons = 1;
                pad->stage = PAD_READY;
            }
            break;
        default:
            if (state == PAD_STABLE || state == PAD_FINDCTP1) {
                previous_id = pad->read_id;
                if (scePadRead(pad->port, pad->slot, &pad->ok) <= 0) {
                    pad->buttons_hi = 0;
                    pad->buttons_lo = 0;
                }
                ReadButtons(pad);
                if (pad->analogue_sticks)
                    ReadSticks(pad);
                else {
                    pad->l_alg_x = pad->l_alg_y = pad->r_alg_x = pad->r_alg_y = PAD_CENTRE;
                    pad->ldx = pad->ldy = pad->rdx = pad->rdy = 0;
                    pad->l_nx = pad->l_ny = 0.0f;
                }
                pad->valid = 1;
                if (previous_id && pad->read_id != previous_id) {
                    pad->stage = PAD_IDENTIFY;
                    pad->analogue_sticks = 0;
                    pad->analogue_buttons = 0;
                    pad->valid = 0;
                    pad->paddata = 0;
                }
            }
            break;
        }
    }
    if (!pad->valid) {
        pad->paddata = pad->paddata_db = pad->paddata_dbr = pad->oldpaddata = 0;
        pad->ldx = pad->ldy = pad->rdx = pad->rdy = 0;
        pad->l_nx = pad->l_ny = 0.0f;
        pad->r_nx = pad->r_ny = 0.0f;
        pad->r_alg_x = pad->r_alg_y = pad->l_alg_x = pad->l_alg_y = PAD_CENTRE;
        pad->l_algpad_r = pad->l_algpad_l = pad->l_algpad_u = pad->l_algpad_d = 0;
        pad->r_algpad_u = pad->r_algpad_r = pad->r_algpad_d = pad->r_algpad_l = 0;
        pad->l1_alg = pad->r1_alg = pad->l2_alg = pad->r2_alg = 0;
    }

    if (PadRecInfo && pad->port == 0) {
        playback = 0;
        if (PadRecInfo->padmode == NUPAD_RECORD && PadRecInfo->padpointer < PadRecInfo->padsize) {
            if (pad->valid) {
                memcpy(&PadRecInfo->PadRecData[PadRecInfo->padpointer++], &pad->ok, sizeof(NUPADREC));
            } else {
                pad->buttons_hi = 0;
                memcpy(&PadRecInfo->PadRecData[PadRecInfo->padpointer++], &pad->ok, sizeof(NUPADREC));
            }
        }
        if (PadRecInfo->padmode == NUPAD_PLAY) {
            pad->valid = 1;
            pad->oldpaddata = previous;
            if (pad->paddata & PadDemoEnd_BUTTONS)
                PadDemoEnd = 1;
            if (PadRecInfo->padpointer < PadRecInfo->padend - PAD_RECORD_MARGIN) {
                memcpy(&pad->ok, &PadRecInfo->PadRecData[PadRecInfo->padpointer++], sizeof(NUPADREC));
            } else {
                memcpy(&pad->ok, &PadRecInfo->PadRecData[PadRecInfo->padpointer], sizeof(NUPADREC));
                PadDemoEnd = 1;
            }
            if (pad->buttons_hi)
                playback = 1;
            else
                pad->valid = 0;
        }
        if (playback) {
            ReadButtons(pad);
            ReadSticks(pad);
        }
    }
    return pad->valid;
}

/* Switch the small motor and set the strength of the large motor. */
void NuPs2PadSetMotors(NUPAD *pad, int small, int big)
{
    if (pad->analogue_sticks) {
        pad->act_direct[0] = small > 0;
        pad->act_direct[1] = big;
        scePadSetActDirect(pad->port, pad->slot, pad->act_direct);
    }
}

/* Select the buttons that stop demo playback. */
void NuSetPadDemoEndButtons(int buttons)
{
    PadDemoEnd_BUTTONS = buttons;
}

/* Centre a raw stick reading and rescale the part outside the dead zone. */
int NuPs2ApplyDeadZone(int value, int zone)
{
    value -= PAD_CENTRE;
    if (value > 0) {
        if (value < zone)
            value = 0;
        else
            value = (value - zone) * PAD_RANGE / (PAD_RANGE - zone);
    } else {
        if (value > -zone)
            value = 0;
        else
            value = (value + zone) * PAD_RANGE / (PAD_RANGE - zone);
    }
    return value;
}

/* Prepare the recording buffer and optionally load a demo. */
void InitPadPlayRecord(char *name, NURECMODE mode, int size, PadRecType *buffer)
{
    if (!PadRecInfo)
        PadRecInfo = buffer;
    memset(PadRecInfo, 0, size * sizeof(NUPADREC));
    PadDemoEnd = 0;
    if (name && mode == NUPAD_PLAY) {
        if (!NuFileLoadBuffer(name, PadRecInfo, sizeof(PadRecType)))
            PadDemoEnd = 1;
    }
    PadRecInfo->padmode = mode;
    PadRecInfo->padsize = size - PAD_RECORD_MARGIN;
    PadRecInfo->padpointer = 0;
}

/* Save captures with the playback end position in the header. */
void SavePadRecord(char *name)
{
    NUFILE file;

    if (PadRecInfo && name && PadRecInfo->padmode == NUPAD_RECORD) {
        PadRecInfo->padend = PadRecInfo->padpointer -= PAD_RECORD_MARGIN;
        file = NuFileOpen(name, NUFILE_WRITE);
        if (file) {
            NuFileWrite(file, PadRecInfo, (PadRecInfo->padend + PAD_RECORD_MARGIN) * sizeof(NUPADREC));
            NuFileClose(file);
        }
        PadRecInfo->padpointer += PAD_RECORD_MARGIN;
    }
}

/* Return the current position in the recording. */
int PadRecPtr(void)
{
    if (PadRecInfo)
        return PadRecInfo->padpointer;
    return 0;
}

/* Report whether playback has ended. */
int NuPs2PadDemoEnd(void)
{
    return PadDemoEnd;
}

/* Detach the recording buffer. */
void PadPlayOff(void)
{
    PadRecInfo = NULL;
}

/* Filter a stick reading with the preset dead zone. */
int DeadZoneValue(int value)
{
    return FixedDeadZone(value);
}
