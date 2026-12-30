#include "mp2play.h"

#define MP2PLAY_FILE "..\\nu2.ps2\\mp2play\\mp2play.c"

/* Carve out 64-byte-aligned MPEG playback buffers from a caller-supplied or heap region. */
int NuPlayVideoAssignBuffers(VARIPTR *buffer, VARIPTR *end)
{
    VARIPTR local_buf;
    VARIPTR local_end;
    int memreq;

    memreq = MP2_TOTAL_BUF_SIZE;
    if (buffer == NULL) {
        buffer = &local_buf;
        end = &local_end;
        allocbuff = NuMemAllocFn(memreq, MP2PLAY_FILE, 139);
        if (allocbuff == NULL) {
            NuDebugMsgProlog(MP2PLAY_FILE, 142)("Unable to reserve space for videoplayback");
            return -1;
        }
        local_buf.voidptr = allocbuff;
        local_end.intaddr = local_buf.intaddr + memreq;
    }

    if ((buffer->intaddr + memreq) > end->intaddr) {
        return 0;
    }

    memset(buffer->voidptr, 0, memreq);

    buffer->intaddr = (buffer->intaddr + 63) & ~63;
    voBufData = buffer->voidptr;
    buffer->intaddr += MP2_VOBUF_DATA_SIZE;
    voBufTag = buffer->voidptr;
    buffer->intaddr += MP2_VOBUF_TAG_SIZE;
    viBufTag = buffer->voidptr;
    buffer->intaddr += MP2_VIBUF_TAG_SIZE;
    mpegWork = buffer->u8;
    buffer->intaddr += MP2_MPEG_WORK_SIZE;
    readBuf = buffer->voidptr;
    buffer->intaddr += MP2_READ_BUF_SIZE;
    audioBuff = buffer->u8;
    buffer->intaddr += MP2_AUDIO_BUFF_SIZE;
    viBufData = buffer->voidptr;
    buffer->intaddr += MP2_VIBUF_DATA_SIZE;
    videoDecStack = buffer->u8;
    buffer->intaddr += MP2_DEC_STACK_SIZE;
    timeStamp = buffer->voidptr;
    buffer->intaddr += MP2_TIMESTAMP_SIZE;

    return 0;
}

/* Free the heap-allocated MPEG playback buffer if one was allocated. */
void NuPlayVideoReleaseBuffers(void)
{
    if (allocbuff != NULL) {
        NuMemFreeFn(allocbuff, MP2PLAY_FILE, 191);
    }
}

/* Read, demux, and drive audio/display playback for an open MPEG stream until completion or abort. */
int readMpeg(VideoDec *vd, ReadBuf *rb, NUFILE file)
{
    NUPLAYVIDEOINFO info;
    u_char *put_ptr;
    u_char *get_ptr;
    int readrest;
    int writerest;
    int isStarted;
    int isPaused;
    int action;
    int putsize;
    int count;
    int getsize;
    int proceed;

    isStarted = 0;
    isPaused = 0;
    readrest = NuFileOpenSize(file);
    writerest = NuFileOpenSize(file);

    while (isPaused || (writerest > 4 && videoDecGetState(vd) != VD_STATE_END)) {
        info.pos = vd->mpeg.frameCount;
        if (PlaybackHandlerFn != NULL) {
            action = PlaybackHandlerFn(&info);
        } else {
            action = 0;
        }

        if (vd->mpeg.frameCount > 10) {
            switch (action) {
            case 1:
            default:
                if (isPaused) {
                    startDisplay(1);
                    if (isWithAudio) {
                        audioDecResume(&audioDec);
                    }
                    isPaused = 0;
                }
                break;
            case 2:
                if (!isPaused) {
                    endDisplay();
                    if (isWithAudio) {
                        audioDecPause(&audioDec);
                    }
                    isPaused = 1;
                }
                break;
            case 3:
                videoDecAbort(&videoDec);
                break;
            }
        }

        putsize = readBufBeginPut(rb, &put_ptr);
        if (readrest > 0 && putsize >= READ_UNIT_SIZE) {
            count = NuFileRead(file, put_ptr, READ_UNIT_SIZE);
            readBufEndPut(rb, count);
            readrest -= count;
        }

        switchThread();

        getsize = readBufBeginGet(rb, &get_ptr);
        if (getsize > 0) {
            proceed = sceMpegDemuxPssRing(&vd->mpeg, get_ptr, getsize, rb->data, rb->size);
            readBufEndGet(rb, proceed);
            writerest -= proceed;
        }

        proceedAudio();

        if (!isStarted && voBufIsFull(&voBuf) && isAudioOK()) {
            startDisplay(1);
            if (isWithAudio) {
                audioDecStart(&audioDec);
            }
            isStarted = 1;
        }
    }

    while (!videoDecFlush(vd)) {
        switchThread();
    }

    while (!videoDecIsFlushed(vd) && videoDecGetState(vd) != VD_STATE_END) {
        switchThread();
    }

    endDisplay();

    if (isWithAudio) {
        audioDecReset(&audioDec);
    }

    return 1;
}

/* Yield to other threads at priority 1. */
void switchThread(void)
{
    RotateThreadReadyQueue(1);
}

/* Initialize DMAC, video/audio decoders, decode thread, input file, and interrupt handlers.
 * guess: 0x2559d0 is sceMpegInit and 0x25ccb0 is sceSdRemoteInit. */
void initAll(char *bsfilename)
{
    struct ThreadParam th_param;

    *D_CTRL |= 0x03;
    *D_STAT = 0x04;

    readBufCreate(readBuf);
    sceMpegInit();
    videoDecCreate(&videoDec, mpegWork, MPEG_WORK_SIZE, viBufData, viBufTag,
        VIBUF_SIZE, timeStamp, VIBUF_TS_SIZE);
    sceSdRemoteInit();
    audioDecCreate(&audioDec, audioBuff, AUDIO_BUFF_SIZE, IOP_BUFF_SIZE);
    printf("vid to be played\n");

    videoDecSetStream(&videoDec, sceMpegStrM2V, 0, videoCallback, readBuf);
    if (isWithAudio) {
        videoDecSetStream(&videoDec, sceMpegStrPCM, 0, pcmCallback, readBuf);
    }

    voBufCreate(&voBuf, UncachedAddr(voBufData), voBufTag, N_VOBUF);

    th_param.entry = videoDecMain;
    th_param.stack = videoDecStack;
    th_param.stackSize = VIDEO_DEC_STACK_SIZE;
    th_param.initPriority = 1;
    th_param.gpReg = &_gp;
    th_param.option = 0;
    videoDecTh = CreateThread(&th_param);
    StartThread(videoDecTh, &videoDec);

    infile = NuFileOpen(bsfilename, NUFILE_READ);
    if (infile == 0) {
        NuErrorProlog(MP2PLAY_FILE, 516)("cant open file %s", bsfilename);
    }

    vbshan.func = vblankHandler;
    vbshan.pri = 0;
    NuIntAddVBlankS(&vbshan);

    videoDec.hid_endimage = AddDmacHandler(DMAC_GIF, handler_endimage, 0);
    EnableDmac(DMAC_GIF);
}

/* Shut down MPEG playback threads, interrupt handlers, decoders, and input file. */
void termAll(void)
{
    readBufDelete(readBuf);
    voBufDelete(&voBuf);
    TerminateThread(videoDecTh);
    DeleteThread(videoDecTh);
    DisableDmac(DMAC_GIF);
    RemoveDmacHandler(DMAC_GIF, videoDec.hid_endimage);
    NuIntRemVBlankS(&vbshan);
    videoDecDelete(&videoDec);
    audioDecDelete(&audioDec);
    NuFileClose(infile);
}

/* Send queued audio decoder data to the IOP. */
void proceedAudio(void)
{
    audioDecSendToIOP(&audioDec);
}

/* Configure which MPEG picture types (I, P, B) the video decoder decodes. */
void videoDecSetDecodeMode(VideoDec *vd, int ni, int np, int nb)
{
    sceMpegSetDecodeMode(&vd->mpeg, ni, np, nb);
}

/* Begin writing bitstream data into the video decoder's input buffer. */
void videoDecBeginPut(VideoDec *vd, u_char **ptr0, int *len0, u_char **ptr1, int *len1)
{
    viBufBeginPut(&vd->vibuf, ptr0, len0, ptr1, len1);
}

/* Finish writing bitstream data into the video decoder's input buffer. */
void videoDecEndPut(VideoDec *vd, int size)
{
    viBufEndPut(&vd->vibuf, size);
}

/* Decode video frames from the MPEG bitstream into the video output ring buffer until end or abort. */
int decBs0(VideoDec *vd)
{
    VoData *d;
    int status;
    int i;
    int image_w;
    int image_h;

    status = 1;
    while (!sceMpegIsEnd(&vd->mpeg)) {
        if (vd->state == VD_STATE_ABORT) {
            status = -1;
            printf("decode thread: aborted\n");
            break;
        }

        while ((d = voBufGetData(&voBuf)) == NULL) {
            switchThread();
        }

        if (sceMpegGetPicture(&vd->mpeg, d->v, MAX_MBX * MAX_MBY) < 0) {
            NuErrorProlog(MP2PLAY_FILE, 879)("sceMpegGetPicture() decode error");
        }

        if (vd->mpeg.frameCount == 0) {
            image_w = vd->mpeg.width;
            image_h = vd->mpeg.height;
            for (i = 0; i < voBuf.size; i++) {
                setImageTag(voBuf.tag[i].v[0], voBuf.data[i].v, 0, image_w, image_h);
                setImageTag(voBuf.tag[i].v[1], voBuf.data[i].v, 1, image_w, image_h);
            }
        }

        voBufIncCount(&voBuf);
        switchThread();
    }

    sceMpegReset(&vd->mpeg);
    return status;
}

/* Play an MPEG video file using the provided handler callback and optional memory buffer.
 * guess: 0x24ec70 is sceGsSetDefDBuff. */
int NuPlayVideo(char *name, nuplayvideohandler *handler, VARIPTR *buffer, VARIPTR *end)
{
    if (NuPlayVideoAssignBuffers(buffer, end) < 0) {
        return -1;
    }

    while (VU1_DmaGetStatus() != 0) {
    }

    sceGsSyncPath(0, 0);
    FlushCache(0);

    PlaybackHandlerFn = handler;
    sceGsSetDefDBuff(&playvideo_db, SCE_GS_PSMCT32, PS2_REZ_W, PS2_REZ_H, 0, 0, 1);
    FlushCache(0);

    while (movie(name) != 1) {
    }

    sceGsSyncPath(0, 0);
    NuPlayVideoReleaseBuffers();
    return 0;
}

/* Create the MPEG video decoder, register callbacks, reset state, and initialize its input buffer. */
int videoDecCreate(VideoDec *vd, u_char *work, int workSize, u_long128 *data,
    sceDmaTag *tag, int tagSize, TimeStamp *pts, int n_pts)
{
    sceMpegCreate(&vd->mpeg, work, workSize);

    sceMpegAddCallback(&vd->mpeg, sceMpegCbError, mpegError, NULL);
    sceMpegAddCallback(&vd->mpeg, sceMpegCbNodata, mpegNodata, NULL);
    sceMpegAddCallback(&vd->mpeg, sceMpegCbStopDMA, mpegStopDMA, NULL);
    sceMpegAddCallback(&vd->mpeg, sceMpegCbRestartDMA, mpegRestartDMA, NULL);
    sceMpegAddCallback(&vd->mpeg, sceMpegCbTimeStamp, mpegTS, NULL);

    videoDecReset(vd);

    viBufCreate(&vd->vibuf, data, tag, tagSize, pts, n_pts);

    return 1;
}

/* Reset the video decoder state to normal. The definition follows the caller
 * so the reset remains a call. EE GCC emits both in header declaration order. */
void videoDecReset(VideoDec *vd)
{
    vd->state = VD_STATE_NORMAL;
}

/* Delete the video input buffer and MPEG decoder handle. */
int videoDecDelete(VideoDec *vd)
{
    viBufDelete(&vd->vibuf);
    sceMpegDelete(&vd->mpeg);
    return 1;
}

/* Mark the video decoder as aborted. */
void videoDecAbort(VideoDec *vd)
{
    vd->state = VD_STATE_ABORT;
}

/* Return the current state of the video decoder. */
u_int videoDecGetState(VideoDec *vd)
{
    return vd->state;
}

/* Set the video decoder state and return its previous value. */
u_int videoDecSetState(VideoDec *vd, u_int state)
{
    u_int old;

    old = vd->state;
    vd->state = state;
    return old;
}

/* Return the number of bytes currently buffered in the video input buffer. */
int videoDecInputCount(VideoDec *vd)
{
    return viBufCount(&vd->vibuf);
}

/* Return the number of free bytes available in the video input buffer. */
int videoDecInputSpaceCount(VideoDec *vd)
{
    u_char *ptr0;
    int len0;
    u_char *ptr1;
    int len1;

    videoDecBeginPut(vd, &ptr0, &len0, &ptr1, &len1);
    return len0 + len1;
}

/* Append an MPEG sequence end code and flush the video input buffer. */
int videoDecFlush(VideoDec *vd)
{
    u_char *pd0;
    u_char *pd1;
    u_char *pd0Unc;
    u_char *pd1Unc;
    int d0;
    int d1;
    int size;
    u_char seq_end_code[4] = { 0x00, 0x00, 0x01, 0xb7 };

    videoDecBeginPut(vd, &pd0, &d0, &pd1, &d1);

    if (d0 + d1 < 4) {
        return 0;
    }

    pd0Unc = (u_char *)UncachedAddr(pd0);
    pd1Unc = (u_char *)UncachedAddr(pd1);

    size = cpy2area(pd0Unc, d0, pd1Unc, d1, seq_end_code, 4, NULL, 0);

    videoDecEndPut(&videoDec, size);
    viBufFlush(&vd->vibuf);

    if (vd->state == VD_STATE_NORMAL) {
        vd->state = VD_STATE_FLUSH;
    }

    return 1;
}

/* Return nonzero when the video input buffer and MPEG reference buffers are empty. */
int videoDecIsFlushed(VideoDec *vd)
{
    return (viBufCount(&vd->vibuf) == 0) && sceMpegIsRefBuffEmpty(&vd->mpeg);
}

/* Register a stream demux callback for the given MPEG stream type and channel. */
int videoDecSetStream(VideoDec *vd, int strType, int ch, sceMpegCallback cb, void *data)
{
    sceMpegAddStrCallback(&vd->mpeg, strType, ch, cb, data);
    return 1;
}

/* Record a presentation and decode timestamp for a region in the video input buffer. */
int videoDecPutTs(VideoDec *vd, long pts_val, long dts_val, u_char *start, int length)
{
    TimeStamp ts;

    ts.pts = pts_val;
    ts.dts = dts_val;
    ts.pos = start - (u_char *)vd->vibuf.data;
    ts.len = length;
    return viBufPutTs(&videoDec.vibuf, &ts);
}

/* Initialize MPEG playback, decode and play one movie file, then tear down. */
int movie(char *name)
{
    static int count = 0;

    printf("========================== decode MPEG2 ============= %d ===========\n", count++);

    initAll(name);
    readMpeg(&videoDec, readBuf, infile);
    termAll();

    return 1;
}

/* Return nonzero when audio is disabled or the audio decoder buffer is preset. */
int isAudioOK(void)
{
    return isWithAudio ? audioDecIsPreset(&audioDec) : 1;
}

/* Entry point for the video decode thread: reset buffers, decode stream, wait for display drain, and mark end. */
void videoDecMain(void *arg)
{
    VideoDec *vd = (VideoDec *)arg;

    viBufReset(&vd->vibuf);
    voBufReset(&voBuf);
    decBs0(vd);

    while (voBuf.count) {
    }

    videoDecSetState(vd, VD_STATE_END);
}

/* Demux callback that copies MPEG2 video stream data into the video input buffer and records its timestamp. */
int videoCallback(sceMpeg *mp, sceMpegCbData *cbdata, void *anydata)
{
    ReadBuf *rb = (ReadBuf *)anydata;
    sceMpegCbDataStr *str = &cbdata->str;
    u_char *ps0 = str->data;
    int s0 = MP2_MIN(rb->data + rb->size - ps0, str->len);
    u_char *ps1 = rb->data;
    int s1 = str->len - s0;
    u_char *pd0;
    int d0;
    u_char *pd1;
    int d1;
    u_char *pd0Unc;
    u_char *pd1Unc;
    int len;

    videoDecBeginPut(&videoDec, &pd0, &d0, &pd1, &d1);
    pd0Unc = (u_char *)UncachedAddr(pd0);
    pd1Unc = (u_char *)UncachedAddr(pd1);

    len = copy2area(pd0Unc, d0, pd1Unc, d1, ps0, s0, ps1, s1);

    if (len > 0) {
        if (!videoDecPutTs(&videoDec, str->pts, str->dts, pd0, len)) {
            NuErrorProlog(MP2PLAY_FILE, 1158)("pts buffer overflow\n");
        }
    }

    videoDecEndPut(&videoDec, len);

    return (len > 0);
}

/* Demux callback that skips the 4-byte PCM header and copies audio stream data into the audio buffer. */
int pcmCallback(sceMpeg *mp, sceMpegCbData *cbdata, void *anydata)
{
    ReadBuf *rb = (ReadBuf *)anydata;
    sceMpegCbDataStr *str = &cbdata->str;
    u_char *ps0 = str->data + 4;
    u_char *ps1;
    int len = str->len - 4;
    int s0;
    int s1;
    u_char *pd0;
    int d0;
    u_char *pd1;
    int d1;
    int ret;

    if (ps0 >= rb->data + rb->size) {
        ps0 -= rb->size;
    }

    s0 = MP2_MIN(rb->data + rb->size - ps0, len);
    ps1 = rb->data;
    s1 = len - s0;

    audioDecBeginPut(&audioDec, &pd0, &d0, &pd1, &d1);
    ret = copy2area(pd0, d0, pd1, d1, ps0, s0, ps1, s1);
    audioDecEndPut(&audioDec, ret);

    return (ret > 0);
}

/* Initialize a read ring buffer's size, write cursor, and count. */
void readBufCreate(ReadBuf *b)
{
    b->size = READ_BUFF_SIZE;
    b->put = 0;
    b->count = 0;
}

/* Delete a read ring buffer (no-op). */
void readBufDelete(ReadBuf *b)
{
}

/* Return free space in the read buffer and output the write pointer when non-full. */
int readBufBeginPut(ReadBuf *b, u_char **ptr)
{
    int size = b->size - b->count;

    if (size) {
        *ptr = b->data + b->put;
    }

    return size;
}

/* Advance the read buffer write position and byte count by up to the available free space. */
int readBufEndPut(ReadBuf *b, int size)
{
    int put_size = MP2_MIN(b->size - b->count, size);

    b->put = (b->put + put_size) % b->size;
    b->count += put_size;

    return put_size;
}

/* Return buffered byte count and output the read pointer when data is present. */
int readBufBeginGet(ReadBuf *b, u_char **ptr)
{
    int count = b->count;

    if (count) {
        *ptr = b->data + (b->put - count + b->size) % b->size;
    }

    return count;
}

/* Consume up to the buffered byte count from the read buffer and return bytes consumed. */
int readBufEndGet(ReadBuf *b, int size)
{
    int get_size = MP2_MIN(b->count, size);

    b->count -= get_size;

    return get_size;
}

/* Print an MPEG decoder error message and continue decoding. */
int mpegError(sceMpeg *mp, sceMpegCbData *cbdata, void *anydata)
{
    printf("%s\n", cbdata->error.errMessage);
    return 1;
}

/* MPEG callback invoked when input bitstream data runs out; yields and queues more DMA. */
int mpegNodata(sceMpeg *mp, sceMpegCbData *cbdata, void *anydata)
{
    switchThread();
    viBufAddDMA(&videoDec.vibuf);
    return 1;
}

/* MPEG callback invoked to stop bitstream DMA transfers into the video input buffer. */
int mpegStopDMA(sceMpeg *mp, sceMpegCbData *cbdata, void *anydata)
{
    viBufStopDMA(&videoDec.vibuf);
    return 1;
}

/* MPEG callback invoked to restart bitstream DMA transfers into the video input buffer. */
int mpegRestartDMA(sceMpeg *mp, sceMpegCbData *cbdata, void *anydata)
{
    viBufRestartDMA(&videoDec.vibuf);
    return 1;
}

/* MPEG callback that supplies the next presentation and decode timestamps from the video input buffer. */
int mpegTS(sceMpeg *mp, sceMpegCbData *cbdata, void *anydata)
{
    TimeStamp ts;

    viBufGetTs(&videoDec.vibuf, &ts);
    cbdata->ts.pts = ts.pts;
    cbdata->ts.dts = ts.dts;
    return 1;
}

/* Copy two source ring-buffer spans into two destination ring-buffer spans, returning bytes copied or 0 if insufficient space. */
int cpy2area(u_char *pd0, int d0, u_char *pd1, int d1, u_char *ps0, int s0, u_char *ps1, int s1)
{
    if (d0 + d1 < s0 + s1) {
        return 0;
    }

    if (s0 >= d0) {
        memcpy(pd0, ps0, d0);
        memcpy(pd1, ps0 + d0, s0 - d0);
        memcpy(pd1 + s0 - d0, ps1, s1);
    } else {
        if (s1 >= d0 - s0) {
            memcpy(pd0, ps0, s0);
            memcpy(pd0 + s0, ps1, d0 - s0);
            memcpy(pd1, ps1 + d0 - s0, s1 - (d0 - s0));
        } else {
            memcpy(pd0, ps0, s0);
            memcpy(pd0 + s0, ps1, s1);
        }
    }

    return s0 + s1;
}

/* Copy two source ring-buffer spans into two destination ring-buffer spans, returning bytes copied or 0 if insufficient space. */
int copy2area(u_char *pd0, int d0, u_char *pd1, int d1, u_char *ps0, int s0, u_char *ps1, int s1)
{
    if (d0 + d1 < s0 + s1) {
        return 0;
    }

    if (s0 >= d0) {
        memcpy(pd0, ps0, d0);
        memcpy(pd1, ps0 + d0, s0 - d0);
        memcpy(pd1 + s0 - d0, ps1, s1);
    } else {
        if (s1 >= d0 - s0) {
            memcpy(pd0, ps0, s0);
            memcpy(pd0 + s0, ps1, d0 - s0);
            memcpy(pd1, ps1 + d0 - s0, s1 - (d0 - s0));
        } else {
            memcpy(pd0, ps0, s0);
            memcpy(pd0 + s0, ps1, s1);
        }
    }

    return s0 + s1;
}
