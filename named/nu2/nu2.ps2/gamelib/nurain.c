#include "nu2.h"

#define RAIN_UNINITIALIZED 123456.0f
#define RAIN_MAX_DROPS 640

int NuRainKey = -1;
int testrain = 1;
NUMTX NuRainOld = {
    RAIN_UNINITIALIZED, RAIN_UNINITIALIZED, RAIN_UNINITIALIZED, RAIN_UNINITIALIZED,
    RAIN_UNINITIALIZED, RAIN_UNINITIALIZED, RAIN_UNINITIALIZED, RAIN_UNINITIALIZED,
    RAIN_UNINITIALIZED, RAIN_UNINITIALIZED, RAIN_UNINITIALIZED, RAIN_UNINITIALIZED,
    RAIN_UNINITIALIZED, RAIN_UNINITIALIZED, RAIN_UNINITIALIZED, RAIN_UNINITIALIZED
};
float NuRainFall = 0.0f;
int NuCamAngx = 0;
int NuCamAngy = 0;
int NuCamAngxEx = 0;
int NuRainTwist = 0;
int NuRainWob = 0;
int NuRainInactive = 0;

/* Updates the rain debris particle system, compensating for camera jumps and spawning new raindrops. */
void NuRainProcess(int paused)
{
    NUVEC delta;
    uv1deb *deb;
    int i;
    int numdrops;
    int ang;
    int dir;
    float spread;
    float dist;
    float height;

    if (NuRainOld._00 == RAIN_UNINITIALIZED) {
        NuRainOld = global_camera.mtx;
    }

    if (testrain) {
        if (NuRainKey == -1 && NuRainFall != 0.0f) {
            NuRainInactive = 0;
            NuRainKey = DebAlloc();
            if (NuRainKey != -1) {
                debkeydata[NuRainKey].type = LookupDebrisEffectPage("DAVE_RAIN", 0);
                if (debkeydata[NuRainKey].type != -1) {
                    DebReAlloc(&debkeydata[NuRainKey], RAIN_MAX_DROPS);
                    debkeydata[NuRainKey].pointer = 0;
                    GenericDebinfoDmaTypeUpdate(debtab[debkeydata[NuRainKey].type]);
                }
            }
        }

        if (NuRainKey != -1 && NuRainFall == 0.0f) {
            DebReAlloc(&debkeydata[NuRainKey], 0);
            if (debkeydata[NuRainKey].count == 0) {
                NuRainKey = -1;
            }
        }

        if (NuRainKey != -1 && NuRainFall != 0.0f) {
            if (debkeydata[NuRainKey].reqcount < debkeydata[NuRainKey].count) {
                DebReAlloc2(&debkeydata[NuRainKey]);
            }

            if (NuFabs(global_camera.mtx._30 - NuRainOld._30) > 1.0f ||
                NuFabs(global_camera.mtx._31 - NuRainOld._31) > 1.0f ||
                NuFabs(global_camera.mtx._32 - NuRainOld._32) > 1.0f) {
                delta.x = global_camera.mtx._30 + global_camera.mtx._20 * 3.5f - NuRainOld._30 - NuRainOld._20 * 3.5f;
                delta.y = global_camera.mtx._31 + global_camera.mtx._21 * 3.5f - NuRainOld._31 - NuRainOld._21 * 3.5f;
                delta.z = global_camera.mtx._32 + global_camera.mtx._22 * 3.5f - NuRainOld._32 - NuRainOld._22 * 3.5f;

                for (i = 0; i < debkeydata[NuRainKey].count * 32; i++) {
                    deb = &debkeydata[NuRainKey].chunk[i / 32].normal->debris[i % 32];
                    deb->x += delta.x;
                    deb->y += delta.y;
                    deb->z += delta.z;
                }

                NuRainOld._30 = global_camera.mtx._30;
                NuRainOld._31 = global_camera.mtx._31;
                NuRainOld._32 = global_camera.mtx._32;
            }

            if (debkeydata[NuRainKey].count > 0 && !paused) {
                if (NuRainFall < 0.25f) {
                    numdrops = (int)(NuRainFall * 64.0f);
                    if (numdrops == 0) {
                        numdrops = 1;
                    }
                } else {
                    numdrops = 16;
                }

                NuRainWob += 0x2db;
                NuRainTwist += 0x377;
                NuCamAngx = 0x4000 - NuAtan2D(global_camera.mtx._11, global_camera.mtx._21);
                NuCamAngy = NuAtan2D(-global_camera.mtx._20, -global_camera.mtx._22) - 0x8000;
                NuCamAngxEx = (NuCamAngx * 15) / 8;
                if (NuCamAngxEx > 0x4000) {
                    NuCamAngxEx = 0x4000;
                }
                if (NuCamAngxEx < -0x4000) {
                    NuCamAngxEx = -0x4000;
                }

                for (i = 0; i < numdrops; i++) {
                    if (debkeydata[NuRainKey].pointer >= debkeydata[NuRainKey].count * 32) {
                        debkeydata[NuRainKey].pointer = 0;
                    }

                    deb = &debkeydata[NuRainKey].chunk[debkeydata[NuRainKey].pointer / 32].normal->debris[debkeydata[NuRainKey].pointer % 32];
                    deb->time = globaltime + timeincrement;
                    deb->etime = 64.0f / 0.6f;

                    spread = (1.0f - COS16(NuCamAngxEx)) * 3.0f + 1.0f;
                    ang = (int)((float)NuWindRand() * spread * 0.125f - spread * 4096.0f);
                    dist = ((float)NuWindRand() / spread) * (1.0f / 32768.0f);
                    dist = (dist * 8.0f + dist * dist) * (COS16(NuCamAngxEx) * 0.25f + 0.75f);
                    height = dist * 0.25f + 1.0f + SIN16(NuCamAngxEx);

                    deb->mx = COS16(NuCamAngx) * 3.0f + (float)NuWindRand() / (65535.0f * 2.0f) - 0.25f;
                    deb->my = -15.0f;
                    deb->mz = COS16(NuCamAngx) * 3.0f + (float)NuWindRand() / (65535.0f * 2.0f) - 0.25f;

                    dir = NuCamAngy + ang;
                    deb->x = global_camera.mtx._30 + SIN16(dir) * dist
                           - SIN16(NuCamAngy) * 2.0f * (COS16(NuCamAngxEx) * 0.75f + 0.25f)
                           + (deb->mx * height) / deb->my;
                    deb->y = global_camera.mtx._31 + height;
                    deb->z = global_camera.mtx._32 + COS16(dir) * dist
                           - COS16(NuCamAngy) * 2.0f * (COS16(NuCamAngxEx) * 0.75f + 0.25f)
                           + (deb->mz * height) / deb->my;

                    deb->mx += (global_camera.mtx._30 - NuRainOld._30) * 60.0f;
                    deb->my += (global_camera.mtx._31 - NuRainOld._31) * 60.0f;
                    deb->mz += (global_camera.mtx._32 - NuRainOld._32) * 60.0f;

                    debkeydata[NuRainKey].pointer++;
                }
            }
        }
    }

    NuRainOld = global_camera.mtx;
    if (NuRainKey != -1 && NuRainFall == 0.0f) {
        if (NuRainInactive < 64) {
            NuRainInactive++;
        } else {
            DebFreeInstantly(&NuRainKey);
            NuRainInactive = 0;
        }
    }
}

#define NURAIN_EMIT_VTX(u, v, vx, vy, adc) \
    *rndrstream_ptl->ptr.f32++ = (u);      \
    *rndrstream_ptl->ptr.f32++ = (v);      \
    *rndrstream_ptl->ptr.f32++ = 1.0f;     \
    rndrstream_ptl->ptr.u32++;             \
    *rndrstream_ptl->ptr.u32++ = (vx);     \
    *rndrstream_ptl->ptr.u32++ = (vy);     \
    *rndrstream_ptl->ptr.u32++ = 0xffffff; \
    *rndrstream_ptl->ptr.u32++ = (adc)

/* Emits GS triangle-strip quads for a screen-space raindrop head and 4-segment stretched tail into rndrstream_ptl.
 * Parameter order between integer and float arguments is a guess. */
void NuRainDrawDrop(int x, int y, float size, float stretch, int alpha)
{
    float dx;
    float dy;
    int x0;
    int x1;
    int y0;
    int y1;
    int i;

    x += (PS2_VCNTR_X - (nurndr_pixel_width >> 1)) << 4;
    y += (PS2_VCNTR_Y - (nurndr_pixel_height >> 1)) << 4;

    dx = size * 8.0f * 16.0f;
    dy = size * 3.0f * 16.0f;
    x += dx;
    y += dy;

    x0 = x - dx;
    x1 = x + dx * stretch;
    y0 = y - dy;
    y1 = y + dy;

    *rndrstream_ptl->ptr.u32++ = 0x80;
    *rndrstream_ptl->ptr.u32++ = 0x80;
    *rndrstream_ptl->ptr.u32++ = 0x80;
    *rndrstream_ptl->ptr.u32++ = alpha;

    NURAIN_EMIT_VTX(186.0f / 256.0f, 44.0f / 256.0f, x0, y0, 0x8000);
    NURAIN_EMIT_VTX(192.0f / 256.0f, 44.0f / 256.0f, x, y0, 0x8000);
    NURAIN_EMIT_VTX(186.0f / 256.0f, 53.0f / 256.0f, x0, y1, 0);
    NURAIN_EMIT_VTX(192.0f / 256.0f, 53.0f / 256.0f, x, y1, 0);

    for (i = 0; i < 4; i++) {
        int ty0 = (int)((y - dy) + dy * i * 0.5f);
        int ty1 = (int)((y - dy) + dy * (i + 1) * 0.5f);
        float tv0 = (i * 2.25f + 44.0f) * (1.0f / 256.0f);
        float tv1 = ((i + 1) * 2.25f + 44.0f) * (1.0f / 256.0f);

        *rndrstream_ptl->ptr.u32++ = 0x80;
        *rndrstream_ptl->ptr.u32++ = 0x80;
        *rndrstream_ptl->ptr.u32++ = 0x80;
        *rndrstream_ptl->ptr.u32++ = alpha;

        NURAIN_EMIT_VTX(192.0f / 256.0f, tv0, x, ty0, 0x8000);
        NURAIN_EMIT_VTX(198.0f / 256.0f, tv0, x1, ty0, 0x8000);
        NURAIN_EMIT_VTX(192.0f / 256.0f, tv1, x, ty1, 0);
        NURAIN_EMIT_VTX(198.0f / 256.0f, tv1, x1, ty1, 0);
    }
}

/* Clears the raindrop render target and draws 1-4 animated raindrops into it according to NuRainFall and camera pitch. */
void NuRainDrawShape(float pitchCos)
{
    int i;
    int x;
    int y;
    int alpha;
    float stretch;
    float size;

    NuRndrStreamLink(rndrstream_ptl);
    NuRndrStreamSetMisc(rndrstream_ptl);
    NuRndrSetRTarget(rndrstream_ptl, NuLgtHSurf[23]);
    NuRndrStreamAddMtl(rndrstream_ptl, NuLgtGreyNZMat);

    rndrstream_ptl->ptr.voidptr = vpDmaTag_CntEx(rndrstream_ptl->ptr.voidptr, 0x11000000, 0x50000000);
    rndrstream_ptl->ptr.u32--;
    rndrstream_ptl->ptr.voidptr = vtBeginDirect(rndrstream_ptl->ptr.voidptr, 0);
    rndrstream_ptl->ptr.voidptr = gsBeginGifPacket(rndrstream_ptl->ptr.voidptr, 0, 1, 0, 0, 0, 1, 0xe);
    *rndrstream_ptl->ptr.u64++ = cur_rt.FBP | (cur_rt.FBW << 16) | (cur_rt.PSM << 24);
    *rndrstream_ptl->ptr.u64++ = SCE_GS_FRAME_1;
    rndrstream_ptl->ptr.voidptr = gsCloseGifPacket(rndrstream_ptl->ptr.voidptr);
    rndrstream_ptl->ptr.voidptr = vtCloseDirect(rndrstream_ptl->ptr.voidptr);
    rndrstream_ptl->ptr.voidptr = vpDmaTag_Close(rndrstream_ptl->ptr.voidptr);

    for (i = 0; i < 1; i++) {
        NuRndrRectUVStream(rndrstream_ptl, i << 10, 0, 0x400, 0x200, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0xffffff);
    }

    NuRndrStreamAddMtl(rndrstream_ptl, DebMat[4]);
    NuRndrSetHalfPixel(rndrstream_ptl, 0);

    rndrstream_ptl->ptr.voidptr = vpDmaTag_CntEx(rndrstream_ptl->ptr.voidptr, 0x10000000, 0x50000000);
    rndrstream_ptl->ptr.u32--;
    rndrstream_ptl->ptr.voidptr = vtBeginDirect(rndrstream_ptl->ptr.voidptr, 0);
    rndrstream_ptl->ptr.voidptr = gsBeginGifPacket(
        rndrstream_ptl->ptr.voidptr, 0, 1, 1, 4, 0, 9,
        1, 2, 5, 2, 5, 2, 5, 2, 5);

    stretch = pitchCos * 5.0f + 0.5f;
    if (stretch < 1.0f) {
        stretch = 1.0f;
    }
    size = pitchCos * 0.25f + 0.75f;

    if (NuRainFall > 0.25f) {
        float opacity;

        x = (int)(SIN16(NuRainWob) * 128.0f + 224.0f);
        y = (int)(COS16(NuRainWob) * 16.0f + 32.0f);
        opacity = (NuRainFall - 0.25f) * 448.0f;
        alpha = (int)opacity;
        if (opacity > 112.0f) {
            alpha = 112;
        }
        NuRainDrawDrop(x, y, size, stretch, alpha);
    }

    if (NuRainFall > 0.5f) {
        float opacity;

        x = (int)(SIN16(NuRainWob + 27000) * 128.0f + 192.0f);
        y = (int)(COS16(NuRainWob + 17000) * 16.0f + 128.0f);
        opacity = (NuRainFall - 0.25f) * 384.0f;
        alpha = (int)opacity;
        if (opacity > 96.0f) {
            alpha = 96;
        }
        NuRainDrawDrop(x, y, size, stretch, alpha);
    }

    NuRainDrawDrop(
        (int)(SIN16(NuRainWob + 54300) * 128.0f + 128.0f),
        (int)(COS16(NuRainWob + 44000) * 16.0f + 256.0f),
        size,
        stretch,
        128);

    if (NuRainFall > 0.75f) {
        NuRainDrawDrop(
            (int)(SIN16(NuRainWob + 14300) * 128.0f + 256.0f),
            (int)(COS16(NuRainWob + 10000) * 16.0f + 384.0f),
            size,
            stretch,
            (int)((NuRainFall - 0.75f) * 384.0f));
    }

    rndrstream_ptl->ptr.voidptr = gsCloseGifPacket(rndrstream_ptl->ptr.voidptr);
    rndrstream_ptl->ptr.voidptr = vtCloseDirect(rndrstream_ptl->ptr.voidptr);
    rndrstream_ptl->ptr.voidptr = vpDmaTag_Close(rndrstream_ptl->ptr.voidptr);

    NuRndrSetRTarget(rndrstream_ptl, -1);
    NuRndrSetHalfPixel(rndrstream_ptl, 1);
    rndrstream_free.voidptr = vpDmaTag_Next(rndrstream_ptl->ptr.voidptr, 0);
}

/* Renders the raindrop texture and particle group, then updates the 64 rotated quad shapes in the particle DMA header.
 * The order of NuRndrParticleGroup's parameters is a guess. */
void NuRainDraw(int vramAddr)
{
    VARIPTR scratch;
    NUMTX *mtx;
    NUVEC4 *v;
    NUMTX *vpcsmtx;
    int ang;
    int i;
    int dropAng;
    float w;
    float h;
    unsigned char bx0;
    unsigned char by0;
    unsigned char bdx;
    unsigned char bdy;

    if (!testrain || !NuLgtHSurf[23]) {
        return;
    }

    scratch.voidptr = NuScratchAlloc32(0xd0);
    scratch.intaddr = NU_ALIGN16(scratch.intaddr);
    mtx = scratch.mtx44++;
    v = scratch.vec4;

    vpcsmtx = NuCameraGetVPCSMtx();

    v[0].x = global_camera.mtx._30 + SIN16(NuCamAngy) * 2.0f;
    v[0].y = global_camera.mtx._31;
    v[0].z = global_camera.mtx._32 + COS16(NuCamAngy) * 2.0f;
    v[0].w = 1.0f;

    v[1].x = global_camera.mtx._30 + SIN16(NuCamAngy) * 2.0f + COS16(NuCamAngx) * 0.03f;
    v[1].y = global_camera.mtx._31 - 0.15f;
    v[1].z = global_camera.mtx._32 + COS16(NuCamAngy) * 2.0f + COS16(NuCamAngx) * 0.03f;
    v[1].w = 1.0f;

    NuVec4MtxTransformVU0(&v[0], &v[0], vpcsmtx);
    NuVec4ScaleXYZVU0(&v[0], &v[0], 1.0f / v[0].w);
    NuVec4MtxTransformVU0(&v[1], &v[1], vpcsmtx);
    NuVec4ScaleXYZVU0(&v[1], &v[1], 1.0f / v[1].w);

    ang = NuAtan2D(((v[1].x - v[0].x) * 256.0f) / 640.0f, v[0].y - v[1].y);

    NuTexAssignAddr(NuLgtSurf[23]->tid, vramAddr);
    NuTexAssignAddr(NuLgtSurf[24]->tid, vramAddr);
    NuMtxSetIdentity(mtx);

    if (NuRainKey != -1 && debkeydata[NuRainKey].count > 0) {
        if (debtab[debkeydata[NuRainKey].type]->DmaDebTypePointer == NULL) {
            GenericDebinfoDmaTypeUpdate(debtab[debkeydata[NuRainKey].type]);
        }

        NuRainDrawShape(COS16(NuCamAngxEx));
        NuRndrParticleGroup(
            debkeydata[NuRainKey].chunk[0].normal,
            debtab[debkeydata[NuRainKey].type]->DmaDebTypePointer,
            NuLgtSurf[24],
            mtx,
            0,
            globaltime,
            1.0f,
            1.0f,
            15.0f);

        debtab[debkeydata[NuRainKey].type]->DmaDebTypePointer->u0 = 0;
        debtab[debkeydata[NuRainKey].type]->DmaDebTypePointer->u2 = 0;
        debtab[debkeydata[NuRainKey].type]->DmaDebTypePointer->u1 = 0x3f0;
        debtab[debkeydata[NuRainKey].type]->DmaDebTypePointer->u3 = 0x3f0;
        debtab[debkeydata[NuRainKey].type]->DmaDebTypePointer->v0 = 0;
        debtab[debkeydata[NuRainKey].type]->DmaDebTypePointer->v1 = 0;
        debtab[debkeydata[NuRainKey].type]->DmaDebTypePointer->v2 = 0x1f0;
        debtab[debkeydata[NuRainKey].type]->DmaDebTypePointer->v3 = 0x1f0;

        for (i = 0; i < 64; i++) {
            dropAng = (int)((float)ang + SIN16(i * 3777 + NuRainTwist) * 512.0f);
            w = 500.0f - COS16(NuCamAngx) * 250.0f;
            h = COS16(NuCamAngxEx) * 1000.0f + 1000.0f;

            bx0 = *(unsigned char *)&debtab[debkeydata[NuRainKey].type]->DmaDebTypePointer->Data[i].x0;
            by0 = *(unsigned char *)&debtab[debkeydata[NuRainKey].type]->DmaDebTypePointer->Data[i].y0;
            bdx = *(unsigned char *)&debtab[debkeydata[NuRainKey].type]->DmaDebTypePointer->Data[i].dx;
            bdy = *(unsigned char *)&debtab[debkeydata[NuRainKey].type]->DmaDebTypePointer->Data[i].dy;

            debtab[debkeydata[NuRainKey].type]->DmaDebTypePointer->Data[i].x0 =
                ((-w * COS16(dropAng) + h * SIN16(dropAng)) * 640.0f) / 224.0f;
            debtab[debkeydata[NuRainKey].type]->DmaDebTypePointer->Data[i].y0 =
                -w * SIN16(dropAng) - h * COS16(dropAng);
            debtab[debkeydata[NuRainKey].type]->DmaDebTypePointer->Data[i].x1 =
                ((w * COS16(dropAng) - h * SIN16(dropAng)) * 640.0f) / 224.0f;
            debtab[debkeydata[NuRainKey].type]->DmaDebTypePointer->Data[i].y1 =
                w * SIN16(dropAng) + h * COS16(dropAng);
            debtab[debkeydata[NuRainKey].type]->DmaDebTypePointer->Data[i].dx =
                ((-h * 2.0f * SIN16(dropAng)) * 640.0f) / 224.0f;
            debtab[debkeydata[NuRainKey].type]->DmaDebTypePointer->Data[i].dy =
                h * 2.0f * COS16(dropAng);

            *(unsigned char *)&debtab[debkeydata[NuRainKey].type]->DmaDebTypePointer->Data[i].x0 = bx0;
            *(unsigned char *)&debtab[debkeydata[NuRainKey].type]->DmaDebTypePointer->Data[i].y0 = by0;
            *(unsigned char *)&debtab[debkeydata[NuRainKey].type]->DmaDebTypePointer->Data[i].dx = bdx;
            *(unsigned char *)&debtab[debkeydata[NuRainKey].type]->DmaDebTypePointer->Data[i].dy = bdy;
        }
    }

    NuScratchRelease();
}

/* Sets the rain intensity NuRainFall, clamped to the range [0.0f, 1.0f]. */
void NuRainSetFall(float fall)
{
    if (fall < 0.0f) {
        NuRainFall = 0.0f;
    } else if (fall > 1.0f) {
        NuRainFall = 1.0f;
    } else {
        NuRainFall = fall;
    }
}
