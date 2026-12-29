#include "nu2.h"

extern short IOPCommandData[];
extern unsigned short senddata[];
extern int sbuff2[];
NUSOUND_FILENAME_INFO *ADPCM_FileNames;
int NUSOUND_MAXFILEINFO;
int fileinfo_cnt;
int IOP_Cnt;
int SOUND_STEREO_READY_FLAG;
int SOUND_CD_STATUS;
int SOUND_STREAM_CD_ACCESS;
int SOUND_IOP_REQUEST_LOAD;
int SOUND_STREAM_STATUS;
int SOUND_SFX_TRANSFER_STATUS;
int SOUND_SFX_TRANSFER_END;
int SOUND_SHUTOFF_STATUS;
unsigned char SOUND_SPUKeyStatus[48];
int SOUND_STREAM_SPU_CHAN[4];
int SOUND_STREAM_ID[4];
int SOUND_STREAM_SPU_ADDR[4];
int SOUND_STREAM_PLAY_HALF[4];
int SOUND_STREAM_ENV[4];

void SetIOPCommand(short cmd, short count);
void SetIOPCommandEx(short cmd, short size, void *data);
int FlushIOPCommand(int wait);

/* Queues an IOP command to transfer a sound effect (parameter meanings are a guess). */
void SOUND_TransferSFX(int sample, int dest)
{
    IOPCommandData[0] = sample;
    IOPCommandData[1] = dest;
    SetIOPCommand(6, 2);
}

/* Queues an IOP command to query sound status (parameter meaning is a guess). */
void SOUND_GetStatus(int channel)
{
    IOPCommandData[0] = channel;
    SetIOPCommand(9, 1);
}

/* Queues an IOP command to pause sound playback. */
void SOUND_Pause(void)
{
    SetIOPCommand(10, 0);
}

/* Queues an IOP command to resume sound playback. */
void SOUND_Resume(void)
{
    SetIOPCommand(11, 0);
}

/* Sends the global sound archive filename to the IOP. */
void NuSoundSetGlobalDat(char *name)
{
    SetIOPCommandEx(30, strlen(name) + 1, name);
}

/* Sends the local sound archive filename to the IOP. */
void NuSoundSetLocalDat(char *name)
{
    SetIOPCommandEx(31, strlen(name) + 1, name);
}

/* Copies a null-terminated table of sample info entries into ADPCM_FileNames and sends them to the IOP in batches of 12. */
void SOUND_AddSamples(NUSOUND_FILENAME_INFO *samples)
{
    int count;

    count = 12;
    while (samples->Filename[0] != '\0') {
        if (count == 0) {
            FlushIOPCommand(0);
            count = 12;
        }
        count--;
        if (fileinfo_cnt < NUSOUND_MAXFILEINFO) {
            ADPCM_FileNames[fileinfo_cnt] = *samples;
            SetIOPCommandEx(26, sizeof(NUSOUND_FILENAME_INFO), samples);
            samples++;
            fileinfo_cnt++;
        } else {
            NuErrorProlog("..\\nu2.ps2\\nusound\\nusound.c", 586)("Too many sample files");
        }
    }
    FlushIOPCommand(0);
}

/* Queues an IOP command to initialize stream playback state. */
void SOUND_InitStreamData(void)
{
    SetIOPCommand(12, 0);
}

/* Queues an IOP command to close a stream buffer (parameter meaning is a guess). */
void SOUND_CloseStreamBuffer(int stream)
{
    IOPCommandData[0] = stream;
    SetIOPCommand(15, 1);
}

/* Queues an IOP command to set the maximum number of streams. */
void SOUND_SetMaxStreamLimit(int max_streams)
{
    IOPCommandData[0] = max_streams;
    SetIOPCommand(16, 1);
}

/* Queues an IOP command to set the maximum number of samples. */
void SOUND_SetMaxSamples(int max_samples)
{
    IOPCommandData[0] = max_samples;
    SetIOPCommand(34, 1);
}

/* Queues an IOP command to allocate a stream buffer with two 32-bit parameters split into 16-bit words (parameter meanings are a guess). */
void SOUND_AllocateStreamBuffer(int stream, unsigned int size, unsigned int spu_addr)
{
    IOPCommandData[0] = stream;
    IOPCommandData[1] = size >> 16;
    IOPCommandData[2] = size;
    IOPCommandData[3] = spu_addr >> 16;
    IOPCommandData[4] = spu_addr;
    SetIOPCommand(13, 5);
}

/* Queues an IOP command to set the SPU write address. */
void SOUND_SetSPUWriteAddress(unsigned int spu_addr)
{
    IOPCommandData[0] = spu_addr >> 16;
    IOPCommandData[1] = spu_addr;
    SetIOPCommand(14, 2);
}

/* Queues a command and its 16-bit parameter words from IOPCommandData into the IOP send buffer. */
void SetIOPCommand(short cmd, short count)
{
    int i;

    if (IOP_Cnt + count + 3 >= 1024) {
        printf("*** Function:SetIOPCommand - IOP Buffer full ***\n");
    } else {
        senddata[IOP_Cnt + 1] = cmd;
        senddata[IOP_Cnt + 2] = count;
        for (i = 0; i < count; i++) {
            senddata[IOP_Cnt + i + 3] = IOPCommandData[i];
        }
        IOP_Cnt += 2;
        IOP_Cnt += count;
        senddata[0]++;
    }
}

/* Queues a command and a raw byte payload into the IOP send buffer. */
void SetIOPCommandEx(short cmd, short size, void *data)
{
    if (IOP_Cnt + size + 3 >= 1024) {
        printf("*** Function:SetIOPCommand - IOP Buffer full ***\n");
    } else {
        senddata[IOP_Cnt + 1] = cmd;
        senddata[IOP_Cnt + 2] = (size + 1) / 2;
        memcpy(&senddata[IOP_Cnt + 3], data, size);
        IOP_Cnt += 2;
        IOP_Cnt += (size + 1) / 2;
        senddata[0]++;
    }
}

/* Copies sound status globals, stream states, and packed SPU channel key states from the IOP receive buffer. */
void SOUND_CopyIOPBuffer(void)
{
    int i, j;

    SOUND_CD_STATUS = sbuff2[23];
    SOUND_SHUTOFF_STATUS = sbuff2[27];
    SOUND_STREAM_CD_ACCESS = sbuff2[0];
    SOUND_IOP_REQUEST_LOAD = sbuff2[24];
    SOUND_STREAM_STATUS = sbuff2[1];

    for (i = 0; i < 4; i++) {
        SOUND_STREAM_SPU_CHAN[i] = sbuff2[i + 2];
        SOUND_STREAM_ID[i] = sbuff2[i + 6];
        SOUND_STREAM_SPU_ADDR[i] = sbuff2[i + 10];
        SOUND_STREAM_PLAY_HALF[i] = sbuff2[i + 14];
        SOUND_STREAM_ENV[i] = sbuff2[i + 18];
    }

    SOUND_SFX_TRANSFER_STATUS = sbuff2[26];
    SOUND_SFX_TRANSFER_END = sbuff2[22];
    SOUND_STEREO_READY_FLAG = sbuff2[28];

    for (i = 0; i < 3; i++) {
        for (j = 0; j < 16; j++) {
            SOUND_SPUKeyStatus[i * 16 + j] = (sbuff2[i + 29] >> (30 - j * 2)) & 3;
        }
    }
}

/* Queues an IOP command to check and start stereo playback (parameter meanings are a guess). */
void SOUND_CheckAndStartStereo(int left_chan, int right_chan, int param)
{
    IOPCommandData[0] = left_chan;
    IOPCommandData[1] = right_chan;
    IOPCommandData[2] = param;
    SetIOPCommand(17, 3);
}

/* Queues an IOP command to cancel a pending stereo playback check. */
void SOUND_CancelCheckStereo(void)
{
    SetIOPCommand(18, 0);
}

/* Queues an IOP command to enable SPU effects with effect parameters (parameter meanings are a guess). */
void SOUND_EnableEffects(int core, int mode, int depth_left, int depth_right, int delay, int feedback)
{
    IOPCommandData[0] = core;
    IOPCommandData[1] = mode;
    IOPCommandData[2] = depth_left;
    IOPCommandData[3] = depth_right;
    IOPCommandData[4] = delay;
    IOPCommandData[5] = feedback;
    SetIOPCommand(19, 6);
}

/* Queues an IOP command to disable SPU effects on a core (parameter meaning is a guess). */
void SOUND_DisableEffects(int core)
{
    IOPCommandData[0] = core;
    SetIOPCommand(20, 1);
}

/* Queues an IOP command to set the master effect volume (parameter meanings are a guess). */
void SOUND_SetEffectMasterVolume(int core, int left, int right)
{
    IOPCommandData[0] = core;
    IOPCommandData[1] = left;
    IOPCommandData[2] = right;
    SetIOPCommand(21, 3);
}

/* Queues an IOP command to enable effects on an SPU channel. */
void SOUND_SetChannelEffectOn(int channel)
{
    IOPCommandData[0] = channel;
    SetIOPCommand(24, 1);
}

/* Queues an IOP command to disable effects on an SPU channel. */
void SOUND_SetChannelEffectOff(int channel)
{
    IOPCommandData[0] = channel;
    SetIOPCommand(25, 1);
}

/* Queues an IOP command to enable effects on all channels of a core (parameter meaning is a guess). */
void SOUND_AllChannelEffectsOn(int core)
{
    IOPCommandData[0] = core;
    SetIOPCommand(22, 1);
}

extern sceSifClientData nusound_client_data;
extern int nusound_irx_loaded;
extern int nusound_enabled;
extern int nusound_dpl_enabled;
extern float nusound_fade_start;
extern float nusound_fade_end;
extern NUVEC *NuSoundListenPos;
extern NuSoundLoopInfo NuSndLoopInfo[8];
extern int SChan;
extern int Attack;
extern int Release;

/* Inlined helper matching SOUND_SIFTransfer (defined later in this file). */
static inline int nusound_sif_transfer(int mode)
{
    sceSifCallRpc(&nusound_client_data, 0, mode, senddata, 0x800, sbuff2, 0x200, NULL, NULL);
    return sbuff2[0];
}

/* Inlined helper matching FlushIOPCommand (defined later in this file). */
static inline int nusound_flush_iop(int wait)
{
    int ret;

    ret = 0;
    SOUND_CopyIOPBuffer();
    if (sceSifCheckStatRpc(&nusound_client_data.rpcd) == 0) {
        if (senddata[0] != 0) {
            ret = nusound_sif_transfer(wait);
            IOP_Cnt = 0;
            senddata[0] = 0;
        }
    }
    return ret;
}

/* Inlined helper matching SOUND_InitIOP (defined later in this file). */
static inline void nusound_init_iop(void)
{
    int delay;

    sceSifInitRpc(0);
    while (1) {
        if (sceSifBindRpc(&nusound_client_data, 0x12345, 0) < 0) {
            printf("error: sceSifBindRpc \n");
            while (1) {
            }
        }
        delay = 10000;
        while (delay--) {
        }
        if (nusound_client_data.serve != NULL) {
            break;
        }
    }
}

/* Inlined helper matching SOUND_InitSPU (defined later in this file; media table bytes are a guess). */
static inline void nusound_init_spu(void)
{
    char buf[256];
    unsigned char media[4] = { 0, 1, 2, 3 };

    buf[0] = media[NuFileGetMediaMode()];
    buf[1] = 0;
    NuFileGetCurrentPath(&buf[2]);
    SetIOPCommandEx(7, strlen(&buf[2]) + 3, buf);
    nusound_flush_iop(0);
}

/* Inlined helper matching SOUND_StoreLocalStart (defined later in this file). */
static inline void nusound_store_local_start(void)
{
    SetIOPCommand(27, 0);
    nusound_flush_iop(0);
}

/* Inlined helper matching SOUND_RestoreLocalStart (defined later in this file). */
static inline void nusound_restore_local_start(void)
{
    SetIOPCommand(28, 0);
    nusound_flush_iop(0);
}

/* Inlined helper matching SOUND_InitAdpcmLocal (defined later in this file). */
static inline void nusound_init_adpcm_local(void)
{
    SetIOPCommand(29, 0);
    nusound_flush_iop(0);
}

/* Inlined helper matching NuSoundInitLoopInfo (defined later in this file). */
static inline void nusound_init_loop_info(void)
{
    int i;

    for (i = 0; i < 8; i++) {
        NuSndLoopInfo[i].pos = NULL;
        NuSndLoopInfo[i].chan = i + 24;
        NuSndLoopInfo[i].timer = 0;
        NuSndLoopInfo[i].active = 0;
    }
}

/* Inlined helper setting SPU channel volume via IOP command 2 (guess). */
static inline int nusound_set_channel_volume(int channel, int left, int right)
{
    if (channel >= 0 && channel < 48) {
        IOPCommandData[0] = channel;
        IOPCommandData[1] = left;
        IOPCommandData[2] = right;
        SetIOPCommand(2, 3);
        return 1;
    }
    return 0;
}

/* Inlined helper matching SOUND_FindFreeSPUChannel (defined later in this file). */
static inline int nusound_find_free_spu_channel(int first, int last)
{
    int i;
    int start;
    int chan;

    start = SChan;
    for (i = 0; i < last - first; i++) {
        chan = ((start + i - first) % (last - first)) + first;
        if (SOUND_SPUKeyStatus[chan] == 0) {
            return chan;
        }
    }
    return start;
}

/* Inlined helper matching SOUND_PlaySFX (defined later in this file). */
static inline int nusound_play_sfx(int sfx_id, int channel, int left, int right, int pitch, int attack, int release)
{
    if (channel >= 0 && channel < 48) {
        IOPCommandData[0] = sfx_id;
        IOPCommandData[1] = channel;
        IOPCommandData[2] = left & 0x7fff;
        IOPCommandData[3] = right & 0x7fff;
        IOPCommandData[4] = pitch;
        IOPCommandData[5] = attack + (release << 8);
        SetIOPCommand(0, 6);
        return 1;
    }
    return 0;
}

/* Inlined helper matching SOUND_PlayStream (defined later in this file; parameter meanings are a guess). */
static inline int nusound_play_stream(int stream_id, int chan_l, int chan_r, int left, int right, int pitch, int mode, int attack, int release)
{
    int env;

    if (chan_r < 0 || chan_r >= 48) {
        return 0;
    }
    if ((chan_l < 0 || chan_l >= 48) && chan_l != 0x80) {
        return 0;
    }
    left &= 0x7fff;
    right &= 0x7fff;
    env = attack + (release << 8);
    chan_r += chan_l << 8;
    if (chan_l != 0x80) {
        SOUND_SPUKeyStatus[chan_r] = 0;
    }
    IOPCommandData[0] = stream_id;
    IOPCommandData[1] = chan_r;
    IOPCommandData[2] = left;
    IOPCommandData[3] = right;
    IOPCommandData[4] = pitch;
    IOPCommandData[5] = mode;
    IOPCommandData[6] = env;
    SetIOPCommand(1, 7);
    return 1;
}

/* Queues an IOP command to disable effects on all channels of a core (parameter meaning is a guess). */
void SOUND_AllChannelEffectsOff(int core)
{
    IOPCommandData[0] = core;
    SetIOPCommand(23, 1);
}

/* Binds the sound IOP RPC service, configures SPU paths, sample tables, and stream buffers. */
int init_adpcm(NUSOUND_FILENAME_INFO *files, int max_samples)
{
    int i;

    nusound_init_iop();
    nusound_init_spu();
    NuSoundSetMaxSamples(max_samples);
    SOUND_AddSamples(files);
    SOUND_InitStreamData();
    for (i = 0; i < 5; i++) {
        SOUND_AllocateStreamBuffer(i, 0x5010 + i * 0xd700, 0xd700);
    }
    SOUND_SetSPUWriteAddress(0x5010 + 5 * 0xd700);
    SOUND_SetMaxStreamLimit(5);
    nusound_flush_iop(0);
    return 0;
}

/* Transfers resident spot sound effects starting at the given index to SPU RAM until completion. */
void TransferAllSpotFX(int start)
{
    int i;
    int count;

    count = 0;
    printf("Transfering resident SFX....\n");
    for (i = start; i < 1000; i++) {
        SOUND_TransferSFX(i + 0x1000, i);
        SOUND_GetStatus(-1);
        nusound_flush_iop(0);
        SOUND_CopyIOPBuffer();
        while (SOUND_SFX_TRANSFER_STATUS != 0) {
            nusound_flush_iop(0);
            SOUND_GetStatus(-1);
        }
        if (SOUND_SFX_TRANSFER_END == 1) {
            printf("End of transfer. Found %d resident SFX\n", count);
            return;
        }
        if (SOUND_SFX_TRANSFER_END == 2) {
            printf("File Not Found (id %x)\n", i + 0x1000);
        } else {
            count++;
        }
    }
    printf("Transfered resident SFX....\n");
}

/* Initializes the sound system with the given sample table and maximum sample count. */
void NuSoundInitEx(NUSOUND_FILENAME_INFO *files, int count)
{
    if (!nusound_irx_loaded) {
        NuDebugMsgProlog("..\\nu2.ps2\\nusound\\nusound.c", 1124)("Sound services not available - could not load IRX module");
        return;
    }
    nusound_enabled = 1;
    nusound_init_loop_info();
    init_adpcm(files, count);
    nusound_flush_iop(0);
    TransferAllSpotFX(0);
    nusound_store_local_start();
}

/* Initializes the sound system with the default limit of 300 samples. */
void NuSoundInit(NUSOUND_FILENAME_INFO *files)
{
    NuSoundInitEx(files, 300);
}

/* Restores the local sound bank position, registers local sample info, and transfers local resident SFX. */
void NuSoundLocalSet(NUSOUND_FILENAME_INFO *files, int count, int first)
{
    nusound_restore_local_start();
    fileinfo_cnt = first;
    SOUND_AddSamples(files);
    nusound_init_adpcm_local();
    TransferAllSpotFX(first);
}

/* Strict min/max macros used for 3D pan clamping (our names). */
#define NUSOUND_MIN(a, b) ((a) > (b) ? (b) : (a))
#define NUSOUND_MAX(a, b) ((a) < (b) ? (b) : (a))

/* Applies 3D distance attenuation, stereo panning, and optional Dolby Pro Logic phase inversion to left and right volumes. */
int NuSoundApply3d(NUVEC *pos, int *left, int *right)
{
    float dx, dy, dz;
    float dist;
    float atten;
    float fleft, fright;
    NUVEC4 screen;

    if (NuSoundListenPos == NULL) {
        NuSoundListenPos = (NUVEC *)&global_camera.mtx._30;
    }
    dx = pos->x - NuSoundListenPos->x;
    dy = pos->y - NuSoundListenPos->y;
    dz = pos->z - NuSoundListenPos->z;
    dist = NuFsqrt(dx * dx + dy * dy + dz * dz);
    if (dist > nusound_fade_end) {
        return 0;
    }
    if (dist > nusound_fade_start) {
        atten = (nusound_fade_end - dist) / (nusound_fade_end - nusound_fade_start);
    } else {
        atten = 1.0f;
    }
    fleft = (float)*left;
    fright = (float)*right;
    screen.x = pos->x;
    screen.y = pos->y;
    screen.z = pos->z;
    screen.w = 1.0f;
    NuVec4MtxTransformH(&screen, &screen, NuCameraGetVPCMtx());
    if (screen.w != 0.0f) {
        screen.x /= screen.w;
    }
    if (screen.w < 0.0f) {
        screen.x = -screen.x;
        if (nusound_dpl_enabled) {
            fright = -fright;
        }
    }
    screen.x = NUSOUND_MAX(NUSOUND_MIN(screen.x, 1.0f), -1.0f);
    fleft *= (1.0f - screen.x) * 0.5f * atten;
    fright *= (screen.x + 1.0f) * 0.5f * atten;
    if (fleft > 16383.0f) {
        fleft = 16383.0f;
    }
    if (fright > 16383.0f) {
        fright = 16383.0f;
    }
    if (fleft < -16383.0f) {
        fleft = -16383.0f;
    }
    if (fright < -16383.0f) {
        fright = -16383.0f;
    }
    *left = (int)fleft;
    *right = (int)fright;
    return 1;
}

/* Updates active 3D looping sound fade timers and flushes queued IOP sound commands. */
void NuSoundUpdate(void)
{
    int i;
    int left, right;

    if (!nusound_irx_loaded || !nusound_enabled) {
        return;
    }
    for (i = 0; i < 8; i++) {
        if (NuSndLoopInfo[i].timer != 0) {
            NuSndLoopInfo[i].timer--;
            if (NuSndLoopInfo[i].timer == 0) {
                NuSndLoopInfo[i].active = 0;
            }
            if (NuSndLoopInfo[i].timer < 8) {
                left = (NuSndLoopInfo[i].vol_l * NuSndLoopInfo[i].timer) / 8;
                right = (NuSndLoopInfo[i].vol_r * NuSndLoopInfo[i].timer) / 8;
                if (!NuSoundApply3d(NuSndLoopInfo[i].pos, &left, &right)) {
                    nusound_set_channel_volume(NuSndLoopInfo[i].chan, 0, 0);
                } else {
                    nusound_set_channel_volume(NuSndLoopInfo[i].chan, left, right);
                }
            }
        }
    }
    SOUND_GetStatus(SOUND_IOP_REQUEST_LOAD);
    nusound_flush_iop(1);
}

/* Mutes and clears all 3D looping sound slots and flushes queued IOP commands. */
void NuSoundFlushLoops(void)
{
    int i;

    if (!nusound_enabled || !nusound_irx_loaded) {
        return;
    }
    for (i = 0; i < 8; i++) {
        NuSndLoopInfo[i].active = 0;
        nusound_set_channel_volume(NuSndLoopInfo[i].chan, 0, 0);
    }
    SOUND_GetStatus(SOUND_IOP_REQUEST_LOAD);
    nusound_flush_iop(1);
}

/* Plays a resident SFX or streamed sound on an automatically chosen SPU channel. */
void NuSoundPlay(int id, int left, int right, int pitch)
{
    if (!nusound_irx_loaded || !nusound_enabled) {
        return;
    }
    if (left > 0x3fff) {
        left = 0x3fff;
    }
    if (right > 0x3fff) {
        right = 0x3fff;
    }
    if (left < -0x3fff) {
        left = -0x3fff;
    }
    if (right < -0x3fff) {
        right = -0x3fff;
    }
    if (ADPCM_FileNames[id].ID >= 0x1000) {
        SChan = nusound_find_free_spu_channel(6, 24);
        nusound_play_sfx(ADPCM_FileNames[id].ID, SChan, left, right, pitch, Attack, Release);
        SChan = ((SChan + 1 - 6) % 18) + 6;
    } else {
        nusound_play_stream(ADPCM_FileNames[id].ID, 0x80, 0, left, right, pitch, 2, Attack, Release);
    }
}

/* Plays a resident SFX or streamed sound on a specified SPU channel. */
void NuSoundPlayChan(int id, int left, int right, int pitch, int channel)
{
    if (!nusound_enabled || !nusound_irx_loaded) {
        return;
    }
    if (left > 0x3fff) {
        left = 0x3fff;
    }
    if (right > 0x3fff) {
        right = 0x3fff;
    }
    if (left < -0x3fff) {
        left = -0x3fff;
    }
    if (right < -0x3fff) {
        right = -0x3fff;
    }
    if (ADPCM_FileNames[id].ID >= 0x1000) {
        nusound_play_sfx(ADPCM_FileNames[id].ID, channel, left, right, pitch, Attack, Release);
    } else {
        nusound_play_stream(ADPCM_FileNames[id].ID, channel, channel, left, right, pitch, 2, Attack, Release);
    }
}

/* Plays a 3D-positioned resident SFX or streamed sound on an automatically chosen SPU channel. */
void NuSoundPlay3d(NUVEC *pos, int id, int left, int right, int pitch)
{
    if (!nusound_enabled || !nusound_irx_loaded) {
        return;
    }
    if (!NuSoundApply3d(pos, &left, &right)) {
        return;
    }
    if (ADPCM_FileNames[id].ID >= 0x1000) {
        SChan = nusound_find_free_spu_channel(6, 24);
        nusound_play_sfx(ADPCM_FileNames[id].ID, SChan, left, right, pitch, Attack, Release);
        SChan = ((SChan + 1 - 6) % 18) + 6;
    } else {
        nusound_play_stream(ADPCM_FileNames[id].ID, 0x80, 0, left, right, pitch, 2, Attack, Release);
    }
}

extern int NuSndSteroPitch;

/* Inlined helper matching NuSoundFindLoopInfo (defined later in this file). */
static inline NuSoundLoopInfo *nusound_find_loop_info(NUVEC *pos)
{
    int i;
    int free_idx;

    free_idx = -1;
    for (i = 0; i < 8; i++) {
        if (NuSndLoopInfo[i].timer == 0) {
            free_idx = i;
        }
        if (NuSndLoopInfo[i].pos == pos) {
            return &NuSndLoopInfo[i];
        }
    }
    if (free_idx == -1) {
        return NULL;
    }
    NuSndLoopInfo[free_idx].pos = pos;
    NuSndLoopInfo[free_idx].active = 0;
    return &NuSndLoopInfo[free_idx];
}

/* Inlined helper matching SOUND_SetChannelPitch (defined later in this file). */
static inline int nusound_set_channel_pitch(int channel, int pitch)
{
    if (channel < 0 || channel >= 48) {
        return -1;
    }
    IOPCommandData[0] = channel;
    IOPCommandData[1] = pitch;
    SetIOPCommand(3, 2);
    return 0;
}

/* Inlined helper matching SOUND_SetChannelPitchStereo (defined later in this file). */
static inline int nusound_set_channel_pitch_stereo(int channel, int pitch)
{
    if (channel < 0 || channel >= 47) {
        return -1;
    }
    IOPCommandData[0] = channel;
    IOPCommandData[1] = pitch;
    SetIOPCommand(32, 2);
    return 0;
}

/* Plays a 3D-positioned resident SFX or streamed sound on a specified SPU channel. */
void NuSoundPlay3dChan(NUVEC *pos, int id, int left, int right, int pitch, int channel)
{
    if (!nusound_enabled || !nusound_irx_loaded) {
        return;
    }
    if (!NuSoundApply3d(pos, &left, &right)) {
        return;
    }
    if (ADPCM_FileNames[id].ID >= 0x1000) {
        nusound_play_sfx(ADPCM_FileNames[id].ID, channel, left, right, pitch, Attack, Release);
    } else {
        nusound_play_stream(ADPCM_FileNames[id].ID, channel, channel, left, right, pitch, 2, Attack, Release);
    }
}

/* Starts a stereo pair of streamed sounds on SPU channels 0 and 1 and records the stereo pitch. */
void NuSoundPlayStereo(int id_l, int id_r, int left, int right, int pitch)
{
    if (!nusound_enabled) {
        return;
    }
    if (ADPCM_FileNames[id_l].ID >= 0x1000 || ADPCM_FileNames[id_r].ID >= 0x1000) {
        return;
    }
    printf("****** Playing Stereo ******\n");
    if (left > 0x3fff) {
        left = 0x3fff;
    }
    if (left < -0x3fff) {
        left = -0x3fff;
    }
    if (right > 0x3fff) {
        right = 0x3fff;
    }
    if (right < -0x3fff) {
        right = -0x3fff;
    }
    NuSndSteroPitch = pitch;
    nusound_play_stream(ADPCM_FileNames[id_l].ID, 0, 0, left, 0, 0, 2, Attack, Release);
    nusound_play_stream(ADPCM_FileNames[id_r].ID, 1, 1, 0, right, 0, 2, Attack, Release);
    SOUND_CheckAndStartStereo(0, 1, pitch);
}

/* Starts a second stereo pair of streamed sounds on SPU channels 2 and 3. */
void NuSoundPlayStereo2(int id_l, int id_r, int left, int right, int pitch)
{
    if (!nusound_enabled) {
        return;
    }
    if (ADPCM_FileNames[id_l].ID >= 0x1000 || ADPCM_FileNames[id_r].ID >= 0x1000) {
        return;
    }
    printf("****** Playing Stereo 2 ******\n");
    if (left > 0x3fff) {
        left = 0x3fff;
    }
    if (left < -0x3fff) {
        left = -0x3fff;
    }
    if (right > 0x3fff) {
        right = 0x3fff;
    }
    if (right < -0x3fff) {
        right = -0x3fff;
    }
    nusound_play_stream(ADPCM_FileNames[id_l].ID, 2, 2, left, 0, 0, 2, Attack, Release);
    nusound_play_stream(ADPCM_FileNames[id_r].ID, 3, 3, 0, right, 0, 2, Attack, Release);
    SOUND_CheckAndStartStereo(2, 3, pitch);
}

/* Starts or updates a 3D-positioned looping resident SFX slot keyed by its position pointer. */
void NuSoundPlay3dLoopSfx(NUVEC *pos, int id, int left, int right, int pitch)
{
    int orig_left;
    int orig_right;
    NuSoundLoopInfo *info;

    if (!nusound_enabled || !nusound_irx_loaded) {
        return;
    }
    orig_left = left;
    orig_right = right;
    if (!NuSoundApply3d(pos, &left, &right)) {
        return;
    }
    if (ADPCM_FileNames[id].ID < 0x1000) {
        return;
    }
    info = nusound_find_loop_info(pos);
    if (info == NULL) {
        return;
    }
    if (info->active == 0) {
        info->active = 1;
        nusound_play_sfx(ADPCM_FileNames[id].ID, info->chan, left, right, pitch, Attack, Release);
    } else {
        nusound_set_channel_volume(info->chan, left, right);
        nusound_set_channel_pitch(info->chan, pitch);
    }
    info->vol_l = orig_left;
    info->timer = 12;
    info->vol_r = orig_right;
}

/* Sends the stop-all-audio command to the IOP and waits across VBlanks for shutoff to begin and finish. */
void NuSoundKillAllAudio(void)
{
    if (!nusound_enabled || !nusound_irx_loaded) {
        return;
    }
    printf("****** Stopping Sounds ******\n");
    while (1) {
        SetIOPCommand(33, 0);
        nusound_flush_iop(0);
        SOUND_GetStatus(-1);
        nusound_flush_iop(0);
        if (SOUND_SHUTOFF_STATUS != 0) {
            break;
        }
        sceGsSyncV(0);
    }
    do {
        sceGsSyncV(0);
        nusound_flush_iop(0);
        SOUND_GetStatus(-1);
        nusound_flush_iop(0);
    } while (SOUND_SHUTOFF_STATUS != 0);
    printf("****** Stopped Sounds ******\n");
}

/* Queues an IOP command to set the left and right volumes of an SPU channel. */
int SOUND_SetChannelVolume(int channel, int left, int right)
{
    if (channel < 0 || channel >= 48) {
        return -1;
    }
    IOPCommandData[0] = channel;
    IOPCommandData[1] = left;
    IOPCommandData[2] = right;
    SetIOPCommand(2, 3);
    return 0;
}

/* Queues an IOP command to stop sound playback on an SPU channel. */
int SOUND_StopSound(int channel)
{
    if (channel < 0 || channel >= 48) {
        return -1;
    }
    IOPCommandData[0] = channel;
    SetIOPCommand(4, 1);
    return 0;
}

/* Sets the pitch of a single SPU channel or a stereo channel pair when sound is enabled. */
int NuSoundSetChannelPitch(int channel, int pitch, int stereo)
{
    if (nusound_enabled) {
        if (stereo) {
            return nusound_set_channel_pitch_stereo(channel, pitch);
        } else {
            return nusound_set_channel_pitch(channel, pitch);
        }
    }
}

/* Returns the last pitch value used by NuSoundPlayStereo. */
int NuSoundGetSteroPitch(void)
{
    return NuSndSteroPitch;
}

/* Queues an IOP command to stop a stream (the non-negated nusound_enabled check matches the original binary). */
int NuSoundStopStream(int stream)
{
    if (!nusound_irx_loaded || nusound_enabled || stream < 0) {
        return -1;
    }
    IOPCommandData[0] = stream;
    SetIOPCommand(5, 1);
    return 0;
}

/* Sets the 3D audio listener position pointer. */
void NuSoundListener(NUVEC *pos)
{
    NuSoundListenPos = pos;
}

/* Returns the SPU key status byte for a channel, or 0 if out of range. */
int NuSoundKeyStatus(int channel)
{
    return (channel < 0 || channel >= 48) ? 0 : SOUND_SPUKeyStatus[channel];
}

/* Sends a command buffer to the sound IOP RPC server and returns the first response word. */
int SOUND_SIFTransfer(int cmd, void *send, int mode)
{
    sceSifCallRpc(&nusound_client_data, cmd, mode, send, 0x800, sbuff2, 0x200, NULL, NULL);
    return sbuff2[0];
}

/* Initializes SIF RPC and binds to the sound IOP RPC service. */
int SOUND_InitIOP(void)
{
    int delay;

    sceSifInitRpc(0);
    while (1) {
        if (sceSifBindRpc(&nusound_client_data, 0x12345, 0) < 0) {
            printf("error: sceSifBindRpc \n");
            while (1) {
            }
        }
        delay = 10000;
        while (delay--) {
        }
        if (nusound_client_data.serve != NULL) {
            break;
        }
    }
    return 1;
}

/* Copies IOP status and flushes queued sound commands via SIF RPC, returning the flushed word count or a negative error code. */
int FlushIOPCommand(int wait)
{
    int count;

    SOUND_CopyIOPBuffer();
    if (sceSifCheckStatRpc(&nusound_client_data.rpcd) != 0) {
        return -1;
    }
    if (senddata[0] == 0) {
        return -2;
    }
    SOUND_SIFTransfer(0, senddata, wait);
    count = IOP_Cnt;
    IOP_Cnt = 0;
    senddata[0] = 0;
    return count;
}

/* Finds the first free SPU channel in [first, last], marks it busy, and returns its index or a negative error code. */
int SOUND_FindFreeSPUChannel(unsigned int first, unsigned int last)
{
    if (first >= 48) {
        return -2;
    }
    if (last < first || last >= 48) {
        return -3;
    }
    while (first <= last) {
        if (SOUND_SPUKeyStatus[first] == 0) {
            SOUND_SPUKeyStatus[first] = 3;
            return first;
        }
        first++;
    }
    return -1;
}

/* Queues an IOP command to start a streamed sound on an SPU channel (parameter meanings are a guess). */
int SOUND_PlayStream(int stream_id, int chan_l, int chan_r, int left, int right, int pitch, int mode, int attack, int release)
{
    if (chan_r < 0 || chan_r >= 48) {
        return -1;
    }
    chan_r += chan_l << 8;
    left &= 0x7fff;
    right &= 0x7fff;
    attack += release << 8;
    if (chan_l != 0x80) {
        SOUND_SPUKeyStatus[chan_r] = 0;
    }
    IOPCommandData[0] = stream_id;
    IOPCommandData[1] = chan_r;
    IOPCommandData[2] = left;
    IOPCommandData[3] = right;
    IOPCommandData[4] = pitch;
    IOPCommandData[5] = mode;
    IOPCommandData[6] = attack;
    SetIOPCommand(1, 7);
    return 0;
}

/* Queues an IOP command to play a resident sound effect on an SPU channel. */
int SOUND_PlaySFX(int sfx_id, int channel, int left, int right, int pitch, int attack, int release)
{
    int env;

    if (channel < 0 || channel >= 48) {
        return -1;
    }
    left &= 0x7fff;
    right &= 0x7fff;
    env = attack + (release << 8);
    IOPCommandData[0] = sfx_id;
    IOPCommandData[1] = channel;
    IOPCommandData[2] = left;
    IOPCommandData[3] = right;
    IOPCommandData[4] = pitch;
    IOPCommandData[5] = env;
    SetIOPCommand(0, 6);
    return 0;
}

/* Queues an IOP command to set the pitch of an SPU channel. */
int SOUND_SetChannelPitch(int channel, int pitch)
{
    if (channel < 0 || channel >= 48) {
        return -1;
    }
    IOPCommandData[0] = channel;
    IOPCommandData[1] = pitch;
    SetIOPCommand(3, 2);
    return 0;
}

/* Queues an IOP command to initialize the SPU with the current media mode and file path (media table bytes are a guess). */
void SOUND_InitSPU(void)
{
    char buf[256];
    unsigned char media[4] = { 0, 1, 2, 3 };

    buf[0] = media[NuFileGetMediaMode()];
    buf[1] = 0;
    NuFileGetCurrentPath(&buf[2]);
    SetIOPCommandEx(7, strlen(&buf[2]) + 3, buf);
}

/* Queues an IOP command to set the pitch of a stereo pair of SPU channels. */
int SOUND_SetChannelPitchStereo(int channel, int pitch)
{
    if (channel < 0 || channel >= 47) {
        return -1;
    }
    IOPCommandData[0] = channel;
    IOPCommandData[1] = pitch;
    SetIOPCommand(32, 2);
    return 0;
}

/* Sends an IOP command to store the local SPU sample start address and flushes the command buffer. */
void SOUND_StoreLocalStart(void)
{
    SetIOPCommand(27, 0);
    FlushIOPCommand(0);
}

/* Sends an IOP command to restore the local SPU sample start address and flushes the command buffer. */
void SOUND_RestoreLocalStart(void)
{
    SetIOPCommand(28, 0);
    FlushIOPCommand(0);
}

/* Sends an IOP command to initialize local ADPCM sample state and flushes the command buffer. */
void SOUND_InitAdpcmLocal(void)
{
    SetIOPCommand(29, 0);
    FlushIOPCommand(0);
}

/* Initializes the 8 looping 3D sound slots with SPU channels 24 through 31. */
void NuSoundInitLoopInfo(void)
{
    int i;

    for (i = 0; i < 8; i++) {
        NuSndLoopInfo[i].pos = NULL;
        NuSndLoopInfo[i].chan = i + 24;
        NuSndLoopInfo[i].timer = 0;
        NuSndLoopInfo[i].active = 0;
    }
}

/* Configures the maximum sample count on the IOP once and allocates the sample filename table. */
void NuSoundSetMaxSamples(int max_samples)
{
    static int once_only;

    if (once_only == 0) {
        once_only = 1;
        SOUND_SetMaxSamples(max_samples);
        nusound_flush_iop(0);
        ADPCM_FileNames = NuMemAllocFn(max_samples * sizeof(NUSOUND_FILENAME_INFO), "..\\nu2.ps2\\nusound\\nusound.c", 1113);
        NUSOUND_MAXFILEINFO = max_samples;
    }
}

/* Searches SPU channels 6 through 23 starting at start for a free channel, returning start if none is free. */
int NuSoundFindFree(int start)
{
    int i;
    int chan;

    for (i = 0; i < 18; i++) {
        chan = ((start + i - 6) % 18) + 6;
        if (SOUND_SPUKeyStatus[chan] == 0) {
            return chan;
        }
    }
    return start;
}

/* Finds the looping sound slot for pos, or claims an expired slot for pos and resets its active flag. */
NuSoundLoopInfo *NuSoundFindLoopInfo(NUVEC *pos)
{
    int i;
    int free_idx;

    free_idx = -1;
    for (i = 0; i < 8; i++) {
        if (NuSndLoopInfo[i].timer == 0) {
            free_idx = i;
        }
        if (NuSndLoopInfo[i].pos == pos) {
            return &NuSndLoopInfo[i];
        }
    }
    if (free_idx == -1) {
        return NULL;
    }
    NuSndLoopInfo[free_idx].pos = pos;
    NuSndLoopInfo[free_idx].active = 0;
    return &NuSndLoopInfo[free_idx];
}
