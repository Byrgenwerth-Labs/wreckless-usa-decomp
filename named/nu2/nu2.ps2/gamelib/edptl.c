#include "edptl.h"

/* Registers the pointer to the game character's world location with the editor. */
void edppRegisterPointerToGameCharLocation(NUVEC *loc) {
    edmainRegisterLocVec(loc);
}

/* Creates a new particle emitter instance at pos with the given debris effect type. */
int edppPtlCreate(NUVEC *pos, int type) {
    int idx;

    idx = 0;
    if (edpp_instances_used != EDPP_MAX_PTLS) {
        while (edpp_ptls[idx].handle != EDPP_HANDLE_FREE) {
            idx++;
        }

        AddDebrisEffect(&edpp_ptls[idx].handle, type, pos->x, pos->y, pos->z);
        if (edpp_ptls[idx].handle != EDPP_HANDLE_FREE) {
            edpp_ptls[idx].refoff = 0.0f;
            edpp_ptls[idx].refbounce = 0.9f;
            edpp_ptls[idx].group_id = 0;
            edpp_ptls[idx].pos = *pos;
            edpp_ptls[idx].type = type;
            edpp_ptls[idx].offset = edpp_offset;
            edpp_ptls[idx].trigger_type = 0;
            edpp_ptls[idx].trigger_id = -1;
            edpp_ptls[idx].trigger_var = 0.0f;
            edpp_ptls[idx].page_id = edbits_particle_page;
            edpp_ptls[idx].rotz = edpp_rotz;
            edpp_ptls[idx].roty = edpp_roty;
            edpp_ptls[idx].emitrotz = edpp_emitrotz;
            edpp_ptls[idx].emitroty = edpp_emitroty;
            strcpy(edpp_ptls[idx].name, debtab[edpp_ptls[idx].type]->id);

            DebrisOrientation(edpp_ptls[idx].handle, edpp_ptls[idx].rotz, edpp_ptls[idx].roty);
            DebrisEmitterOrientation(edpp_ptls[idx].handle, edpp_ptls[idx].emitrotz, edpp_ptls[idx].emitroty);
            DebrisStartOffset(edpp_ptls[idx].handle, edpp_ptls[idx].offset);
            DebrisReflectionOrientation(edpp_ptls[idx].handle, edpp_ptls[idx].refrotz, edpp_ptls[idx].refroty,
                                        edpp_ptls[idx].refoff, edpp_ptls[idx].refbounce);
            DebrisSetGroupID(edpp_ptls[idx].handle, edpp_ptls[idx].group_id);
            DebrisSetRoomID(edpp_ptls[idx].handle, 0);

            edpp_instances_used++;
            return idx;
        }
    }

    return -1;
}

/* Creates a copy of particle emitter instance src at pos. */
int edppPtlCreateCopy(NUVEC *pos, int src) {
    int idx;

    idx = 0;
    if (edpp_instances_used != EDPP_MAX_PTLS) {
        while (edpp_ptls[idx].handle != EDPP_HANDLE_FREE) {
            idx++;
        }

        AddDebrisEffect(&edpp_ptls[idx].handle, edpp_ptls[src].type, pos->x, pos->y, pos->z);
        if (edpp_ptls[idx].handle != EDPP_HANDLE_FREE) {
            edpp_ptls[idx].group_id = edpp_ptls[src].group_id;
            edpp_ptls[idx].page_id = edpp_ptls[src].page_id;
            edpp_ptls[idx].refoff = edpp_ptls[src].refoff;
            edpp_ptls[idx].refbounce = edpp_ptls[src].refbounce;
            edpp_ptls[idx].pos = *pos;
            edpp_ptls[idx].type = edpp_ptls[src].type;
            edpp_ptls[idx].rotz = edpp_ptls[src].rotz;
            edpp_ptls[idx].roty = edpp_ptls[src].roty;
            edpp_ptls[idx].emitrotz = edpp_ptls[src].emitrotz;
            edpp_ptls[idx].emitroty = edpp_ptls[src].emitroty;
            edpp_ptls[idx].offset = edpp_ptls[src].offset;
            edpp_ptls[idx].trigger_type = edpp_ptls[src].trigger_type;
            edpp_ptls[idx].trigger_id = edpp_ptls[src].trigger_id;
            edpp_ptls[idx].trigger_var = edpp_ptls[src].trigger_var;
            strcpy(edpp_ptls[idx].name, debtab[edpp_ptls[idx].type]->id);

            DebrisOrientation(edpp_ptls[idx].handle, edpp_ptls[idx].rotz, edpp_ptls[idx].roty);
            DebrisEmitterOrientation(edpp_ptls[idx].handle, edpp_ptls[idx].emitrotz, edpp_ptls[idx].emitroty);
            DebrisStartOffset(edpp_ptls[idx].handle, edpp_ptls[idx].offset);
            DebrisReflectionOrientation(edpp_ptls[idx].handle, edpp_ptls[idx].refrotz, edpp_ptls[idx].refroty,
                                        edpp_ptls[idx].refoff, edpp_ptls[idx].refbounce);
            DebrisSetGroupID(edpp_ptls[idx].handle, edpp_ptls[idx].group_id);
            DebrisSetRoomID(edpp_ptls[idx].handle, edpp_page_scene[edpp_ptls[idx].page_id]);

            edpp_instances_used++;
            return idx;
        }
    }

    return -1;
}

/* Moves particle emitter instance idx to pos and applies the current editor orientations. */
int edppPtlPlace(int idx, NUVEC *pos) {
    DebrisEmiterPos(edpp_ptls[idx].handle, pos->x, pos->y, pos->z);
    DebrisOrientation(edpp_ptls[idx].handle, edpp_rotz, edpp_roty);
    DebrisEmitterOrientation(edpp_ptls[idx].handle, edpp_emitrotz, edpp_emitroty);
    DebrisReflectionOrientation(edpp_ptls[idx].handle, edpp_refrotz, edpp_refroty,
                                edpp_ptls[idx].refoff, edpp_ptls[idx].refbounce);

    edpp_ptls[idx].pos = *pos;
    edpp_ptls[idx].emitrotz = edpp_emitrotz;
    edpp_ptls[idx].emitroty = edpp_emitroty;
    edpp_ptls[idx].rotz = edpp_rotz;
    edpp_ptls[idx].roty = edpp_roty;
    edpp_ptls[idx].refrotz = edpp_refrotz;
    edpp_ptls[idx].refroty = edpp_refroty;

    return idx;
}

/* Replaces the debris effect type of particle emitter instance idx. */
int edppPtlChangeType(int idx, int type) {
    if (edpp_ptls[idx].type != type) {
        if (edpp_ptls[idx].handle != EDPP_HANDLE_FREE) {
            if (edpp_ptls[idx].handle != EDPP_HANDLE_SHELVED) {
                DebFreeInstantly(&edpp_ptls[idx].handle);
            }
            edpp_ptls[idx].handle = EDPP_HANDLE_FREE;
            edpp_instances_used--;
        }

        AddDebrisEffect(&edpp_ptls[idx].handle, type,
                        edpp_ptls[idx].pos.x, edpp_ptls[idx].pos.y, edpp_ptls[idx].pos.z);
        edpp_ptls[idx].type = type;
    }

    return idx;
}

/* Collects up to 8 active particle emitter instances inside the copy box around the camera. */
void edppMultipleCopyCopy(void) {
    NUVEC diff;
    int idx;

    edpp_copy_source_count = 0;
    for (idx = 0; idx < EDPP_MAX_PTLS; idx++) {
        if (edpp_ptls[idx].handle != EDPP_HANDLE_FREE &&
            edpp_ptls[idx].handle != EDPP_HANDLE_SHELVED) {
            NuVecSub(&diff, &edpp_cam_pos, &edpp_ptls[idx].pos);
            if (NuFabs(diff.x) <= edpp_copy_size &&
                NuFabs(diff.y) <= edpp_copy_size &&
                NuFabs(diff.z) <= edpp_copy_size) {
                edpp_copy_source_count++;
                edpp_copy_source[edpp_copy_source_count - 1] = idx;
                if (edpp_copy_source_count == EDPP_MAX_COPY_SOURCES) {
                    break;
                }
            }
        }
    }

    edpp_copyroty = 0;
    edpp_copy_source_vec = edpp_cam_pos;
}

/* Pastes all copied particle emitter instances relative to the camera with Y rotation. */
void edppMultipleCopyPaste(void) {
    NUVEC offset;
    NUVEC pos;
    int i;
    int idx;

    if (edpp_copy_source_count != 0) {
        for (i = 0; i < edpp_copy_source_count; i++) {
            NuVecSub(&offset, &edpp_ptls[edpp_copy_source[i]].pos, &edpp_copy_source_vec);
            NuVecRotateY(&offset, &offset, edpp_copyroty);
            NuVecAdd(&pos, &edpp_cam_pos, &offset);

            idx = edppPtlCreateCopy(&pos, edpp_copy_source[i]);
            if (idx != -1) {
                edpp_ptls[idx].emitroty += edpp_copyroty;
                DebrisEmitterOrientation(edpp_ptls[idx].handle, edpp_ptls[idx].emitrotz, edpp_ptls[idx].emitroty);
            }
        }
    }
}

/* Processes controller input for camera movement, emitter placement, multi-copy and D-pad tuning. */
void edppDoInput(NUPAD *pad) {
    if ((pad->paddata & SCE_PADselect) == 0) {
        edcamDoInput();
    }

    if ((pad->paddata & SCE_PADselect) != 0) {
        if ((pad->paddata_db & SCE_PADRright) != 0) {
            if (edpp_copy_mode != 0) {
                edpp_copy_mode = 0;
            } else {
                edpp_copy_mode = 1;
                edpp_copy_source_count = 0;
            }
        }

        if (edpp_nearest != -1) {
            if ((pad->paddata_db & SCE_PADR1) != 0) {
                do {
                    edpp_nearest++;
                    if (edpp_nearest == EDPP_MAX_PTLS) {
                        edpp_nearest = 0;
                    }
                } while (edpp_ptls[edpp_nearest].handle == EDPP_HANDLE_FREE ||
                         edpp_ptls[edpp_nearest].handle == EDPP_HANDLE_SHELVED);
            }

            if ((pad->paddata_db & SCE_PADR2) != 0) {
                do {
                    edpp_nearest--;
                    if (edpp_nearest == -1) {
                        edpp_nearest = EDPP_MAX_PTLS - 1;
                    }
                } while (edpp_ptls[edpp_nearest].handle == EDPP_HANDLE_FREE ||
                         edpp_ptls[edpp_nearest].handle == EDPP_HANDLE_SHELVED);
            }
        } else {
            edppDetermineNearest(-1.0f);
        }

        if (edpp_nearest != -1) {
            edcamSetPos(&edpp_ptls[edpp_nearest].pos);
            edpp_rotz = edpp_ptls[edpp_nearest].rotz;
            edpp_roty = edpp_ptls[edpp_nearest].roty;
            edpp_emitrotz = edpp_ptls[edpp_nearest].emitrotz;
            edpp_emitroty = edpp_ptls[edpp_nearest].emitroty;
            edpp_offset = edpp_ptls[edpp_nearest].offset;
            edpp_create_type = edpp_ptls[edpp_nearest].type;
            edpp_effect_list = debtab[edpp_ptls[edpp_nearest].type]->listid;
        }
    }

    if (edpp_snap_enabled != 0) {
        edcamGetPosAngSnap(&edpp_cam_pos, &edpp_cam_ax, &edpp_cam_ay);
    } else {
        edcamGetPosAng(&edpp_cam_pos, &edpp_cam_ax, &edpp_cam_ay);
    }

    if ((pad->paddata & SCE_PADselect) == 0) {
        if ((pad->paddata_db & SCE_PADRleft) != 0) {
            edpp_active_menu = ptloptmenu;
        }

        if ((pad->paddata_db & SCE_PADRdown) != 0) {
            if (edpp_copy_mode != 0) {
                edppMultipleCopyPaste();
            } else if (edpp_create_type != -1) {
                edppPtlCreate(&edpp_cam_pos, edpp_create_type);
            }
        }

        if ((pad->paddata & SCE_PADRright) != 0) {
            if (edpp_copy_mode != 0) {
                edppMultipleCopyCopy();
            } else if (edpp_nearest != -1) {
                edppPtlPlace(edpp_nearest, &edpp_cam_pos);
            }
        }

        if ((pad->paddata_db & SCE_PADRup) != 0) {
            if (edpp_copy_mode != 0) {
                edpp_copy_source_count = 0;
                edpp_copyroty = 0;
            } else {
                if (edpp_nearest != -1) {
                    int idx = edpp_nearest;
                    if (edpp_ptls[idx].handle != EDPP_HANDLE_FREE) {
                        if (edpp_ptls[idx].handle != EDPP_HANDLE_SHELVED) {
                            DebFreeInstantly(&edpp_ptls[idx].handle);
                        }
                        edpp_ptls[idx].handle = EDPP_HANDLE_FREE;
                        edpp_instances_used--;
                    }
                }
                edpp_nearest = -1;
            }
        }
    }

    if (edpp_copy_mode != 0) {
        edpp_copy_size += (float)pad->l_algpad_u / 5000.0f;
        edpp_copy_size -= (float)pad->l_algpad_d / 5000.0f;
        if (edpp_copy_size < 0.05f) {
            edpp_copy_size = 0.05f;
        }
        if (edpp_copy_size > 2.0f) {
            edpp_copy_size = 2.0f;
        }
        edpp_copyroty += pad->l_algpad_r;
        edpp_copyroty -= pad->l_algpad_l;
    } else if (edpp_dpad_mode == 1) {
        edpp_roty += pad->l_algpad_r;
        edpp_roty -= pad->l_algpad_l;
        edpp_rotz += pad->l_algpad_u;
        if (edpp_rotz > 0) {
            edpp_rotz = 0;
        }
        edpp_rotz -= pad->l_algpad_d;
        if (edpp_rotz < -NU_HALF_TURN) {
            edpp_rotz = -NU_HALF_TURN;
        }
    } else if (edpp_dpad_mode == 0) {
        edpp_emitroty += pad->l_algpad_r;
        edpp_emitroty -= pad->l_algpad_l;
        edpp_emitrotz += pad->l_algpad_u;
        if (edpp_emitrotz > NU_HALF_TURN) {
            edpp_emitrotz = NU_HALF_TURN;
        }
        edpp_emitrotz -= pad->l_algpad_d;
        if (edpp_emitrotz < -NU_HALF_TURN) {
            edpp_emitrotz = -NU_HALF_TURN;
        }
    } else if (edpp_dpad_mode == 3) {
        edpp_refroty += pad->l_algpad_r;
        edpp_refroty -= pad->l_algpad_l;
        edpp_refrotz += pad->l_algpad_u;
        if (edpp_refrotz > 0) {
            edpp_refrotz = 0;
        }
        edpp_refrotz -= pad->l_algpad_d;
        if (edpp_refrotz < -NU_HALF_TURN) {
            edpp_refrotz = -NU_HALF_TURN;
        }
    } else if (edpp_dpad_mode == 2) {
        if (pad->l_algpad_u == 0xff || (pad->paddata_db & SCE_PADLup) != 0) {
            edpp_offset++;
        }
        if (pad->l_algpad_d == 0xff || (pad->paddata_db & SCE_PADLdown) != 0) {
            edpp_offset--;
        }
        if (edpp_offset < 0) {
            edpp_offset = 0;
        }
    }
}

/* Draws the active collision spheres for debris instance key using its effect definition. */
void edppDrawSpheres(debinftype *info, int key) {
    NUVEC pos;
    int i;
    int slot;
    float t;
    float frac;
    float radius;

    if (info->numspheres != 0) {
        for (i = 0; i < info->numspheres; i++) {
            t = debkeydata[key].spheres[i].t;
            if (t != -1.0f) {
                pos.x = debkeydata[key].spheres[i].emit.x * t + debkeydata[key].x;
                pos.y = debkeydata[key].spheres[i].emit.y * t + info->grav * (t * t) + debkeydata[key].y;
                pos.z = debkeydata[key].spheres[i].emit.z * t + debkeydata[key].z;
                frac = t / info->etime;

                for (slot = 0; slot < 7; slot++) {
                    if (frac >= info->sphereslot[slot].t && frac <= info->sphereslot[slot + 1].t) {
                        break;
                    }
                }

                radius = info->sphereslot[slot].r +
                         ((frac - info->sphereslot[slot].t) /
                          (info->sphereslot[slot + 1].t - info->sphereslot[slot].t)) *
                         (info->sphereslot[slot + 1].r - info->sphereslot[slot].r);
                pos.y -= radius;
                SphereDraw(&pos, radius, 1.0f);
            }
        }
    }
}

/* Draws the 3D editor cursor axes, emitter/reflection guides, and the 2D HUD info box. */
void edppDrawCursor(void) {
    NUVTX_TC1 vtx[2];
    NUVEC vec;
    int rotz;
    int roty;
    debinftype *info;
    int chunk_size;

    if (edpp_copy_mode != 0) {
        rotz = edpp_copyrotz;
        roty = edpp_copyroty;
    } else {
        rotz = edpp_rotz;
        roty = edpp_roty;
    }

    vec.x = 0.5f;
    vec.y = 0.0f;
    vec.z = 0.0f;
    NuVecRotateZ(&vec, &vec, rotz);
    NuVecRotateY(&vec, &vec, roty);

    vtx[0].pnt.x = edpp_cam_pos.x - vec.x;
    vtx[0].pnt.y = edpp_cam_pos.y - vec.y;
    vtx[0].pnt.z = edpp_cam_pos.z - vec.z;
    vtx[1].pnt.x = edpp_cam_pos.x;
    vtx[1].pnt.y = edpp_cam_pos.y;
    vtx[1].pnt.z = edpp_cam_pos.z;
    vtx[0].diffuse = 0xffffffff;
    vtx[1].diffuse = 0xffffffff;
    NuRndrLine3d(vtx, edpp_mtl, NULL);

    vtx[0].pnt.x = edpp_cam_pos.x;
    vtx[0].pnt.y = edpp_cam_pos.y;
    vtx[0].pnt.z = edpp_cam_pos.z;
    vtx[1].pnt.x = edpp_cam_pos.x + vec.x;
    vtx[1].pnt.y = edpp_cam_pos.y + vec.y;
    vtx[1].pnt.z = edpp_cam_pos.z + vec.z;
    vtx[0].diffuse = 0xff00ff00;
    vtx[1].diffuse = 0xff00ff00;
    NuRndrLine3d(vtx, edpp_mtl, NULL);

    vec.x = 0.0f;
    vec.y = 0.5f;
    vec.z = 0.0f;
    NuVecRotateZ(&vec, &vec, rotz);
    NuVecRotateY(&vec, &vec, roty);

    vtx[0].pnt.x = edpp_cam_pos.x - vec.x;
    vtx[0].pnt.y = edpp_cam_pos.y - vec.y;
    vtx[0].pnt.z = edpp_cam_pos.z - vec.z;
    vtx[1].pnt.x = edpp_cam_pos.x;
    vtx[1].pnt.y = edpp_cam_pos.y;
    vtx[1].pnt.z = edpp_cam_pos.z;
    vtx[0].diffuse = 0xffffffff;
    vtx[1].diffuse = 0xffffffff;
    NuRndrLine3d(vtx, edpp_mtl, NULL);

    vtx[0].pnt.x = edpp_cam_pos.x;
    vtx[0].pnt.y = edpp_cam_pos.y;
    vtx[0].pnt.z = edpp_cam_pos.z;
    vtx[1].pnt.x = edpp_cam_pos.x + vec.x;
    vtx[1].pnt.y = edpp_cam_pos.y + vec.y;
    vtx[1].pnt.z = edpp_cam_pos.z + vec.z;
    vtx[0].diffuse = 0xff00ff00;
    vtx[1].diffuse = 0xff00ff00;
    NuRndrLine3d(vtx, edpp_mtl, NULL);

    vec.x = 0.0f;
    vec.y = 0.0f;
    vec.z = 0.5f;
    NuVecRotateZ(&vec, &vec, rotz);
    NuVecRotateY(&vec, &vec, roty);

    vtx[0].pnt.x = edpp_cam_pos.x - vec.x;
    vtx[0].pnt.y = edpp_cam_pos.y - vec.y;
    vtx[0].pnt.z = edpp_cam_pos.z - vec.z;
    vtx[1].pnt.x = edpp_cam_pos.x;
    vtx[1].pnt.y = edpp_cam_pos.y;
    vtx[1].pnt.z = edpp_cam_pos.z;
    vtx[0].diffuse = 0xffffffff;
    vtx[1].diffuse = 0xffffffff;
    NuRndrLine3d(vtx, edpp_mtl, NULL);

    vtx[0].diffuse = 0xff00ff00;
    vtx[1].diffuse = 0xff00ff00;
    vtx[1].pnt.x = edpp_cam_pos.x + vec.x;
    vtx[1].pnt.y = edpp_cam_pos.y + vec.y;
    vtx[1].pnt.z = edpp_cam_pos.z + vec.z;
    vtx[0].pnt.x = edpp_cam_pos.x;
    vtx[0].pnt.y = edpp_cam_pos.y;
    vtx[0].pnt.z = edpp_cam_pos.z;
    NuRndrLine3d(vtx, edpp_mtl, NULL);

    if (edpp_copy_mode != 0) {
        edbitsDrawCube(edpp_cam_pos.x, edpp_cam_pos.y, edpp_cam_pos.z,
                       edpp_copy_size, edpp_copy_size, edpp_copy_size,
                       0, 0, 0, 0, 0xffffffff, edpp_mtl);
    } else {
        vec.x = 0.0f;
        vec.y = 0.375f;
        vec.z = 0.0f;
        NuVecRotateZ(&vec, &vec, edpp_emitrotz);
        NuVecRotateY(&vec, &vec, edpp_emitroty);
        NuVecRotateZ(&vec, &vec, rotz);
        NuVecRotateY(&vec, &vec, roty);

        vtx[0].diffuse = 0xff0000ff;
        vtx[1].diffuse = 0xff0000ff;
        vtx[1].pnt.x = edpp_cam_pos.x + vec.x;
        vtx[1].pnt.y = edpp_cam_pos.y + vec.y;
        vtx[1].pnt.z = edpp_cam_pos.z + vec.z;
        vtx[0].pnt.x = edpp_cam_pos.x;
        vtx[0].pnt.y = edpp_cam_pos.y;
        vtx[0].pnt.z = edpp_cam_pos.z;
        NuRndrLine3d(vtx, edpp_mtl, NULL);

        if (edpp_dpad_mode == 3) {
            vec.x = 0.0f;
            vec.y = 0.25f;
            vec.z = 0.0f;
            NuVecRotateZ(&vec, &vec, edpp_refrotz);
            NuVecRotateY(&vec, &vec, edpp_refroty);
            NuVecRotateZ(&vec, &vec, rotz);
            NuVecRotateY(&vec, &vec, roty);

            vtx[0].diffuse = 0xffff0000;
            vtx[1].diffuse = 0xffff0000;
            vtx[1].pnt.x = edpp_cam_pos.x + vec.x;
            vtx[1].pnt.y = edpp_cam_pos.y + vec.y;
            vtx[1].pnt.z = edpp_cam_pos.z + vec.z;
            vtx[0].pnt.x = edpp_cam_pos.x;
            vtx[0].pnt.y = edpp_cam_pos.y;
            vtx[0].pnt.z = edpp_cam_pos.z;
            NuRndrLine3d(vtx, edpp_mtl, NULL);

            if (edpp_nearest != -1) {
                vec.x = 0.0f;
                vec.y = edpp_ptls[edpp_nearest].refoff;
                vec.z = 0.0f;
                NuVecRotateZ(&vec, &vec, edpp_refrotz);
                NuVecRotateY(&vec, &vec, edpp_refroty);
                NuVecRotateZ(&vec, &vec, rotz);
                NuVecRotateY(&vec, &vec, roty);
                edbitsDrawCube(edpp_cam_pos.x + vec.x, edpp_cam_pos.y + vec.y, edpp_cam_pos.z + vec.z,
                               0.25f, 0.0f, 0.25f,
                               edpp_refrotz, edpp_refroty, rotz, roty, 0xffff0000, edpp_mtl);
            }
        }
    }

    NuRndrRect2di(0x1720, 0x9b0, 0xdc0, 0x410, 0x80808080, edpp_boxmtl);
    NuRndrRect2di(0x1710, 0x8f0, 0xde0, 0xc0, 0x80000000, edpp_boxmtl);
    NuRndrLine2di(0x1710, 0x9b0, 0x1710, 0xdc8, 0x80000000, edpp_boxmtl);
    NuRndrLine2di(0x24f0, 0x9b0, 0x24f0, 0xdc8, 0x80000000, edpp_boxmtl);
    NuRndrLine2di(0x1710, 0xdc8, 0x24f0, 0xdc8, 0x80000000, edpp_boxmtl);

    NuFntSet(app_fnt);
    NuFntSetPen(0x80808080);
    NuFntPrintEx(0x17c0, 0x988, 0, "Info Box");
    NuFntSetPen(0x80000000);

    if (edpp_copy_mode == 0) {
        if (edpp_effect_list == 1) {
            NuFntPrintEx(0x17c0, 0xa50, 0, "Current List: Level");
        } else if (edpp_effect_list == 0) {
            NuFntPrintEx(0x17c0, 0xa50, 0, "Current List: General");
        } else if (edpp_effect_list == 5) {
            NuFntPrintEx(0x17c0, 0xa50, 0, "Current List: Character");
        }

        if (edpp_create_type == -1) {
            NuFntPrintEx(0x17c0, 0xaf0, 0, "Current Type: <none>");
        } else {
            NuFntPrintEx(0x17c0, 0xaf0, 0, "Current Type: %s", debtab[edpp_create_type]->id);
        }
    }

    if (edpp_copy_mode != 0) {
        if (edpp_copy_source_count == 0) {
            NuFntPrintEx(0x17c0, 0xb90, 0, "Clipboard: <none>");
        } else {
            NuFntPrintEx(0x17c0, 0xb90, 0, "Clipboard: %d items", edpp_copy_source_count);
        }
    } else {
        if (edptl_clipboard_entry == -1) {
            NuFntPrintEx(0x17c0, 0xb90, 0, "Clipboard: <none>");
        } else {
            NuFntPrintEx(0x17c0, 0xb90, 0, "Clipboard: %s", debtab[edptl_clipboard_entry]->id);
        }
    }

    if (edpp_copy_mode != 0) {
        if (edpp_copy_enclosed > 8) {
            NuFntSetPen(0x80000080);
        }
        NuFntPrintEx(0x17c0, 0xc30, 0, "Enclosed: %d", edpp_copy_enclosed);
        NuFntSetPen(0x80000000);
    } else {
        if (edpp_nearest == -1) {
            NuFntPrintEx(0x17c0, 0xc30, 0, "Highlight: <none>");
        } else {
            info = debtab[debkeydata[edpp_ptls[edpp_nearest].handle].type];
            if (info->gensort == 0) {
                edbitsDrawCube(edpp_cam_pos.x, edpp_cam_pos.y, edpp_cam_pos.z,
                               info->variable_start.x, info->variable_start.y, info->variable_start.z,
                               edpp_emitrotz, edpp_emitroty, rotz, roty, 0xff0000ff, edpp_mtl);
                edppDrawSpheres(info, edpp_ptls[edpp_nearest].handle);
            }

            NuFntPrintEx(0x17c0, 0xc30, 0, "Highlight: %s", info->id);
            chunk_size = 32;
            NuFntPrintEx(0x17c0, 0xcd0, 0, "Particles:");
            if (info->mat == 7) {
                chunk_size = 12;
            }
            if (info->debnum > chunk_size * 32) {
                NuFntSetPen(0x80000080);
            }
            NuFntPrintEx(0x1cc0, 0xcd0, 0, "%d (%d)", info->debnum,
                         ((info->debnum - 1) / chunk_size) * chunk_size + chunk_size);
            NuFntSetPen(0x80000000);
        }
    }

    if (edpp_copy_mode != 0) {
        NuFntPrintEx(0x17c0, 0xd70, 0, "Multiple Copy Mode");
    } else if (edpp_dpad_mode == 0) {
        NuFntPrintEx(0x17c0, 0xd70, 0, "Dpad Mode: Emit Rotate");
    } else if (edpp_dpad_mode == 1) {
        NuFntPrintEx(0x17c0, 0xd70, 0, "Dpad Mode: Grav Rotate");
    } else if (edpp_dpad_mode == 2) {
        NuFntPrintEx(0x17c0, 0xd70, 0, "Dpad Mode: Offset (%d)", edpp_offset);
    } else if (edpp_dpad_mode == 3) {
        NuFntPrintEx(0x17c0, 0xd70, 0, "Dpad Mode: Reflections");
    }
}

/* Finds the active particle emitter nearest to the camera within max_dist (squared, or unbounded if < 0). */
void edppDetermineNearest(float max_dist) {
    NUVEC diff;
    float dist;
    int i;

    if (edpp_nearest != -1 && edpp_ptls[edpp_nearest].handle != EDPP_HANDLE_FREE) {
        NuVecSub(&diff, &edpp_cam_pos, &edpp_ptls[edpp_nearest].pos);
        dist = diff.x * diff.x + diff.y * diff.y + diff.z * diff.z;
        if (dist == 0.0f) {
            return;
        }
    }

    edpp_nearest = -1;
    for (i = 0; i < EDPP_MAX_PTLS; i++) {
        if (edpp_ptls[i].handle != EDPP_HANDLE_FREE &&
            edpp_ptls[i].handle != EDPP_HANDLE_SHELVED) {
            NuVecSub(&diff, &edpp_cam_pos, &edpp_ptls[i].pos);
            dist = diff.x * diff.x + diff.y * diff.y + diff.z * diff.z;
            if (max_dist < 0.0f || dist < max_dist) {
                edpp_nearest = i;
                max_dist = dist;
            }
        }
    }
}

/* Highlights emitters enclosed by the copy box and clipboard preview, or draws a cube on the nearest emitter. */
void edppHighlightNearest(void) {
    NUVEC diff;
    NUVEC offset;
    NUVEC pos;
    int i;

    if (edpp_copy_mode != 0) {
        edpp_copy_enclosed = 0;
        for (i = 0; i < EDPP_MAX_PTLS; i++) {
            if (edpp_ptls[i].handle != EDPP_HANDLE_FREE &&
                edpp_ptls[i].handle != EDPP_HANDLE_SHELVED) {
                NuVecSub(&diff, &edpp_cam_pos, &edpp_ptls[i].pos);
                if (NuFabs(diff.x) <= edpp_copy_size &&
                    NuFabs(diff.y) <= edpp_copy_size &&
                    NuFabs(diff.z) <= edpp_copy_size) {
                    edpp_copy_enclosed++;
                    edbitsDrawDiagonalCross(edpp_ptls[i].pos.x, edpp_ptls[i].pos.y, edpp_ptls[i].pos.z,
                                            0.05f, 0xffffffff, edpp_mtl);
                }
            }
        }

        if (edpp_copy_source_count > 0) {
            for (i = 0; i < edpp_copy_source_count; i++) {
                NuVecSub(&offset, &edpp_ptls[edpp_copy_source[i]].pos, &edpp_copy_source_vec);
                NuVecRotateY(&offset, &offset, edpp_copyroty);
                NuVecAdd(&pos, &edpp_cam_pos, &offset);
                edbitsDrawDiagonalCross(pos.x, pos.y, pos.z, 0.05f, 0xff808080, edpp_mtl);
            }
        }
    } else if (edpp_nearest != -1) {
        edbitsDrawCube(edpp_ptls[edpp_nearest].pos.x, edpp_ptls[edpp_nearest].pos.y, edpp_ptls[edpp_nearest].pos.z,
                       0.5f, 0.5f, 0.5f, 0, 0, 0, 0, 0xffffffff, edpp_mtl);
    }
}

/* Renders the particle editor camera, cursor, emitter highlights, and active menu. */
void edppRender(void) {
    edcamSet();
    edppDrawCursor();
    edppHighlightNearest();
    if (edpp_active_menu != NULL) {
        eduiMenuRender(edpp_active_menu);
    }
}

/* Applies the colour and alpha gradient picker stops to the nearest emitter's effect definition. */
void cbPtlApplyGrad(EdMenu *menu, EdMenuItem *item) {
    EdGradPoint keys[8];
    int count;

    if (grad_item != NULL) {
        count = eduiGradPickRead(grad_item, keys, 8);
        if (count >= 2 && count <= 8 && edpp_nearest != -1 &&
            edpp_ptls[edpp_nearest].handle != EDPP_HANDLE_FREE) {
            debinftype *info = debtab[debkeydata[edpp_ptls[edpp_nearest].handle].type];
            int i;

            for (i = 0; i < count; i++) {
                info->colslot[i].t = keys[i].t;
                info->colslot[i].r = keys[i].r * 255.0f;
                info->colslot[i].g = keys[i].g * 255.0f;
                info->colslot[i].b = keys[i].b * 255.0f;
            }
            DebUpdateEffect(info);
        }
    }

    if (grad_alpha_item != NULL) {
        count = eduiGradPickRead(grad_alpha_item, keys, 8);
        if (count >= 2 && count <= 8 && edpp_nearest != -1 &&
            edpp_ptls[edpp_nearest].handle != EDPP_HANDLE_FREE) {
            debinftype *info = debtab[debkeydata[edpp_ptls[edpp_nearest].handle].type];
            int i;

            for (i = 0; i < count; i++) {
                info->alpslot[i].t = keys[i].t;
                info->alpslot[i].a = keys[i].r * 255.0f;
            }
            DebUpdateEffect(info);
        }
    }
}

/* Copies the edited name text from a menu item into the current debris effect type. */
void cbChangeName(EdMenu *menu, EdMenuItem *item) {
    if (edpp_create_type != -1 && debtab[edpp_create_type] != NULL) {
        strcpy(debtab[edpp_create_type]->id, item->text);
    }
}

/* Closes the rename menu if the effect name is non-empty, or shows a duplicate-name message. */
void cbCancelChangeNameMenu(EdMenu *menu) {
    if (edpp_create_type != -1 && debtab[edpp_create_type] != NULL) {
        if (debtab[edpp_create_type]->id[0] == '\0') {
            CreateMessageMenu(menu, "Name Duplicate", NULL);
        } else {
            eduiMenuDestroy(edpp_change_name_menu);
            edpp_change_name_menu = NULL;
        }
    }
}

/* Destroys all instances of the current effect type, frees its slot, and detaches/notifies the menu (guess on detach/callback semantics). */
void cbPtlDeleteEffect(EdMenu *menu) {
    EdMenu *detached = NULL;
    int i;

    if (edpp_ptls[edpp_nearest].type == edpp_create_type) {
        edpp_nearest = -1;
    }

    for (i = 0; i < EDPP_MAX_PTLS; i++) {
        if (edpp_ptls[i].type == edpp_create_type) {
            if (edpp_ptls[i].handle != EDPP_HANDLE_FREE) {
                if (edpp_ptls[i].handle != EDPP_HANDLE_SHELVED) {
                    DebFreeInstantly(&edpp_ptls[i].handle);
                }
                edpp_ptls[i].handle = EDPP_HANDLE_FREE;
                edpp_instances_used--;
            }
        }
    }

    edppDetermineNearest(1.0f);
    edpp_types_used--;
    debtab[edpp_create_type] = NULL;

    if (menu->attached != NULL) {
        detached = menu->attached;
        eduiMenuDetach(menu);
    }

    if (menu->cancel_cb != NULL) {
        menu->cancel_cb(menu, detached);
    }

    edpp_create_type = -1;
}

/* Allocates a new debris effect slot cloned from the default slot 0 and detaches/notifies the menu. */
void cbPtlAddEffect(EdMenu *menu) {
    EdMenu *detached = NULL;
    int i;

    if (edpp_types_used < EDPP_MAX_TYPES) {
        for (i = 1; i < EDPP_MAX_TYPES; i++) {
            if (debtab[i] == NULL) {
                debtab[i] = &effecttypes[i];
                *debtab[i] = *debtab[0];
                sprintf(debtab[i]->id, "New%d", i);
                debtab[i]->listid = edpp_effect_list;
                edpp_create_type = i;
                edpp_types_used++;
                break;
            }
        }
    }

    if (menu->attached != NULL) {
        detached = menu->attached;
        eduiMenuDetach(menu);
    }

    if (menu->cancel_cb != NULL) {
        menu->cancel_cb(menu, detached);
    }
}

/* Allocates a new debris effect slot copied from the current effect type and detaches/notifies the menu. */
void cbPtlCopyEffect(EdMenu *menu) {
    EdMenu *detached = NULL;
    int i;

    if (edpp_types_used < EDPP_MAX_TYPES && edpp_create_type != -1) {
        for (i = 1; i < EDPP_MAX_TYPES; i++) {
            if (debtab[i] == NULL) {
                debtab[i] = &effecttypes[i];
                *debtab[i] = *debtab[edpp_create_type];
                debtab[i]->DmaDebTypePointer = NULL;
                sprintf(debtab[i]->id, "Copy%d", i);
                edpp_create_type = i;
                edpp_types_used++;
                break;
            }
        }
    }

    if (menu->attached != NULL) {
        detached = menu->attached;
        eduiMenuDetach(menu);
    }

    if (menu->cancel_cb != NULL) {
        menu->cancel_cb(menu, detached);
    }
}

/* Sets the ghost trail count of the nearest emitter's effect type and recalculates particle totals. */
void edptlcbApplyNumGhosts(EdMenu *menu, EdSliderItem *item) {
    debinftype *info;

    if (edpp_nearest != -1 && edpp_ptls[edpp_nearest].handle != EDPP_HANDLE_FREE) {
        info = debtab[debkeydata[edpp_ptls[edpp_nearest].handle].type];
        info->numghosts = item->value;
        UpdateTotalPtls(info);
    }
}

/* Updates the Y emit or start variance of the nearest emitter's effect type from a slider item. */
void cbPtlChangeY(EdMenu *menu, EdSliderItem *item) {
    debinftype *info;

    if (edpp_nearest != -1 && edpp_ptls[edpp_nearest].handle != EDPP_HANDLE_FREE) {
        info = debtab[debkeydata[edpp_ptls[edpp_nearest].handle].type];
        if (menu != NULL) {
            if (menu == ptlvaremitmenu) {
                if (info->gensort == 0 || info->gensort == 8 || info->gensort == 9 || info->gensort == 10) {
                    info->variable_emit.y = item->value;
                } else if (info->gensort == 6 || info->gensort == 7) {
                    info->variable_emit.y = (int)(item->value * (65536.0f / 360.0f));
                }
            } else if (menu == ptlvarstartmenu) {
                if (info->gensort == 0 || info->gensort == 8 || info->gensort == 9 || info->gensort == 10) {
                    info->variable_start.y = item->value;
                } else if (info->gensort == 6 || info->gensort == 7) {
                    info->variable_start.y = (int)(item->value * (65536.0f / 360.0f));
                }
            }
        }
    }
}

/* Updates the Z emit or start variance of the nearest emitter's effect type, clamping paired angles for gensort 11. */
void cbPtlChangeZ(EdMenu *menu, EdSliderItem *item) {
    debinftype *info;
    float max_angle;

    if (edpp_nearest != -1 && edpp_ptls[edpp_nearest].handle != EDPP_HANDLE_FREE) {
        info = debtab[debkeydata[edpp_ptls[edpp_nearest].handle].type];
        if (menu != NULL) {
            if (menu == ptlvaremitmenu) {
                if (info->gensort == 0 || info->gensort == 8 || info->gensort == 9 || info->gensort == 10) {
                    info->variable_emit.z = item->value;
                } else if (info->gensort == 6 || info->gensort == 7) {
                    info->variable_emit.z = (int)(item->value * (65536.0f / 360.0f));
                } else if (info->gensort == 11) {
                    info->variable_emit.z = (int)(item->value * (65536.0f / 360.0f));
                    max_angle = 16384.0f - info->variable_emit.z;
                    info->variable_start.z = (info->variable_start.z < max_angle) ? info->variable_start.z : max_angle;
                    info->variable_start.z = (info->variable_start.z > -max_angle) ? info->variable_start.z : -max_angle;
                }
            } else if (menu == ptlvarstartmenu) {
                if (info->gensort == 0 || info->gensort == 8 || info->gensort == 9 || info->gensort == 10) {
                    info->variable_start.z = item->value;
                } else if (info->gensort == 6 || info->gensort == 7) {
                    info->variable_start.z = (int)(item->value * (65536.0f / 360.0f));
                } else if (info->gensort == 11) {
                    info->variable_start.z = (int)(item->value * (65536.0f / 360.0f));
                    max_angle = 16384.0f - info->variable_start.z;
                    info->variable_emit.z = (info->variable_emit.z < max_angle) ? info->variable_emit.z : max_angle;
                    info->variable_emit.z = (info->variable_emit.z > -max_angle) ? info->variable_emit.z : -max_angle;
                }
            }
        }
    }
}

/* Simulates particle emission over one lifetime to recompute debnum and reallocate active instances. */
void UpdateTotalPtls(debinftype *info) {
    int total;
    int frames;
    int on_timer;
    int off_timer;
    int on_frame;
    int i;

    total = 0;
    on_frame = 0;
    off_timer = 1;
    frames = info->etime * 60.0f;

    if (info->ival_off == 0) {
        on_timer = frames;
    } else {
        on_timer = info->ival_on + info->ival_on_ran;
    }

    for (i = 0; i < frames; i++) {
        if (on_timer != 0) {
            if (info->generate >= 0) {
                total += info->generate;
            } else if ((on_frame % ABS(info->generate)) == 0) {
                total++;
            }
            on_timer--;
            on_frame++;
            if (on_timer == 0) {
                off_timer = info->ival_off;
            }
        } else {
            off_timer--;
            if (off_timer == 0) {
                on_timer = info->ival_on + info->ival_on_ran;
                on_frame = 0;
            }
        }
    }

    info->debnum = total;
    if (info->debnum <= 0) {
        info->debnum = 1;
    }
    info->debnum *= info->numghosts + 1;

    for (i = 0; i < EDPP_MAX_PTLS; i++) {
        if (edpp_ptls[i].handle != EDPP_HANDLE_FREE &&
            edpp_ptls[i].handle != EDPP_HANDLE_SHELVED &&
            debtab[debkeydata[edpp_ptls[i].handle].type] == info) {
            DebReAlloc(&debkeydata[edpp_ptls[i].handle], info->debnum);
        }
    }
}

/* Sets the particle generation rate of the nearest emitter's effect type and recalculates particle totals. */
void cbPtlChangeGenRate(EdMenu *menu, EdSliderItem *item) {
    debinftype *info;

    if (edpp_nearest != -1 && edpp_ptls[edpp_nearest].handle != EDPP_HANDLE_FREE) {
        info = debtab[debkeydata[edpp_ptls[edpp_nearest].handle].type];
        info->generate = item->value;
        UpdateTotalPtls(info);
    }
}

/* Opens and attaches the generation-rate slider submenu for the nearest emitter's effect type (guess on 16-byte item style contents). */
void cbChangeGenRateMenu(EdMenu *menu) {
    EdItemStyle style = { { 1, 2, 3, 4 } }; /* guess: 16-byte local constant at 0x00479678 */
    debinftype *info;

    if (edpp_nearest != -1 && edpp_ptls[edpp_nearest].handle != EDPP_HANDLE_FREE) {
        info = debtab[debkeydata[edpp_ptls[edpp_nearest].handle].type];
        changegenratemenu = eduiMenuCreate(70, 70, 180, 250, app_fnt, cbCancelChangeGenRateMenu, "Gen Rate");
        if (changegenratemenu != NULL) {
            eduiMenuAddItem(changegenratemenu,
                            eduiItemSliderCreateInt(0, &style, 0, cbPtlChangeGenRate,
                                                    superscale * -10.0f, superscale * 20.0f,
                                                    info->generate, "Gen Rate"));
            eduiMenuAttach(menu, changegenratemenu);
            changegenratemenu->x = menu->x + 10;
            changegenratemenu->y = menu->y + 40;
        }
    }
}

/* Sets the particle lifetime of the nearest emitter's effect type and recalculates particle totals. */
void cbPtlChangeETime(EdMenu *menu, EdSliderItem *item) {
    debinftype *info;

    if (edpp_nearest != -1 && edpp_ptls[edpp_nearest].handle != EDPP_HANDLE_FREE) {
        info = debtab[debkeydata[edpp_ptls[edpp_nearest].handle].type];
        info->etime = item->value;
        UpdateTotalPtls(info);
    }
}

/* Opens and attaches the particle-lifetime slider submenu for the nearest emitter's effect type (guess on 16-byte item style contents). */
void cbChangeETimeMenu(EdMenu *menu) {
    EdItemStyle style = { { 1, 2, 3, 4 } }; /* guess: 16-byte local constant at 0x00479678 */
    debinftype *info;

    if (edpp_nearest != -1 && edpp_ptls[edpp_nearest].handle != EDPP_HANDLE_FREE) {
        info = debtab[debkeydata[edpp_ptls[edpp_nearest].handle].type];
        etimemenu = eduiMenuCreate(70, 70, 180, 250, app_fnt, cbCancelChangeETimeMenu, "Particle Life");
        if (etimemenu != NULL) {
            eduiMenuAddItem(etimemenu,
                            eduiItemSliderCreate(0, &style, 0, cbPtlChangeETime,
                                                 0.0f, 10.0f, info->etime, "Particle Life"));
            eduiMenuAttach(menu, etimemenu);
            etimemenu->x = menu->x + 10;
            etimemenu->y = menu->y + 40;
        }
    }
}

/* Applies the jibber X/Y frequency and amplitude slider values to the nearest emitter's effect type. */
void cbPtlApplyJib(EdMenu *menu, EdMenuItem *item) {
    debinftype *info;

    if (edpp_nearest != -1 && edpp_ptls[edpp_nearest].handle != EDPP_HANDLE_FREE) {
        info = debtab[debkeydata[edpp_ptls[edpp_nearest].handle].type];
        if (grad_jib_x_freq_item != NULL) {
            info->jibxfreq = grad_jib_x_freq_item->value;
        }
        if (grad_jib_x_amp_item != NULL) {
            info->jibxamp = grad_jib_x_amp_item->value;
        }
        if (grad_jib_y_freq_item != NULL) {
            info->jibyfreq = grad_jib_y_freq_item->value;
        }
        if (grad_jib_y_amp_item != NULL) {
            info->jibyamp = grad_jib_y_amp_item->value;
        }
        DebUpdateEffect(info);
    }
}

/* Copies size curve slots between width and height, rebuilds the target gradient picker item, and updates the effect. */
void cbPtlCopySize(EdMenu *menu, EdMenuItem *item) {
    debinftype *info;
    EdGradItem *grad;
    float val;
    int i;

    if (edpp_nearest != -1 && edpp_ptls[edpp_nearest].handle != EDPP_HANDLE_FREE) {
        info = debtab[debkeydata[edpp_ptls[edpp_nearest].handle].type];

        for (i = 0; i < 8; i++) {
            if (item->id == 1) {
                info->hslot[i].t = info->wslot[i].t;
                info->hslot[i].h = info->wslot[i].w;
            } else {
                info->wslot[i].t = info->hslot[i].t;
                info->wslot[i].w = info->hslot[i].h;
            }
        }

        if (item->id == 1) {
            grad = grad_size_h_item;
        } else {
            grad = grad_size_w_item;
        }

        while (grad->stages != NULL) {
            eduiGradStageDelete(grad, grad->stages);
        }

        for (i = 0; i < 8; i++) {
            if (item->id == 1) {
                val = (info->hslot[i].h - info->minsize) / (info->maxsize - info->minsize);
                eduiGradStageAddRGB(grad_size_h_item, info->hslot[i].t, val, val, val);
                if (info->hslot[i].t == 1.0f) {
                    break;
                }
            } else {
                val = (info->wslot[i].w - info->minsize) / (info->maxsize - info->minsize);
                eduiGradStageAddRGB(grad_size_w_item, info->wslot[i].t, val, val, val);
                if (info->wslot[i].t == 1.0f) {
                    break;
                }
            }
        }

        DebUpdateEffect(info);
    }
}

/* Applies the width and height size gradient pickers and min/max bounds to the nearest emitter's effect type. */
void cbPtlApplySize(EdMenu *menu, EdMenuItem *item) {
    EdGradPoint keys[8];
    EdSliderItem *slider;
    int count;
    float min_size;
    float max_size;

    if (grad_size_min_item != NULL && grad_size_max_item != NULL &&
        grad_size_h_item != NULL && grad_size_w_item != NULL) {
        count = eduiGradPickRead(grad_size_w_item, keys, 8);
        slider = grad_size_min_item;
        min_size = slider->value;
        slider = grad_size_max_item;
        max_size = slider->value;
        if (count >= 2 && count <= 8 && edpp_nearest != -1 &&
            edpp_ptls[edpp_nearest].handle != EDPP_HANDLE_FREE) {
            debinftype *info = debtab[debkeydata[edpp_ptls[edpp_nearest].handle].type];
            int i;

            for (i = 0; i < count; i++) {
                info->wslot[i].t = keys[i].t;
                info->wslot[i].w = min_size + keys[i].r * (max_size - min_size);
            }
            info->minsize = min_size;
            info->maxsize = max_size;
            DebUpdateEffect(info);
        }

        count = eduiGradPickRead(grad_size_h_item, keys, 8);
        if (count >= 2 && count <= 8 && edpp_nearest != -1 &&
            edpp_ptls[edpp_nearest].handle != EDPP_HANDLE_FREE) {
            debinftype *info = debtab[debkeydata[edpp_ptls[edpp_nearest].handle].type];
            int i;

            for (i = 0; i < count; i++) {
                info->hslot[i].t = keys[i].t;
                info->hslot[i].h = min_size + keys[i].r * (max_size - min_size);
            }
            info->minsize = min_size;
            info->maxsize = max_size;
            DebUpdateEffect(info);
        }
    }
}

/* Applies the rotation gradient picker stops and min/max degree bounds to the nearest emitter's effect type. */
void cbPtlApplyRot(EdMenu *menu, EdMenuItem *item) {
    EdGradPoint keys[8];
    EdSliderItem *slider;
    int count;
    float min_rot;
    float max_rot;

    if (grad_rot_min_item != NULL && grad_rot_max_item != NULL && grad_rot_item != NULL) {
        count = eduiGradPickRead(grad_rot_item, keys, 8);
        slider = grad_rot_min_item;
        min_rot = slider->value;
        slider = grad_rot_max_item;
        max_rot = slider->value;
        if (min_rot == max_rot) {
            max_rot += 0.1f;
        }
        if (count >= 2 && count <= 8 && edpp_nearest != -1 &&
            edpp_ptls[edpp_nearest].handle != EDPP_HANDLE_FREE) {
            debinftype *info = debtab[debkeydata[edpp_ptls[edpp_nearest].handle].type];
            int i;

            for (i = 0; i < count; i++) {
                info->rotslot[i].t = keys[i].t;
                info->rotslot[i].r = (int)((min_rot + keys[i].r * (max_rot - min_rot)) * (65536.0f / 360.0f));
            }
            info->minrot = min_rot;
            info->maxrot = max_rot;
            DebUpdateEffect(info);
        }
    }
}

/* Changes the generator sort mode of the nearest emitter's effect type, converting or clearing variance parameters. */
void cbPtlSelGSort(EdMenu *menu, EdMenuItem *item) {
    debinftype *info;

    eduiMenuDetach(menu);
    edpp_active_menu = NULL;

    if (edpp_nearest != -1 && edpp_ptls[edpp_nearest].handle != EDPP_HANDLE_FREE) {
        info = debtab[debkeydata[edpp_ptls[edpp_nearest].handle].type];
        if (info->gensort != item->id) {
            if (info->gensort == 6 && item->id == 11) {
                info->variable_emit.z *= 0.5f;
                info->variable_start.z *= 0.5f;
            } else if (info->gensort == 11 && item->id == 6) {
                info->variable_emit.z *= 2.0f;
                info->variable_start.z *= 2.0f;
            } else {
                memset(&info->variable_emit, 0, sizeof(NUVEC));
                memset(&info->variable_start, 0, sizeof(NUVEC));
                info->numghosts = 0;
            }

            info->gensort = item->id;
            debkeydata[edpp_ptls[edpp_nearest].handle].genptr = gensorttab[item->id];
        }
    }
}

/* Opens and attaches the effect list selection submenu (guess on 16-byte item style contents). */
void cbEffectListMenu(EdMenu *menu, EdMenuItem *item) {
    EdItemStyle style = { { 1, 2, 3, 4 } }; /* guess: 16-byte local constant at 0x00479678 */

    effectlistmenu = eduiMenuCreate(70, 70, 180, 250, app_fnt, cbCancelEffectListMenu, "Effect List");
    if (effectlistmenu != NULL) {
        eduiMenuAddItem(effectlistmenu,
                        eduiItemCheckCreate(0, &style, edpp_effect_list == 0, 1, cbSelEffectList, "General"));
        eduiMenuAddItem(effectlistmenu,
                        eduiItemCheckCreate(1, &style, edpp_effect_list == 1, 1, cbSelEffectList, "Level"));
        eduiMenuAddItem(effectlistmenu,
                        eduiItemCheckCreate(5, &style, edpp_effect_list == 5, 1, cbSelEffectList, "Char"));
        eduiMenuAttach(menu, effectlistmenu);
        effectlistmenu->x = menu->x + 10;
        effectlistmenu->y = menu->y + 40;
    }
}

/* Opens and attaches the trigger switch type submenu for the nearest emitter (guess on 16-byte item style contents). */
void edptlcbSwitchTypeMenu(EdMenu *menu, EdMenuItem *item) {
    EdItemStyle style = { { 1, 2, 3, 4 } }; /* guess: 16-byte local constant at 0x00479678 */

    edptl_switchtype_menu = eduiMenuCreate(70, 70, 180, 250, app_fnt, edptlcbCancelSwitchTypeMenu, "Switch Type");
    if (edptl_switchtype_menu != NULL) {
        eduiMenuAddItem(edptl_switchtype_menu,
                        eduiItemCheckCreate(0, &style, edpp_ptls[edpp_nearest].trigger_type == 0, 1,
                                            edptlcbSetSwitchType, "None"));
        eduiMenuAddItem(edptl_switchtype_menu,
                        eduiItemCheckCreate(1, &style, edpp_ptls[edpp_nearest].trigger_type == 1, 1,
                                            edptlcbSetSwitchType, "Global Switch"));
        eduiMenuAttach(menu, edptl_switchtype_menu);
        edptl_switchtype_menu->x = menu->x + 10;
        edptl_switchtype_menu->y = menu->y + 40;
    }
}

/* Opens and attaches the trigger switch configuration submenu for the nearest emitter (guess on 16-byte item style contents). */
void edptlcbSwitchMenu(EdMenu *menu, EdMenuItem *item) {
    EdItemStyle style = { { 1, 2, 3, 4 } }; /* guess: 16-byte local constant at 0x00479678 */

    if (edpp_nearest != -1 && edpp_ptls[edpp_nearest].handle != EDPP_HANDLE_FREE) {
        edptl_switch_menu = eduiMenuCreate(70, 70, 180, 250, app_fnt, edptlcbCancelSwitchMenu, "Switch Menu");
        if (edptl_switch_menu != NULL) {
            eduiMenuAddItem(edptl_switch_menu,
                            eduiItemSelCreate(1, &style, 0, 0, edptlcbSwitchTypeMenu, "Switch Type..."));
            eduiMenuAddItem(edptl_switch_menu,
                            eduiItemSliderCreateInt(0, &style, 0, edptlcbSetSwitchId,
                                                    -1, 129, edpp_ptls[edpp_nearest].trigger_id, "Switch ID"));
            eduiMenuAddItem(edptl_switch_menu,
                            eduiItemSliderCreate(0, &style, 0, edptlcbSetSwitchVar,
                                                 0.0f, 20.0f, edpp_ptls[edpp_nearest].trigger_var, "Switch Var"));
            eduiMenuAttach(menu, edptl_switch_menu);
            edptl_switch_menu->x = menu->x + 10;
            edptl_switch_menu->y = menu->y + 40;
        }
    }
}

/* Opens and attaches the draw-order flag submenu for the nearest emitter's effect type. */
void edptlcbDrawflagMenu(EdMenu *menu, EdMenuItem *item) {
    debinftype *info;

    if (edpp_nearest != -1 && edpp_ptls[edpp_nearest].handle != EDPP_HANDLE_FREE) {
        info = debtab[debkeydata[edpp_ptls[edpp_nearest].handle].type];
        edptl_drawflag_menu = eduiMenuCreate(70, 70, 180, 300, app_fnt, edptlcbCancelDrawflagMenu, "Draw Flag");
        if (edptl_drawflag_menu != NULL) {
            eduiMenuAddItem(edptl_drawflag_menu,
                            eduiItemCheckCreate(1, &edblack, info->drawflag == 1, 1,
                                                edptlcbSetDrawflag, "Before Fog"));
            eduiMenuAddItem(edptl_drawflag_menu,
                            eduiItemCheckCreate(0, &edblack, info->drawflag == 0, 1,
                                                edptlcbSetDrawflag, "After Fog"));
            eduiMenuAddItem(edptl_drawflag_menu,
                            eduiItemCheckCreate(3, &edblack, info->drawflag == 3, 1,
                                                edptlcbSetDrawflag, "Super Early"));
            eduiMenuAttach(menu, edptl_drawflag_menu);
            edptl_drawflag_menu->x = menu->x + 10;
            edptl_drawflag_menu->y = menu->y + 40;
        }
    }
}

/* Opens and attaches the render settings submenu with draw flag, group ID, and master test switch controls (guess on 16-byte item style contents). */
void edptlcbGroupMenu(EdMenu *menu, EdMenuItem *item) {
    EdItemStyle style = { { 1, 2, 3, 4 } }; /* guess: 16-byte local constant at 0x00479678 */

    edptl_group_menu = eduiMenuCreate(70, 70, 250, 250, app_fnt, edptlcbCancelGroupMenu, "Render Settings");
    if (edptl_group_menu != NULL) {
        if (edpp_nearest != -1 && edpp_ptls[edpp_nearest].handle != EDPP_HANDLE_FREE) {
            eduiMenuAddItem(edptl_group_menu,
                            eduiItemSelCreate(1, &style, 0, 0, edptlcbDrawflagMenu, "Draw Flag..."));
            eduiMenuAddItem(edptl_group_menu,
                            eduiItemSliderCreateInt(0, &style, 0, edptlcbSetGroup,
                                                    0, 32, edpp_ptls[edpp_nearest].group_id, "Group ID"));
        }
        eduiMenuAddItem(edptl_group_menu,
                        eduiItemSliderCreateInt(0, &style, 0, edptlcbSetMasterGroup,
                                                0, 32, debris_render_group, "Master Test Switch"));
        eduiMenuAttach(menu, edptl_group_menu);
        edptl_group_menu->x = menu->x + 10;
        edptl_group_menu->y = menu->y + 40;
    }
}

/* Starts the particle page identified by item->id. */
void edptlcbStartPage(EdMenu *menu, EdMenuItem *item) {
    edppStartPage(item->id);
}

/* Stops the particle page identified by item->id. */
void edptlcbStopPage(EdMenu *menu, EdMenuItem *item) {
    edppStopPage(item->id);
}

/* Clears the particle page identified by item->id. */
void edptlcbClearPage(EdMenu *menu, EdMenuItem *item) {
    edppClearPage(item->id);
}

/* Opens and attaches the test page submenu to start, stop, or clear pages 1 and 2 (guess on 16-byte item style contents). */
void edptlcbPageMenu(EdMenu *menu, EdMenuItem *item) {
    EdItemStyle style = { { 1, 2, 3, 4 } }; /* guess: 16-byte local constant at 0x00479678 */

    edptl_page_menu = eduiMenuCreate(70, 70, 180, 250, app_fnt, edptlcbCancelPageMenu, "Test Page Menu");
    if (edptl_page_menu != NULL) {
        eduiMenuAddItem(edptl_page_menu,
                        eduiItemSelCreate(1, &style, 0, 0, edptlcbStartPage, "Start Page 1"));
        eduiMenuAddItem(edptl_page_menu,
                        eduiItemSelCreate(2, &style, 0, 0, edptlcbStartPage, "Start Page 2"));
        eduiMenuAddItem(edptl_page_menu,
                        eduiItemSelCreate(1, &style, 0, 0, edptlcbStopPage, "Stop Page 1"));
        eduiMenuAddItem(edptl_page_menu,
                        eduiItemSelCreate(2, &style, 0, 0, edptlcbStopPage, "Stop Page 2"));
        eduiMenuAddItem(edptl_page_menu,
                        eduiItemSelCreate(1, &style, 0, 0, edptlcbClearPage, "Clear Page 1"));
        eduiMenuAddItem(edptl_page_menu,
                        eduiItemSelCreate(2, &style, 0, 0, edptlcbClearPage, "Clear Page 2"));
        eduiMenuAttach(menu, edptl_page_menu);
        edptl_page_menu->x = menu->x + 10;
        edptl_page_menu->y = menu->y + 40;
    }
}

/* Opens and attaches the D-pad control mode submenu (guess on 16-byte item style contents). */
void edptlcbDpadModeMenu(EdMenu *menu, EdMenuItem *item) {
    EdItemStyle style = { { 1, 2, 3, 4 } }; /* guess: 16-byte local constant at 0x00479678 */

    dpadmodemenu = eduiMenuCreate(70, 70, 180, 250, app_fnt, edptlcbCancelDpadModeMenu, "Dpad Mode");
    if (dpadmodemenu != NULL) {
        eduiMenuAddItem(dpadmodemenu,
                        eduiItemCheckCreate(0, &style, edpp_dpad_mode == 0, 1,
                                            edptlcbSetDpadMode, "Emitter Rotate"));
        eduiMenuAddItem(dpadmodemenu,
                        eduiItemCheckCreate(1, &style, edpp_dpad_mode == 1, 1,
                                            edptlcbSetDpadMode, "Gravity Rotate"));
        eduiMenuAddItem(dpadmodemenu,
                        eduiItemCheckCreate(2, &style, edpp_dpad_mode == 2, 1,
                                            edptlcbSetDpadMode, "Offset"));
        eduiMenuAddItem(dpadmodemenu,
                        eduiItemCheckCreate(3, &style, edpp_dpad_mode == 3, 1,
                                            edptlcbSetDpadMode, "Reflections"));
        eduiMenuAttach(menu, dpadmodemenu);
        dpadmodemenu->x = menu->x + 10;
        dpadmodemenu->y = menu->y + 40;
    }
}

/* Clears the item's selected flag and moves the editor camera to the game entry location. */
void edptlcbJumpToGameLocation(EdMenu *menu, EdMenuItem *item) {
    item->flags &= ~1;
    edcamSetPosAng(&entry_position, 0, 0);
}

/* Opens and attaches the particle effect type selection submenu for the active effect list (guess on 16-byte item style contents). */
void cbPtlTypeMenu(EdMenu *menu, EdMenuItem *item) {
    EdItemStyle style = { { 1, 2, 3, 4 } }; /* guess: 16-byte local constant at 0x00479678 */
    int i;
    int checked;

    ptltypemenu = eduiMenuCreate(70, 70, 180, 250, app_fnt, cbPtlCancelTypeMenu, "Particle Type");
    if (ptltypemenu != NULL) {
        eduiMenuAddItem(ptltypemenu,
                        eduiItemSelCreate(1, &style, 0, 0, cbPtlAddEffect, "Add Effect"));
        for (i = 1; i < EDPP_MAX_TYPES; i++) {
            if (debtab[i] != NULL && debtab[i]->listid == edpp_effect_list) {
                if (edpp_create_type == i) {
                    checked = 1;
                } else {
                    checked = 0;
                }
                eduiMenuAddItem(ptltypemenu,
                                eduiItemCheckCreate(i, &style, checked, 1,
                                                    cbPtlSelType, debtab[i]->id));
                if (checked == 1) {
                    ptltypemenu->cur_item = edui_last_item;
                }
            }
        }
        eduiMenuAttach(menu, ptltypemenu);
        ptltypemenu->x = menu->x + 10;
        ptltypemenu->y = menu->y + 40;
    }
}

/* Opens and attaches the particle colour, alpha/distortion gradient, and distortion slider submenu (guess on 16-byte item style contents). */
void cbPtlColMenu(EdMenu *menu, EdMenuItem *item) {
    EdItemStyle style = { { 1, 2, 3, 4 } }; /* guess: 16-byte local constant at 0x00479678 */
    debinftype *info;
    int i;

    if (edpp_nearest != -1 && edpp_ptls[edpp_nearest].handle != EDPP_HANDLE_FREE) {
        info = debtab[debkeydata[edpp_ptls[edpp_nearest].handle].type];
        ptlcolmenu = eduiMenuCreate(70, 70, 250, 250, app_fnt, cbPtlCancelColMenu, "Particle Colour");
        if (ptlcolmenu != NULL) {
            eduiMenuAddItem(ptlcolmenu,
                            eduiItemGradPickCreate(0, &style, cbPtlApplyGrad, "Colour Grad"));
            grad_item = (EdGradItem *)edui_last_item;
            for (i = 0; i < 8; i++) {
                eduiGradStageAddRGB(grad_item, info->colslot[i].t,
                                    info->colslot[i].r / 255.0f,
                                    info->colslot[i].g / 255.0f,
                                    info->colslot[i].b / 255.0f);
                if (info->colslot[i].t == 1.0f) {
                    break;
                }
            }

            if (info->mat == 7) {
                eduiMenuAddItem(ptlcolmenu,
                                eduiItemGreyGradPickCreate(0, &style, cbPtlApplyGrad, "Distortion Grad"));
            } else {
                eduiMenuAddItem(ptlcolmenu,
                                eduiItemGreyGradPickCreate(0, &style, cbPtlApplyGrad, "Alpha Grad"));
            }
            grad_alpha_item = (EdGradItem *)edui_last_item;
            for (i = 0; i < 8; i++) {
                eduiGradStageAddRGB(grad_alpha_item, info->alpslot[i].t,
                                    info->alpslot[i].a / 255.0f,
                                    info->alpslot[i].a / 255.0f,
                                    info->alpslot[i].a / 255.0f);
                if (info->alpslot[i].t == 1.0f) {
                    break;
                }
            }

            if (info->mat == 7) {
                eduiMenuAddItem(ptlcolmenu,
                                eduiItemSliderCreate(0, &style, 0, edptlcbChangeDistortX,
                                                     0.0f, 1.0f, info->distortx, "X-axis Distortion"));
                eduiMenuAddItem(ptlcolmenu,
                                eduiItemSliderCreate(0, &style, 0, edptlcbChangeDistortY,
                                                     0.0f, 1.0f, info->distorty, "Y-axis Distortion"));
            }

            eduiMenuAttach(menu, ptlcolmenu);
            ptlcolmenu->x = menu->x + 10;
            ptlcolmenu->y = menu->y + 40;
        }
    }
}

/* Opens and attaches the particle jibber frequency and amplitude slider submenu (guess on 16-byte item style contents). */
void cbPtlJibMenu(EdMenu *menu, EdMenuItem *item) {
    EdItemStyle style = { { 1, 2, 3, 4 } }; /* guess: 16-byte local constant at 0x00479678 */
    debinftype *info;

    if (edpp_nearest != -1 && edpp_ptls[edpp_nearest].handle != EDPP_HANDLE_FREE) {
        info = debtab[debkeydata[edpp_ptls[edpp_nearest].handle].type];
        ptljibmenu = eduiMenuCreate(70, 70, 180, 300, app_fnt, cbPtlCancelJibMenu, "Particle Jibber");
        if (ptljibmenu != NULL) {
            eduiMenuAddItem(ptljibmenu,
                            eduiItemSliderCreate(0, &style, 0, cbPtlApplyJib,
                                                 0.0f, 32.0f, info->jibxfreq, "Jibber X Freq"));
            grad_jib_x_freq_item = (EdSliderItem *)edui_last_item;
            eduiMenuAddItem(ptljibmenu,
                            eduiItemSliderCreate(0, &style, 0, cbPtlApplyJib,
                                                 0.0f, 1000.0f, info->jibxamp, "Jibber X Amp"));
            grad_jib_x_amp_item = (EdSliderItem *)edui_last_item;
            eduiMenuAddItem(ptljibmenu,
                            eduiItemSliderCreate(0, &style, 0, cbPtlApplyJib,
                                                 0.0f, 32.0f, info->jibyfreq, "Jibber Y Freq"));
            grad_jib_y_freq_item = (EdSliderItem *)edui_last_item;
            eduiMenuAddItem(ptljibmenu,
                            eduiItemSliderCreate(0, &style, 0, cbPtlApplyJib,
                                                 0.0f, 1000.0f, info->jibyamp, "Jibber Y Amp"));
            grad_jib_y_amp_item = (EdSliderItem *)edui_last_item;
            eduiMenuAttach(menu, ptljibmenu);
            ptljibmenu->x = menu->x + 10;
            ptljibmenu->y = menu->y + 40;
        }
    }
}

/* Opens and attaches the particle reflection plane offset and bounce factor slider submenu (guess on 16-byte item style contents). */
void edptlcbBounceMenu(EdMenu *menu, EdMenuItem *item) {
    EdItemStyle style = { { 1, 2, 3, 4 } }; /* guess: 16-byte local constant at 0x00479678 */
    debkeydatatype *keydata;

    if (edpp_nearest != -1 && edpp_ptls[edpp_nearest].handle != EDPP_HANDLE_FREE) {
        keydata = &debkeydata[edpp_ptls[edpp_nearest].handle];
        edptl_bounce_menu = eduiMenuCreate(70, 70, 200, 300, app_fnt, edptlcbCancelBounceMenu, "Particle Bounce");
        if (edptl_bounce_menu != NULL) {
            eduiMenuAddItem(edptl_bounce_menu,
                            eduiItemSliderCreate(0, &style, 0, edptlcbApplyBounceOffset,
                                                 superscale * -2.0f, superscale * 4.0f,
                                                 keydata->refoff, "Plane Offset"));
            eduiMenuAddItem(edptl_bounce_menu,
                            eduiItemSliderCreate(0, &style, 0, edptlcbApplyBounceFactor,
                                                 0.0f, 2.0f, keydata->refbounce, "Bounce Factor"));
            eduiMenuAttach(menu, edptl_bounce_menu);
            edptl_bounce_menu->x = menu->x + 10;
            edptl_bounce_menu->y = menu->y + 40;
        }
    }
}

/* Opens and attaches the particle ghost count and separation slider submenu (guess on 16-byte item style contents). */
void edptlcbGhostMenu(EdMenu *menu, EdMenuItem *item) {
    EdItemStyle style = { { 1, 2, 3, 4 } }; /* guess: 16-byte local constant at 0x00479678 */
    debinftype *info;

    if (edpp_nearest != -1 && edpp_ptls[edpp_nearest].handle != EDPP_HANDLE_FREE) {
        info = debtab[debkeydata[edpp_ptls[edpp_nearest].handle].type];
        edptl_ghost_menu = eduiMenuCreate(70, 70, 200, 300, app_fnt, edptlcbCancelGhostMenu, "Particle Ghosts");
        if (edptl_ghost_menu != NULL) {
            eduiMenuAddItem(edptl_ghost_menu,
                            eduiItemSliderCreateInt(0, &style, 0, edptlcbApplyNumGhosts,
                                                    0, 10, info->numghosts, "Number of Ghosts"));
            eduiMenuAddItem(edptl_ghost_menu,
                            eduiItemSliderCreate(0, &style, 0, edptlcbApplyGhostTime,
                                                 0.0f, 1.0f, info->ghosttime, "Ghost Separation"));
            eduiMenuAttach(menu, edptl_ghost_menu);
            edptl_ghost_menu->x = menu->x + 10;
            edptl_ghost_menu->y = menu->y + 40;
        }
    }
}

/* Resets the nearest emitter's collision sphere envelope from its width slots and detaches/notifies the menu. */
void cbPtlDefaultCollEnv(EdMenu *menu) {
    EdMenu *detached = NULL;
    debinftype *info;
    int i;

    if (edpp_nearest != -1 && edpp_ptls[edpp_nearest].handle != EDPP_HANDLE_FREE) {
        info = debtab[debkeydata[edpp_ptls[edpp_nearest].handle].type];
        for (i = 0; i < 8; i++) {
            info->sphereslot[i].t = info->wslot[i].t;
            info->sphereslot[i].r = info->wslot[i].w / 10000.0f;
        }
    }

    if (menu->attached != NULL) {
        detached = menu->attached;
        eduiMenuDetach(menu);
    }

    if (menu->cancel_cb != NULL) {
        menu->cancel_cb(menu, detached);
    }
}

/* Applies the collision sphere envelope gradient picker stops to the nearest emitter's effect type. */
void cbPtlApplyCollEnv(EdMenu *menu, EdMenuItem *item) {
    EdGradPoint keys[8];
    int count;

    if (coll_env_item != NULL) {
        count = eduiGradPickRead(coll_env_item, keys, 8);
        if (count >= 2 && count <= 8 && edpp_nearest != -1 &&
            edpp_ptls[edpp_nearest].handle != EDPP_HANDLE_FREE) {
            debinftype *info = debtab[debkeydata[edpp_ptls[edpp_nearest].handle].type];
            float min_r = info->minsize / 10000.0f;
            float max_r = info->maxsize / 10000.0f;
            int i;

            for (i = 0; i < count; i++) {
                info->sphereslot[i].t = keys[i].t;
                info->sphereslot[i].r = min_r + keys[i].r * (max_r - min_r);
            }
        }
    }
}

/* Opens and attaches the sound ID selection submenu for the sound slot identified by item->id (guess on 16-byte item style contents). */
void edptlcbSoundIDMenu(EdMenu *menu, EdMenuItem *item) {
    EdItemStyle style = { { 1, 2, 3, 4 } }; /* guess: 16-byte local constant at 0x00479678 */
    debinftype *info;
    int i;
    int checked;

    info = debtab[debkeydata[edpp_ptls[edpp_nearest].handle].type];
    edptl_soundid_menu = eduiMenuCreate(70, 70, 180, 250, app_fnt, edptlcbCancelSoundIDMenu, "Sound ID");
    if (edptl_soundid_menu != NULL) {
        eduiMenuAddItem(edptl_soundid_menu,
                        eduiItemCheckCreate((item->id << 16) + 9999, &style,
                                            info->sounds[item->id].id == -1, 0,
                                            edptlcbSetSoundID, "NONE"));
        for (i = 0; i < edSfxAllCount; i++) {
            if (info->sounds[item->id].id == i) {
                checked = 1;
            } else {
                checked = 0;
            }
            eduiMenuAddItem(edptl_soundid_menu,
                            eduiItemCheckCreate((item->id << 16) + i, &style, checked, 1,
                                                edptlcbSetSoundID, edbitsGetSoundName(i)));
            if (checked == 1) {
                edptl_soundid_menu->cur_item = edui_last_item;
            }
        }
        eduiMenuAttach(menu, edptl_soundid_menu);
        edptl_soundid_menu->x = menu->x + 10;
        edptl_soundid_menu->y = menu->y + 40;
    }
}

/* Opens and attaches the sound trigger mode submenu for the sound slot identified by item->id (guess on 16-byte item style contents). */
void edptlcbSoundControlMenu(EdMenu *menu, EdMenuItem *item) {
    EdItemStyle style = { { 1, 2, 3, 4 } }; /* guess: 16-byte local constant at 0x00479678 */
    debinftype *info;

    info = debtab[debkeydata[edpp_ptls[edpp_nearest].handle].type];
    edptl_soundcontrol_menu = eduiMenuCreate(70, 70, 180, 250, app_fnt, edptlcbCancelSoundControlMenu, "Sound Control");
    if (edptl_soundcontrol_menu != NULL) {
        eduiMenuAddItem(edptl_soundcontrol_menu,
                        eduiItemCheckCreate((item->id << 16) + DEBRIS_SOUND_OFF, &style,
                                            info->sounds[item->id].type == DEBRIS_SOUND_OFF, 1,
                                            edptlcbSetSoundControl, "Off"));
        if ((edui_last_item->flags & 1) != 0) {
            edptl_soundcontrol_menu->cur_item = edui_last_item;
        }

        eduiMenuAddItem(edptl_soundcontrol_menu,
                        eduiItemCheckCreate((item->id << 16) + DEBRIS_SOUND_ONEDGE, &style,
                                            info->sounds[item->id].type == DEBRIS_SOUND_ONEDGE, 1,
                                            edptlcbSetSoundControl, "On Edge"));
        if ((edui_last_item->flags & 1) != 0) {
            edptl_soundcontrol_menu->cur_item = edui_last_item;
        }

        eduiMenuAddItem(edptl_soundcontrol_menu,
                        eduiItemCheckCreate((item->id << 16) + DEBRIS_SOUND_OFFEDGE, &style,
                                            info->sounds[item->id].type == DEBRIS_SOUND_OFFEDGE, 1,
                                            edptlcbSetSoundControl, "Off Edge"));
        if ((edui_last_item->flags & 1) != 0) {
            edptl_soundcontrol_menu->cur_item = edui_last_item;
        }

        eduiMenuAddItem(edptl_soundcontrol_menu,
                        eduiItemCheckCreate((item->id << 16) + DEBRIS_SOUND_PERPART, &style,
                                            info->sounds[item->id].type == DEBRIS_SOUND_PERPART, 1,
                                            edptlcbSetSoundControl, "Per Particle"));
        if ((edui_last_item->flags & 1) != 0) {
            edptl_soundcontrol_menu->cur_item = edui_last_item;
        }

        eduiMenuAddItem(edptl_soundcontrol_menu,
                        eduiItemCheckCreate((item->id << 16) + DEBRIS_SOUND_REGULAR, &style,
                                            info->sounds[item->id].type == DEBRIS_SOUND_REGULAR, 1,
                                            edptlcbSetSoundControl, "Regular"));
        if ((edui_last_item->flags & 1) != 0) {
            edptl_soundcontrol_menu->cur_item = edui_last_item;
        }

        eduiMenuAttach(menu, edptl_soundcontrol_menu);
        edptl_soundcontrol_menu->x = menu->x + 10;
        edptl_soundcontrol_menu->y = menu->y + 40;
    }
}

/* Opens and attaches the per-sound configuration submenu for the sound slot identified by item->id (guess on 16-byte item colour constant). */
void edptlcbSoundXMenu(EdMenu *menu, EdMenuItem *item) {
    NUCOLOUR4 col = { 0.0f, 0.0f, 0.0f, 1.0f }; /* guess: 16-byte local constant at 0x00479678 */
    char title[16];
    debinftype *info;

    if (edpp_nearest != -1 && edpp_ptls[edpp_nearest].handle != EDPP_HANDLE_FREE) {
        info = debtab[debkeydata[edpp_ptls[edpp_nearest].handle].type];
        sprintf(title, "Sound %d Menu", item->id + 1);
        edptl_soundx_menu = eduiMenuCreate(70, 70, 250, 300, app_fnt, edptlcbCancelSoundXMenu, title);
        if (edptl_soundx_menu != NULL) {
            eduiMenuAddItem(edptl_soundx_menu,
                            eduiItemSelCreate(item->id, &col, 0, 0, edptlcbSoundIDMenu, "Sound ID..."));
            eduiMenuAddItem(edptl_soundx_menu,
                            eduiItemSelCreate(item->id, &col, 0, 0, edptlcbSoundControlMenu, "Sound Control..."));
            eduiMenuAddItem(edptl_soundx_menu,
                            eduiItemSliderCreateInt(item->id, &col, 0, edptlcbChangeSoundDelay,
                                                    0, 50, info->sounds[item->id].delay, "Sound Delay"));
            eduiMenuAttach(menu, edptl_soundx_menu);
            edptl_soundx_menu->x = menu->x + 10;
            edptl_soundx_menu->y = menu->y + 40;
        }
    }
}

/* Opens and attaches the attached-sounds submenu with a quick sound ID slider for slot 0 (guess on 16-byte item colour constant). */
void edptlcbSoundsMenu(EdMenu *menu, EdMenuItem *item) {
    NUCOLOUR4 col = { 0.0f, 0.0f, 0.0f, 1.0f }; /* guess: 16-byte local constant at 0x00479678 */
    debinftype *info;

    if (edpp_nearest != -1 && edpp_ptls[edpp_nearest].handle != EDPP_HANDLE_FREE) {
        info = debtab[debkeydata[edpp_ptls[edpp_nearest].handle].type];
        edptl_sounds_menu = eduiMenuCreate(70, 70, 250, 300, app_fnt, edptlcbCancelSoundsMenu, "Attached Sounds");
        if (edptl_sounds_menu != NULL) {
            eduiMenuAddItem(edptl_sounds_menu,
                            eduiItemSliderCreateInt(0, &col, 0, edptlcbQuickSetSoundID,
                                                    -1, 51, info->sounds[0].id, "Sound ID"));
            eduiMenuAttach(menu, edptl_sounds_menu);
            edptl_sounds_menu->x = menu->x + 10;
            edptl_sounds_menu->y = menu->y + 40;
        }
    }
}

/* Opens and attaches the collision spheres submenu with envelope gradient, sphere count, and reset button (guess on 16-byte item colour constant). */
void cbPtlCollMenu(EdMenu *menu, EdMenuItem *item) {
    NUCOLOUR4 col = { 0.0f, 0.0f, 0.0f, 1.0f }; /* guess: 16-byte local constant at 0x00479678 */
    debinftype *info;
    float val;
    int i;

    if (edpp_nearest != -1 && edpp_ptls[edpp_nearest].handle != EDPP_HANDLE_FREE) {
        info = debtab[debkeydata[edpp_ptls[edpp_nearest].handle].type];
        collmenu = eduiMenuCreate(70, 70, 180, 300, app_fnt, cbPtlCancelCollMenu, "Collision Spheres");
        if (collmenu != NULL) {
            eduiMenuAddItem(collmenu,
                            eduiItemGreyGradPickCreate(0, &col, cbPtlApplyCollEnv, "Collision Envelope"));
            coll_env_item = (EdGradItem *)edui_last_item;
            for (i = 0; i < 8; i++) {
                if (info->minsize == info->maxsize) {
                    val = 1.0f;
                } else {
                    val = (info->sphereslot[i].r - (info->minsize / 10000.0f)) /
                          ((info->maxsize - info->minsize) / 10000.0f);
                }
                eduiGradStageAddRGB(coll_env_item, info->sphereslot[i].t, val, val, val);
                if (info->sphereslot[i].t == 1.0f) {
                    break;
                }
            }

            eduiMenuAddItem(collmenu,
                            eduiItemSliderCreateInt(0, &col, 0, cbChangeNumCollSpheres,
                                                    0, 8, info->numspheres, "Num Spheres"));
            eduiMenuAddItem(collmenu,
                            eduiItemSelCreate(1, &col, 0, 0, cbPtlDefaultCollEnv, "Default Envelope"));
            eduiMenuAttach(menu, collmenu);
            collmenu->x = menu->x + 10;
            collmenu->y = menu->y + 40;
        }
    }
}

/* Opens and attaches the particle size submenu with width/height envelopes, min/max sliders, and copy actions (guess on 16-byte item colour constant). */
void cbPtlSizeMenu(EdMenu *menu, EdMenuItem *item) {
    NUCOLOUR4 col = { 0.0f, 0.0f, 0.0f, 1.0f }; /* guess: 16-byte local constant at 0x00479678 */
    debinftype *info;
    float val;
    int i;

    if (edpp_nearest != -1 && edpp_ptls[edpp_nearest].handle != EDPP_HANDLE_FREE) {
        info = debtab[debkeydata[edpp_ptls[edpp_nearest].handle].type];
        ptlsizemenu = eduiMenuCreate(70, 70, 220, 300, app_fnt, cbPtlCancelSizeMenu, "Particle Size");
        if (ptlsizemenu != NULL) {
            eduiMenuAddItem(ptlsizemenu,
                            eduiItemGreyGradPickCreate(0, &col, cbPtlApplySize, "Width Envelope"));
            grad_size_w_item = (EdGradItem *)edui_last_item;
            for (i = 0; i < 8; i++) {
                if (info->minsize == info->maxsize) {
                    val = 1.0f;
                } else {
                    val = (info->wslot[i].w - info->minsize) / (info->maxsize - info->minsize);
                }
                eduiGradStageAddRGB(grad_size_w_item, info->wslot[i].t, val, val, val);
                if (info->wslot[i].t == 1.0f) {
                    break;
                }
            }

            eduiMenuAddItem(ptlsizemenu,
                            eduiItemGreyGradPickCreate(0, &col, cbPtlApplySize, "Height Envelope"));
            grad_size_h_item = (EdGradItem *)edui_last_item;
            for (i = 0; i < 8; i++) {
                if (info->minsize == info->maxsize) {
                    val = 1.0f;
                } else {
                    val = (info->hslot[i].h - info->minsize) / (info->maxsize - info->minsize);
                }
                eduiGradStageAddRGB(grad_size_h_item, info->hslot[i].t, val, val, val);
                if (info->hslot[i].t == 1.0f) {
                    break;
                }
            }

            eduiMenuAddItem(ptlsizemenu,
                            eduiItemSliderCreate(0, &col, 0, cbPtlApplySize,
                                                 0.0f, superscale * 5000.0f, info->minsize, "Min Size"));
            grad_size_min_item = (EdSliderItem *)edui_last_item;
            eduiItemSliderSetFmt(edui_last_item, "(%1.01f)");
            eduiItemSliderSetGranularity(edui_last_item, 0.1f);

            eduiMenuAddItem(ptlsizemenu,
                            eduiItemSliderCreate(0, &col, 0, cbPtlApplySize,
                                                 0.0f, superscale * 5000.0f, info->maxsize, "Max Size"));
            grad_size_max_item = (EdSliderItem *)edui_last_item;
            eduiItemSliderSetFmt(edui_last_item, "(%1.01f)");
            eduiItemSliderSetGranularity(edui_last_item, 0.1f);

            eduiMenuAddItem(ptlsizemenu,
                            eduiItemSelCreate(1, &col, 0, 0, cbPtlCopySize, "Copy Width to Height"));
            eduiMenuAddItem(ptlsizemenu,
                            eduiItemSelCreate(2, &col, 0, 0, cbPtlCopySize, "Copy Height to Width"));

            eduiMenuAttach(menu, ptlsizemenu);
            ptlsizemenu->x = menu->x + 10;
            ptlsizemenu->y = menu->y + 40;
        }
    }
}

/* Opens and attaches the particle rotation submenu with rotation envelope and min/max degree sliders (guess on 16-byte item colour constant). */
void cbPtlRotMenu(EdMenu *menu, EdMenuItem *item) {
    NUCOLOUR4 col = { 0.0f, 0.0f, 0.0f, 1.0f }; /* guess: 16-byte local constant at 0x00479678 */
    debinftype *info;
    float val;
    int i;

    if (edpp_nearest != -1 && edpp_ptls[edpp_nearest].handle != EDPP_HANDLE_FREE) {
        info = debtab[debkeydata[edpp_ptls[edpp_nearest].handle].type];
        ptlrotmenu = eduiMenuCreate(70, 70, 180, 300, app_fnt, cbPtlCancelRotMenu, "Particle Rotation");
        if (ptlrotmenu != NULL) {
            eduiMenuAddItem(ptlrotmenu,
                            eduiItemGreyGradPickCreate(0, &col, cbPtlApplyRot, "Rotation Envelope"));
            grad_rot_item = (EdGradItem *)edui_last_item;
            for (i = 0; i < 8; i++) {
                if (info->minrot == info->maxrot) {
                    val = 1.0f;
                } else {
                    val = (info->rotslot[i].r * (360.0f / 65536.0f) - info->minrot) /
                          (info->maxrot - info->minrot);
                }
                eduiGradStageAddRGB(grad_rot_item, info->rotslot[i].t, val, val, val);
                if (info->rotslot[i].t == 1.0f) {
                    break;
                }
            }

            eduiMenuAddItem(ptlrotmenu,
                            eduiItemSliderCreate(0, &col, 0, cbPtlApplyRot,
                                                 -720.0f, 1440.0f, info->minrot, "Min Rotation"));
            grad_rot_min_item = (EdSliderItem *)edui_last_item;
            eduiItemSliderSetFmt(edui_last_item, "(%1.01f)");
            eduiItemSliderSetGranularity(edui_last_item, 0.1f);

            eduiMenuAddItem(ptlrotmenu,
                            eduiItemSliderCreate(0, &col, 0, cbPtlApplyRot,
                                                 -720.0f, 1440.0f, info->maxrot, "Max Rotation"));
            grad_rot_max_item = (EdSliderItem *)edui_last_item;
            eduiItemSliderSetFmt(edui_last_item, "(%1.01f)");
            eduiItemSliderSetGranularity(edui_last_item, 0.1f);

            eduiMenuAttach(menu, ptlrotmenu);
            ptlrotmenu->x = menu->x + 10;
            ptlrotmenu->y = menu->y + 40;
        }
    }
}

/* Opens and attaches the cutoff, cuton, and draw-cutoff radii slider submenu (guess on 16-byte item colour constant). */
void cbPtlCutOffMenu(EdMenu *menu, EdMenuItem *item) {
    NUCOLOUR4 col = { 0.0f, 0.0f, 0.0f, 1.0f }; /* guess: 16-byte local constant at 0x00479678 */
    debinftype *info;

    if (edpp_nearest != -1 && edpp_ptls[edpp_nearest].handle != EDPP_HANDLE_FREE) {
        info = debtab[debkeydata[edpp_ptls[edpp_nearest].handle].type];
        ptlcutoffmenu = eduiMenuCreate(70, 70, 220, 300, app_fnt, cbPtlCancelCutOffMenu, "CutOff/On Radii");
        if (ptlcutoffmenu != NULL) {
            eduiMenuAddItem(ptlcutoffmenu,
                            eduiItemSliderCreate(0, &col, 0, cbPtlChangeCutOff,
                                                 0.0f, superscale * 25.0f, info->cutoff, "CutOff Rad"));
            eduiMenuAddItem(ptlcutoffmenu,
                            eduiItemSliderCreate(0, &col, 0, cbPtlChangeCutOn,
                                                 0.0f, superscale * 25.0f, info->cuton, "CutOn Rad"));
            eduiMenuAddItem(ptlcutoffmenu,
                            eduiItemSliderCreate(0, &col, 0, cbPtlChangeDrawCutOff,
                                                 0.0f, superscale * 25.0f, info->drawcutoff, "DrawCutOff Rad"));
            eduiMenuAttach(menu, ptlcutoffmenu);
            ptlcutoffmenu->x = menu->x + 10;
            ptlcutoffmenu->y = menu->y + 40;
        }
    }
}

/* Opens and attaches the emitter variation slider submenu tailored to the nearest emitter's generator sort mode (guess on 16-byte item style contents). */
void cbPtlVarEmitMenu(EdMenu *menu, EdMenuItem *item) {
    EdItemStyle style = { { 1, 2, 3, 4 } }; /* guess: 16-byte local constant at 0x00479678 */
    debinftype *info;

    if (edpp_nearest != -1 && edpp_ptls[edpp_nearest].handle != EDPP_HANDLE_FREE) {
        info = debtab[debkeydata[edpp_ptls[edpp_nearest].handle].type];
        ptlvaremitmenu = eduiMenuCreate(70, 70, 180, 300, app_fnt, cbPtlCancelVarEmitMenu, "Emitter Variation");
        if (ptlvaremitmenu != NULL) {
            if (info->gensort == 0 || info->gensort == 8 || info->gensort == 9 || info->gensort == 10) {
                eduiMenuAddItem(ptlvaremitmenu,
                                eduiItemSliderCreate(0, &style, 0, cbPtlChangeX,
                                                     0.0f, superscale * 5.0f, info->variable_emit.x, "Rand Emit X"));
                eduiMenuAddItem(ptlvaremitmenu,
                                eduiItemSliderCreate(0, &style, 0, cbPtlChangeY,
                                                     0.0f, superscale * 5.0f, info->variable_emit.y, "Rand Emit Y"));
                eduiMenuAddItem(ptlvaremitmenu,
                                eduiItemSliderCreate(0, &style, 0, cbPtlChangeZ,
                                                     0.0f, superscale * 5.0f, info->variable_emit.z, "Rand Emit Z"));
            } else if (info->gensort == 6) {
                eduiMenuAddItem(ptlvaremitmenu,
                                eduiItemSliderCreate(0, &style, 0, cbPtlChangeX,
                                                     0.0f, superscale * 5.0f, info->variable_emit.x, "Rand Mag X"));
                eduiMenuAddItem(ptlvaremitmenu,
                                eduiItemSliderCreate(0, &style, 0, cbPtlChangeY,
                                                     0.0f, 180.0f, info->variable_emit.y * (360.0f / 65536.0f),
                                                     "Rand Rot Y"));
                eduiItemSliderSetFmt(edui_last_item, "(%1.01f)");
                eduiItemSliderSetGranularity(edui_last_item, 0.1f);
                eduiMenuAddItem(ptlvaremitmenu,
                                eduiItemSliderCreate(0, &style, 0, cbPtlChangeZ,
                                                     0.0f, 180.0f, info->variable_emit.z * (360.0f / 65536.0f),
                                                     "Rand Rot Z"));
                eduiItemSliderSetFmt(edui_last_item, "(%1.01f)");
                eduiItemSliderSetGranularity(edui_last_item, 0.1f);
            } else if (info->gensort == 7) {
                eduiMenuAddItem(ptlvaremitmenu,
                                eduiItemSliderCreate(0, &style, 0, cbPtlChangeX,
                                                     0.0f, superscale * 5.0f, info->variable_emit.x, "Rand Mag"));
                eduiMenuAddItem(ptlvaremitmenu,
                                eduiItemSliderCreate(0, &style, 0, cbPtlChangeY,
                                                     -90.0f, 180.0f, info->variable_emit.y * (360.0f / 65536.0f),
                                                     "Step Rot Y"));
                eduiItemSliderSetFmt(edui_last_item, "(%1.01f)");
                eduiItemSliderSetGranularity(edui_last_item, 0.1f);
                eduiMenuAddItem(ptlvaremitmenu,
                                eduiItemSliderCreate(0, &style, 0, cbPtlChangeZ,
                                                     -90.0f, 180.0f, info->variable_emit.z * (360.0f / 65536.0f),
                                                     "Step Rot Z"));
                eduiItemSliderSetFmt(edui_last_item, "(%1.01f)");
                eduiItemSliderSetGranularity(edui_last_item, 0.1f);
            } else if (info->gensort == 11) {
                eduiMenuAddItem(ptlvaremitmenu,
                                eduiItemSliderCreate(0, &style, 0, cbPtlChangeX,
                                                     0.0f, superscale * 5.0f, info->variable_emit.x, "Rand Mag X"));
                eduiMenuAddItem(ptlvaremitmenu,
                                eduiItemSliderCreate(0, &style, 0, cbPtlChangeY,
                                                     0.0f, 180.0f, info->variable_emit.y * (360.0f / 65536.0f),
                                                     "Rand Rot Y"));
                eduiItemSliderSetFmt(edui_last_item, "(%1.01f)");
                eduiItemSliderSetGranularity(edui_last_item, 0.1f);
                eduiMenuAddItem(ptlvaremitmenu,
                                eduiItemSliderCreate(0, &style, 0, cbPtlChangeZ,
                                                     0.0f, 90.0f, info->variable_emit.z * (360.0f / 65536.0f),
                                                     "Rand Rot Z"));
                eduiItemSliderSetFmt(edui_last_item, "(%1.01f)");
                eduiItemSliderSetGranularity(edui_last_item, 0.1f);
            }

            eduiMenuAttach(menu, ptlvaremitmenu);
            ptlvaremitmenu->x = menu->x + 10;
            ptlvaremitmenu->y = menu->y + 40;
        }
    }
}

/* Opens and attaches the random start or base emit vector slider submenu based on the nearest emitter's generator sort mode (guess on 16-byte item style contents). */
void cbPtlVarStartMenu(EdMenu *menu, EdMenuItem *item) {
    EdItemStyle style = { { 1, 2, 3, 4 } }; /* guess: 16-byte local constant at 0x00479678 */
    debinftype *info;

    if (edpp_nearest != -1 && edpp_ptls[edpp_nearest].handle != EDPP_HANDLE_FREE) {
        info = debtab[debkeydata[edpp_ptls[edpp_nearest].handle].type];
        if (info->gensort == 0 || info->gensort == 8 || info->gensort == 9 || info->gensort == 10) {
            ptlvarstartmenu = eduiMenuCreate(70, 70, 180, 300, app_fnt, cbPtlCancelVarStartMenu, "Random Start");
        } else if (info->gensort == 6 || info->gensort == 7 || info->gensort == 11) {
            ptlvarstartmenu = eduiMenuCreate(70, 70, 180, 300, app_fnt, cbPtlCancelVarStartMenu, "Base Emit Vector");
        }

        if (ptlvarstartmenu != NULL) {
            if (info->gensort == 0 || info->gensort == 8 || info->gensort == 9 || info->gensort == 10) {
                eduiMenuAddItem(ptlvarstartmenu,
                                eduiItemSliderCreate(0, &style, 0, cbPtlChangeX,
                                                     0.0f, superscale * 5.0f, info->variable_start.x, "Rand Start X"));
                eduiMenuAddItem(ptlvarstartmenu,
                                eduiItemSliderCreate(0, &style, 0, cbPtlChangeY,
                                                     0.0f, superscale * 5.0f, info->variable_start.y, "Rand Start Y"));
                eduiMenuAddItem(ptlvarstartmenu,
                                eduiItemSliderCreate(0, &style, 0, cbPtlChangeZ,
                                                     0.0f, superscale * 5.0f, info->variable_start.z, "Rand Start Z"));
            } else if (info->gensort == 6 || info->gensort == 7) {
                eduiMenuAddItem(ptlvarstartmenu,
                                eduiItemSliderCreate(0, &style, 0, cbPtlChangeX,
                                                     0.0f, superscale * 5.0f, info->variable_start.x, "Base Mag"));
                eduiMenuAddItem(ptlvarstartmenu,
                                eduiItemSliderCreate(0, &style, 0, cbPtlChangeY,
                                                     -180.0f, 360.0f, info->variable_start.y * (360.0f / 65536.0f),
                                                     "Base Rot Y"));
                eduiItemSliderSetFmt(edui_last_item, "(%1.01f)");
                eduiItemSliderSetGranularity(edui_last_item, 0.1f);
                eduiMenuAddItem(ptlvarstartmenu,
                                eduiItemSliderCreate(0, &style, 0, cbPtlChangeZ,
                                                     -180.0f, 180.0f, info->variable_start.z * (360.0f / 65536.0f),
                                                     "Base Rot Z"));
                eduiItemSliderSetFmt(edui_last_item, "(%1.01f)");
                eduiItemSliderSetGranularity(edui_last_item, 0.1f);
            } else if (info->gensort == 11) {
                eduiMenuAddItem(ptlvarstartmenu,
                                eduiItemSliderCreate(0, &style, 0, cbPtlChangeX,
                                                     0.0f, superscale * 5.0f, info->variable_start.x, "Base Mag"));
                eduiMenuAddItem(ptlvarstartmenu,
                                eduiItemSliderCreate(0, &style, 0, cbPtlChangeY,
                                                     -180.0f, 360.0f, info->variable_start.y * (360.0f / 65536.0f),
                                                     "Base Rot Y"));
                eduiItemSliderSetFmt(edui_last_item, "(%1.01f)");
                eduiItemSliderSetGranularity(edui_last_item, 0.1f);
                eduiMenuAddItem(ptlvarstartmenu,
                                eduiItemSliderCreate(0, &style, 0, cbPtlChangeZ,
                                                     -90.0f, 180.0f, info->variable_start.z * (360.0f / 65536.0f),
                                                     "Base Rot Z"));
                eduiItemSliderSetFmt(edui_last_item, "(%1.01f)");
                eduiItemSliderSetGranularity(edui_last_item, 0.1f);
            }

            eduiMenuAttach(menu, ptlvarstartmenu);
            ptlvarstartmenu->x = menu->x + 10;
            ptlvarstartmenu->y = menu->y + 40;
        }
    }
}

/* Scales size, velocity, gravity, variance, and jibber amplitudes of the nearest emitter's effect type by edpp_scale_factor and closes the menu. */
void edptlcbApplyScaleFactor(EdMenu *menu) {
    EdMenu *detached = NULL;
    debinftype *info;
    int i;

    if (edpp_nearest != -1 && edpp_ptls[edpp_nearest].handle != EDPP_HANDLE_FREE) {
        info = debtab[debkeydata[edpp_ptls[edpp_nearest].handle].type];
        for (i = 0; i < 8; i++) {
            info->wslot[i].w *= edpp_scale_factor;
            info->hslot[i].h *= edpp_scale_factor;
        }

        info->minsize *= edpp_scale_factor;
        info->maxsize *= edpp_scale_factor;
        info->emitmag *= edpp_scale_factor;
        info->grav *= edpp_scale_factor;

        if (info->gensort == 0 || info->gensort == 8 || info->gensort == 9 || info->gensort == 10) {
            info->variable_start.x *= edpp_scale_factor;
            info->variable_start.y *= edpp_scale_factor;
            info->variable_start.z *= edpp_scale_factor;
            info->variable_emit.x *= edpp_scale_factor;
            info->variable_emit.y *= edpp_scale_factor;
            info->variable_emit.z *= edpp_scale_factor;
        } else if (info->gensort == 6 || info->gensort == 7 || info->gensort == 11) {
            info->variable_start.x *= edpp_scale_factor;
            info->variable_emit.x *= edpp_scale_factor;
        }

        info->jibxamp *= edpp_scale_factor;
        info->jibyamp *= edpp_scale_factor;
        DebUpdateEffect(info);
    }

    if (menu->attached != NULL) {
        detached = menu->attached;
        eduiMenuDetach(menu);
    }

    if (menu->cancel_cb != NULL) {
        menu->cancel_cb(menu, detached);
    }
}

/* Opens and attaches the scale-effect submenu with a scale factor slider and apply action for the nearest emitter. */
void edptlcbScaleEffectMenu(EdMenu *menu, EdMenuItem *item) {
    if (edpp_nearest != -1 && edpp_ptls[edpp_nearest].handle != EDPP_HANDLE_FREE) {
        edptl_scaleeffect_menu = eduiMenuCreate(70, 70, 180, 250, app_fnt,
                                                edptlcbCancelScaleEffectMenu, "Scale Effect");
        if (edptl_scaleeffect_menu != NULL) {
            eduiMenuAddItem(edptl_scaleeffect_menu,
                            eduiItemSliderCreate(0, &edblack, 0, edptlcbSetScaleFactor,
                                                 0.1f, 9.9f, edpp_scale_factor, "Scale Factor"));
            eduiMenuAddItem(edptl_scaleeffect_menu,
                            eduiItemSelCreate(1, &edblack, 0, 0, edptlcbApplyScaleFactor, "Scale Effect"));
            eduiMenuAttach(menu, edptl_scaleeffect_menu);
            edptl_scaleeffect_menu->x = menu->x + 10;
            edptl_scaleeffect_menu->y = menu->y + 40;
        }
    }
}

/* Opens and attaches the super-scale submenu with a global scale slider and an enabled or greyed-out Scale Effect entry (guess on 16-byte item style contents). */
void cbPtlSScaleMenu(EdMenu *menu, EdMenuItem *item) {
    EdItemStyle style = { { 1, 2, 3, 4 } }; /* guess: 16-byte local constant at 0x00479678 */

    sscalemenu = eduiMenuCreate(70, 70, 180, 300, app_fnt, cbPtlCancelSScaleMenu, "Super Scale");
    if (sscalemenu != NULL) {
        eduiMenuAddItem(sscalemenu,
                        eduiItemSliderCreateInt(0, &style, 0, cbPtlChangeSScale,
                                                1, 99, superscale, "Super Scale"));
        if (edpp_nearest != -1 && edpp_ptls[edpp_nearest].handle != EDPP_HANDLE_FREE) {
            eduiMenuAddItem(sscalemenu,
                            eduiItemSelCreate(1, &style, 0, 0, edptlcbScaleEffectMenu, "Scale Effect..."));
        } else {
            eduiMenuAddItem(sscalemenu,
                            eduiItemSelCreate(1, &edgrey, 0, 0, NULL, "Scale Effect..."));
        }
        eduiMenuAttach(menu, sscalemenu);
        sscalemenu->x = menu->x + 10;
        sscalemenu->y = menu->y + 40;
    }
}

/* Applies the selected texture picker UV rectangle to the nearest emitter's effect type, closes the menu, and updates the effect. */
void cbPtlChangeTextureSelect(EdMenu *menu, EdTexturePickItem *item) {
    EdMenu *detached = NULL;
    debinftype *info;

    if (edpp_nearest != -1 && edpp_ptls[edpp_nearest].handle != EDPP_HANDLE_FREE) {
        info = debtab[debkeydata[edpp_ptls[edpp_nearest].handle].type];
        info->u1 = item->u1 * 256.0f + 524288.0f;
        info->v1 = item->v1 * 256.0f + 524288.0f;
        info->u2 = item->u2 * 256.0f + 524288.0f;
        info->v2 = item->v2 * 256.0f + 524288.0f;

        if (menu->attached != NULL) {
            detached = menu->attached;
            eduiMenuDetach(menu);
        }

        if (menu->cancel_cb != NULL) {
            menu->cancel_cb(menu, detached);
        }

        DebUpdateEffect(info);
    }
}

/* Creates (if needed) and attaches the texture UV selection submenu for the nearest emitter's effect type (guess on 16-byte item style contents). */
void cbPtlTextureSelectMenu(EdMenu *menu, EdMenuItem *item) {
    EdItemStyle style = { { 1, 2, 3, 4 } }; /* guess: 16-byte local constant at 0x00479678 */
    debinftype *info;

    if (edpp_nearest != -1 && edpp_ptls[edpp_nearest].handle != EDPP_HANDLE_FREE) {
        info = debtab[debkeydata[edpp_ptls[edpp_nearest].handle].type];
        if (textureselectmenu == NULL) {
            textureselectmenu = eduiMenuCreate(70, 70, 180, 300, app_fnt, NULL, "Texture Select");
            if (textureselectmenu != NULL) {
                EdTexturePickItem *tex_item;

                eduiMenuAddItem(textureselectmenu,
                                eduiItemTexturePickCreate(0, &style, cbPtlChangeTextureSelect, "Texture Select"));
                tex_item = (EdTexturePickItem *)edui_last_item;
                tex_item->mtl = DebMat[1];
                tex_item->u1 = (info->u1 - 524288.0f) * (1.0f / 256.0f);
                tex_item->v1 = (info->v1 - 524288.0f) * (1.0f / 256.0f);
                tex_item->u2 = (info->u2 - 524288.0f) * (1.0f / 256.0f);
                tex_item->v2 = (info->v2 - 524288.0f) * (1.0f / 256.0f);
            }
        }

        if (textureselectmenu != NULL) {
            eduiMenuAttach(menu, textureselectmenu);
            textureselectmenu->x = menu->x + 10;
            textureselectmenu->y = menu->y + 40;
        }
    }
}

/* Sets the material/texture type of the nearest emitter's effect type, rebuilding its instances when switching to or from glass (7). */
void cbPtlSelTextureType(EdMenu *menu, EdMenuItem *item) {
    EdMenu *detached = NULL;
    debinftype *info;
    int type;
    int i;

    if (edpp_nearest != -1 && edpp_ptls[edpp_nearest].handle != EDPP_HANDLE_FREE) {
        type = debkeydata[edpp_ptls[edpp_nearest].handle].type;
        info = debtab[type];
        if (item->id == 7 || info->mat == 7) {
            for (i = 0; i < EDPP_MAX_PTLS; i++) {
                if (edpp_ptls[i].type == type &&
                    edpp_ptls[i].handle != EDPP_HANDLE_FREE &&
                    edpp_ptls[i].handle != EDPP_HANDLE_SHELVED) {
                    DebFreeInstantly(&edpp_ptls[i].handle);
                    edpp_ptls[i].handle = EDPP_HANDLE_SHELVED;
                }
            }

            info->mat = item->id;
            DebUpdateEffect(info);

            for (i = 0; i < EDPP_MAX_PTLS; i++) {
                if (edpp_ptls[i].type == type && edpp_ptls[i].handle == EDPP_HANDLE_SHELVED) {
                    edpp_ptls[i].handle = EDPP_HANDLE_FREE;
                    AddDebrisEffect(&edpp_ptls[i].handle, edpp_ptls[i].type,
                                    edpp_ptls[i].pos.x, edpp_ptls[i].pos.y, edpp_ptls[i].pos.z);
                    if (edpp_ptls[i].handle != EDPP_HANDLE_FREE) {
                        DebrisOrientation(edpp_ptls[i].handle, edpp_ptls[i].rotz, edpp_ptls[i].roty);
                        DebrisEmitterOrientation(edpp_ptls[i].handle, edpp_ptls[i].emitrotz, edpp_ptls[i].emitroty);
                        DebrisStartOffset(edpp_ptls[i].handle, edpp_ptls[i].offset);
                        DebrisSetTrigger(edpp_ptls[i].handle, edpp_ptls[i].trigger_type,
                                         edpp_ptls[i].trigger_id, edpp_ptls[i].trigger_var);
                        DebrisReflectionOrientation(edpp_ptls[i].handle, edpp_ptls[i].refrotz, edpp_ptls[i].refroty,
                                                    edpp_ptls[i].refoff, edpp_ptls[i].refbounce);
                        DebrisSetGroupID(edpp_ptls[i].handle, edpp_ptls[i].group_id);
                        DebrisSetRoomID(edpp_ptls[i].handle, edpp_page_scene[edpp_ptls[i].page_id]);
                    } else {
                        edpp_ptls[i].handle = EDPP_HANDLE_SHELVED;
                    }
                }
            }
        } else {
            info->mat = item->id;
        }
    }

    if (menu->attached != NULL) {
        detached = menu->attached;
        eduiMenuDetach(menu);
    }

    if (menu->cancel_cb != NULL) {
        menu->cancel_cb(menu, detached);
    }
}

/* Opens and attaches the texture blend mode and UV selector submenu for the nearest emitter's effect type (guess on 16-byte item colour constant). */
void cbPtlTextureMenu(EdMenu *menu, EdMenuItem *item) {
    NUCOLOUR4 col = { 0.0f, 0.0f, 0.0f, 1.0f }; /* guess: 16-byte local constant at 0x00479678 */
    debinftype *info;

    if (edpp_nearest != -1 && edpp_ptls[edpp_nearest].handle != EDPP_HANDLE_FREE) {
        info = debtab[debkeydata[edpp_ptls[edpp_nearest].handle].type];
        texturemenu = eduiMenuCreate(70, 70, 180, 300, app_fnt, cbPtlCancelTextureMenu, "Texture");
        if (texturemenu != NULL) {
            eduiMenuAddItem(texturemenu,
                            eduiItemCheckCreate(0, &col, info->mat == 0, 1,
                                                cbPtlSelTextureType, "Addative"));
            eduiMenuAddItem(texturemenu,
                            eduiItemCheckCreate(2, &col, info->mat == 2, 1,
                                                cbPtlSelTextureType, "Modulation"));
            eduiMenuAddItem(texturemenu,
                            eduiItemCheckCreate(3, &col, info->mat == 3, 1,
                                                cbPtlSelTextureType, "Subtractive"));

            if (info->gensort != 0) {
                eduiMenuAddItem(texturemenu,
                                eduiItemSelCreate(7, &edgrey, 0, 0, NULL, "Glass"));
            } else {
                eduiMenuAddItem(texturemenu,
                                eduiItemCheckCreate(7, &col, info->mat == 7, 1,
                                                    cbPtlSelTextureType, "Glass"));
            }

            if (info->mat == 7) {
                eduiMenuAddItem(texturemenu,
                                eduiItemSelCreate(1, &edgrey, 0, 0, NULL, "Texture Selector..."));
            } else {
                eduiMenuAddItem(texturemenu,
                                eduiItemSelCreate(1, &col, 0, 0, cbPtlTextureSelectMenu, "Texture Selector..."));
            }

            eduiMenuAttach(menu, texturemenu);
            texturemenu->x = menu->x + 10;
            texturemenu->y = menu->y + 40;
        }
    }
}

/* Sets the emitter on-interval duration of the nearest emitter's effect type and recalculates particle totals. */
void cbPtlChangeIvalOn(EdMenu *menu, EdSliderItem *item) {
    debinftype *info;

    if (edpp_nearest != -1 && edpp_ptls[edpp_nearest].handle != EDPP_HANDLE_FREE) {
        info = debtab[debkeydata[edpp_ptls[edpp_nearest].handle].type];
        info->ival_on = item->value;
        UpdateTotalPtls(info);
    }
}

/* Sets the emitter random on-interval duration of the nearest emitter's effect type and recalculates particle totals. */
void cbPtlChangeIvalOnRan(EdMenu *menu, EdSliderItem *item) {
    debinftype *info;

    if (edpp_nearest != -1 && edpp_ptls[edpp_nearest].handle != EDPP_HANDLE_FREE) {
        info = debtab[debkeydata[edpp_ptls[edpp_nearest].handle].type];
        info->ival_on_ran = item->value;
        UpdateTotalPtls(info);
    }
}

/* Sets the emitter off-interval duration of the nearest emitter's effect type and recalculates particle totals. */
void cbPtlChangeIvalOff(EdMenu *menu, EdSliderItem *item) {
    debinftype *info;

    if (edpp_nearest != -1 && edpp_ptls[edpp_nearest].handle != EDPP_HANDLE_FREE) {
        info = debtab[debkeydata[edpp_ptls[edpp_nearest].handle].type];
        info->ival_off = item->value;
        UpdateTotalPtls(info);
    }
}

/* Sets the emitter random off-interval duration of the nearest emitter's effect type and recalculates particle totals. */
void cbPtlChangeIvalOffRan(EdMenu *menu, EdSliderItem *item) {
    debinftype *info;

    if (edpp_nearest != -1 && edpp_ptls[edpp_nearest].handle != EDPP_HANDLE_FREE) {
        info = debtab[debkeydata[edpp_ptls[edpp_nearest].handle].type];
        info->ival_off_ran = item->value;
        UpdateTotalPtls(info);
    }
}

/* Opens and attaches the emitter on/off timing slider submenu for the nearest emitter's effect type (guess on 16-byte item colour constant). */
void cbPtlEmitTimeMenu(EdMenu *menu, EdMenuItem *item) {
    NUCOLOUR4 col = { 0.0f, 0.0f, 0.0f, 1.0f }; /* guess: 16-byte local constant at 0x00479678 */
    debinftype *info;

    if (edpp_nearest != -1 && edpp_ptls[edpp_nearest].handle != EDPP_HANDLE_FREE) {
        info = debtab[debkeydata[edpp_ptls[edpp_nearest].handle].type];
        emittimemenu = eduiMenuCreate(70, 70, 180, 300, app_fnt, cbPtlCancelEmitTimeMenu, "Emitter Timing");
        if (emittimemenu != NULL) {
            eduiMenuAddItem(emittimemenu,
                            eduiItemSliderCreateInt(0, &col, 0, cbPtlChangeIvalOn,
                                                    1, superscale * 120.0f - 1.0f,
                                                    info->ival_on, "On Time"));
            eduiMenuAddItem(emittimemenu,
                            eduiItemSliderCreateInt(0, &col, 0, cbPtlChangeIvalOnRan,
                                                    0, superscale * 120.0f,
                                                    info->ival_on_ran, "Random On Time"));
            eduiMenuAddItem(emittimemenu,
                            eduiItemSliderCreateInt(0, &col, 0, cbPtlChangeIvalOff,
                                                    0, superscale * 120.0f,
                                                    info->ival_off, "Off Time"));
            eduiMenuAddItem(emittimemenu,
                            eduiItemSliderCreateInt(0, &col, 0, cbPtlChangeIvalOffRan,
                                                    0, superscale * 120.0f,
                                                    info->ival_off_ran, "Random Off Time"));
            eduiMenuAttach(menu, emittimemenu);
            emittimemenu->x = menu->x + 10;
            emittimemenu->y = menu->y + 40;
        }
    }
}

/* Opens and attaches the emitter velocity slider submenu for the nearest emitter's effect type (guess on 16-byte item colour constant). */
void cbPtlEmitVelMenu(EdMenu *menu, EdMenuItem *item) {
    NUCOLOUR4 col = { 0.0f, 0.0f, 0.0f, 1.0f }; /* guess: 16-byte local constant at 0x00479678 */
    debinftype *info;

    if (edpp_nearest != -1 && edpp_ptls[edpp_nearest].handle != EDPP_HANDLE_FREE) {
        info = debtab[debkeydata[edpp_ptls[edpp_nearest].handle].type];
        ptlemitvelmenu = eduiMenuCreate(70, 70, 180, 250, app_fnt, cbPtlCancelEmitVelMenu, "Emitter Vel");
        if (ptlemitvelmenu != NULL) {
            eduiMenuAddItem(ptlemitvelmenu,
                            eduiItemSliderCreate(0, &col, 0, cbPtlChangeEmitVel,
                                                 -(superscale * 10.0f), superscale * 20.0f,
                                                 info->emitmag, "Emitter Vel"));
            eduiMenuAttach(menu, ptlemitvelmenu);
            ptlemitvelmenu->x = menu->x + 10;
            ptlemitvelmenu->y = menu->y + 40;
        }
    }
}

/* Opens and attaches the gravity slider submenu for the nearest emitter's effect type (guess on 16-byte item colour constant). */
void cbPtlGravMenu(EdMenu *menu, EdMenuItem *item) {
    NUCOLOUR4 col = { 0.0f, 0.0f, 0.0f, 1.0f }; /* guess: 16-byte local constant at 0x00479678 */
    debinftype *info;

    if (edpp_nearest != -1 && edpp_ptls[edpp_nearest].handle != EDPP_HANDLE_FREE) {
        info = debtab[debkeydata[edpp_ptls[edpp_nearest].handle].type];
        ptlgravmenu = eduiMenuCreate(70, 70, 180, 250, app_fnt, cbPtlCancelGravMenu, "Gravity");
        if (ptlgravmenu != NULL) {
            eduiMenuAddItem(ptlgravmenu,
                            eduiItemSliderCreate(0, &col, 0, cbPtlChangeGrav,
                                                 superscale * -10.0f, superscale * 20.0f,
                                                 info->grav, "Gravity"));
            eduiMenuAttach(menu, ptlgravmenu);
            ptlgravmenu->x = menu->x + 10;
            ptlgravmenu->y = menu->y + 40;
        }
    }
}

/* Copies the edited save file name text from a menu item into mcfilename. */
void cbChangeFileName(EdMenu *menu, EdMenuItem *item) {
    strcpy(mcfilename, item->text);
}

/* Serializes particle effect definitions for the requested list (and active instances for list 1 or 2) to filename. */
int edppSaveEffects(char *filename, char list) {
    int type_count = 0;
    int ptl_count = 0;
    int i;
    int j;

    for (i = 1; i < edpp_types_used; i++) {
        if (debtab[i] != NULL && (effecttypes[i].listid == list || list == 2)) {
            type_count++;
        }
    }

    EdFileSetMedia(1);
    if (EdFileOpen(filename, NUFILE_WRITE) != 0) {
        EdFileWriteInt(21);
        EdFileWriteInt(type_count);

        for (i = 1; i < edpp_types_used; i++) {
            if (debtab[i] != NULL && (effecttypes[i].listid == list || list == 2)) {
                EdFileWrite(effecttypes[i].id, sizeof(effecttypes[i].id));
                EdFileWriteShort(effecttypes[i].generate);
                EdFileWriteShort(effecttypes[i].debnum);
                EdFileWriteShort(effecttypes[i].ival_offset);
                EdFileWriteShort(effecttypes[i].ival_on);
                EdFileWriteShort(effecttypes[i].ival_on_ran);
                EdFileWriteShort(effecttypes[i].ival_off);
                EdFileWriteShort(effecttypes[i].ival_off_ran);
                EdFileWriteChar(effecttypes[i].gensort);
                EdFileWriteChar(effecttypes[i].gencode);
                EdFileWriteChar(effecttypes[i].mat);
                EdFileWriteChar(effecttypes[i].efftab);
                EdFileWriteFloat(effecttypes[i].radius);
                EdFileWriteFloat(effecttypes[i].cuton);
                EdFileWriteFloat(effecttypes[i].cutoff);
                EdFileWriteFloat(effecttypes[i].drawcutoff);
                EdFileWriteFloat(effecttypes[i].emitmag);
                EdFileWrite(&effecttypes[i].variable_emit, sizeof(NUVEC));
                EdFileWrite(&effecttypes[i].variable_start, sizeof(NUVEC));
                EdFileWriteFloat(effecttypes[i].rsx);
                EdFileWriteFloat(effecttypes[i].rsy);
                EdFileWriteFloat(effecttypes[i].rsz);
                EdFileWriteFloat(effecttypes[i].osx);
                EdFileWriteFloat(effecttypes[i].osy);
                EdFileWriteFloat(effecttypes[i].osz);
                EdFileWriteFloat(effecttypes[i].rvx);
                EdFileWriteFloat(effecttypes[i].rvy);
                EdFileWriteFloat(effecttypes[i].rvz);
                EdFileWriteFloat(effecttypes[i].ovx);
                EdFileWriteFloat(effecttypes[i].ovy);
                EdFileWriteFloat(effecttypes[i].ovz);
                EdFileWriteFloat(effecttypes[i].grav);
                EdFileWriteFloat(effecttypes[i].etime);
                EdFileWriteShort(effecttypes[i].uw);
                EdFileWriteChar(effecttypes[i].frames);
                EdFileWriteChar(effecttypes[i].rate);
                EdFileWriteFloat(effecttypes[i].uvanim);
                EdFileWriteFloat(effecttypes[i].jibxfreq);
                EdFileWriteFloat(effecttypes[i].jibxamp);
                EdFileWriteFloat(effecttypes[i].jibyfreq);
                EdFileWriteFloat(effecttypes[i].jibyamp);
                for (j = 0; j < 8; j++) {
                    EdFileWrite(&effecttypes[i].colslot[j], sizeof(DEBRIS_COLOUR_SLOT));
                }
                for (j = 0; j < 8; j++) {
                    EdFileWrite(&effecttypes[i].alpslot[j], sizeof(DEBRIS_ALPHA_SLOT));
                }
                EdFileWriteFloat(effecttypes[i].distortx);
                EdFileWriteFloat(effecttypes[i].distorty);
                EdFileWriteFloat(effecttypes[i].minsize);
                EdFileWriteFloat(effecttypes[i].maxsize);
                for (j = 0; j < 8; j++) {
                    EdFileWrite(&effecttypes[i].wslot[j], sizeof(DEBRIS_WIDTH_SLOT));
                }
                for (j = 0; j < 8; j++) {
                    EdFileWrite(&effecttypes[i].hslot[j], sizeof(DEBRIS_HEIGHT_SLOT));
                }
                EdFileWriteFloat(effecttypes[i].minrot);
                EdFileWriteFloat(effecttypes[i].maxrot);
                for (j = 0; j < 8; j++) {
                    EdFileWrite(&effecttypes[i].rotslot[j], sizeof(DEBRIS_ROTATION_SLOT));
                }
                for (j = 0; j < 8; j++) {
                    EdFileWrite(&effecttypes[i].jibxslot[j], sizeof(DEBRIS_JIBBER_X_SLOT));
                }
                for (j = 0; j < 8; j++) {
                    EdFileWrite(&effecttypes[i].jibyslot[j], sizeof(DEBRIS_JIBBER_Y_SLOT));
                }
                EdFileWriteFloat(effecttypes[i].u1);
                EdFileWriteFloat(effecttypes[i].v1);
                EdFileWriteFloat(effecttypes[i].u2);
                EdFileWriteFloat(effecttypes[i].v2);
                for (j = 0; j < 8; j++) {
                    EdFileWrite(&effecttypes[i].sphereslot[j], sizeof(DEBRIS_COLLISION_SPHERE_SLOT));
                }
                EdFileWriteChar(effecttypes[i].numspheres);
                EdFileWriteChar(effecttypes[i].drawflag);
                for (j = 0; j < 4; j++) {
                    EdFileWrite(&effecttypes[i].sounds[j], sizeof(DEBRIS_SOUND));
                }
                EdFileWriteInt(effecttypes[i].numghosts);
                EdFileWriteFloat(effecttypes[i].ghosttime);
            }
        }

        if (list == 1 || list == 2) {
            for (i = 0; i < EDPP_MAX_PTLS; i++) {
                if (edpp_ptls[i].handle != EDPP_HANDLE_FREE) {
                    ptl_count++;
                }
            }
            EdFileWriteInt(ptl_count);

            for (i = 0; i < EDPP_MAX_PTLS; i++) {
                if (edpp_ptls[i].handle != EDPP_HANDLE_FREE) {
                    EdFileWrite(&edpp_ptls[i].pos, sizeof(NUVEC));
                    EdFileWriteShort(edpp_ptls[i].rotz);
                    EdFileWriteShort(edpp_ptls[i].roty);
                    EdFileWriteShort(edpp_ptls[i].emitrotz);
                    EdFileWriteShort(edpp_ptls[i].emitroty);
                    EdFileWriteInt(edpp_ptls[i].offset);
                    EdFileWrite(debtab[edpp_ptls[i].type]->id, sizeof(debtab[edpp_ptls[i].type]->id));
                    EdFileWriteInt(edpp_ptls[i].trigger_type);
                    EdFileWriteInt(edpp_ptls[i].trigger_id);
                    EdFileWriteFloat(edpp_ptls[i].trigger_var);
                    EdFileWriteShort(edpp_ptls[i].refrotz);
                    EdFileWriteShort(edpp_ptls[i].refroty);
                    EdFileWriteFloat(edpp_ptls[i].refoff);
                    EdFileWriteFloat(edpp_ptls[i].refbounce);
                    EdFileWriteShort(edpp_ptls[i].group_id);
                }
            }
        }

        EdFileClose();
        return 1;
    }

    return 0;
}

/* Local helper matching the inlined CreateMessageMenu calls in cbFileSaveEffects (guess on 3rd parameter and 16-byte style constant). */
static void ShowMessageMenu(EdMenu *menu, char *message, unsigned int colour) {
    EdItemStyle col = { { 0x800000c0, 0x800000c0, 0x800000c0, 0x800000c0 } }; /* guess: 16-byte constant at 0x004796c8 */

    if (colour != 0) {
        col.col[0] = colour;
    }

    messagemenu = eduiMenuCreate(70, 70, 180, 250, app_fnt, cbCancelMessageMenu, "Message");
    if (messagemenu != NULL) {
        eduiMenuAddItem(messagemenu, eduiItemSelCreate(1, &col, 0, 0, NULL, message));
        eduiMenuAttach(menu, messagemenu);
        messagemenu->x = menu->x + 10;
        messagemenu->y = menu->y + 40;
    }
}

/* Builds the target particle file path from save settings, saves the active effect list, and shows a status message menu (guess on default directory string and 16-byte message style). */
void cbFileSaveEffects(EdMenu *menu) {
    char filename[256];
    char gen_dir[256];
    char gen_name[256];
    char gen_ext[256];
    char lvl_dir[256];
    char lvl_name[256];
    char lvl_ext[256];

    if (edbits_general_save_directory[0] == '\0') {
        sprintf(gen_dir, "."); /* guess: string at 0x00479ea8 */
    } else {
        strcpy(gen_dir, edbits_general_save_directory);
    }

    if (edbits_general_save_name[0] == '\0') {
        sprintf(gen_name, "particle");
    } else {
        strcpy(gen_name, edbits_general_save_name);
    }

    if (edbits_general_save_extension[0] == '\0') {
        sprintf(gen_ext, "ptl");
    } else {
        strcpy(gen_ext, edbits_general_save_extension);
    }

    if (edbits_level_save_directory[0] == '\0') {
        sprintf(lvl_dir, "."); /* guess: string at 0x00479ea8 */
    } else {
        strcpy(lvl_dir, edbits_level_save_directory);
    }

    if (edbits_level_save_name[0] == '\0') {
        sprintf(lvl_name, "particle");
    } else {
        strcpy(lvl_name, edbits_level_save_name);
    }

    if (edbits_level_save_extension[0] == '\0') {
        sprintf(lvl_ext, "ptl");
    } else {
        strcpy(lvl_ext, edbits_level_save_extension);
    }

    if (edpp_effect_list == 0) {
        sprintf(filename, "%s\\%s.%s", gen_dir, gen_name, gen_ext);
    } else if (edpp_effect_list == 1) {
        sprintf(filename, "%s\\%s.%s", lvl_dir, lvl_name, lvl_ext);
    } else if (edpp_effect_list == 5) {
        sprintf(filename, "%s\\char.%s", gen_dir, gen_ext);
    } else {
        ShowMessageMenu(menu, "File Save Error", 0);
    }

    if (edppSaveEffects(filename, edpp_effect_list) != 0) {
        ShowMessageMenu(menu, "Saved OK", 0x8000c000);
    } else {
        ShowMessageMenu(menu, "File Save Error", 0);
    }
}

/* Deserializes a single particle effect definition into info according to the file version and list ID. */
void FileLoadSingleEffectType(debinftype *info, int version, char listid) {
    NUVEC dummy;
    int i;

    EdFileRead(info->id, sizeof(info->id));
    info->listid = listid;
    info->generate = EdFileReadShort();
    info->debnum = EdFileReadShort();
    info->ival_offset = EdFileReadShort();
    info->ival_on = EdFileReadShort();
    info->ival_on_ran = EdFileReadShort();
    info->ival_off = EdFileReadShort();
    info->ival_off_ran = EdFileReadShort();
    info->gensort = EdFileReadChar();
    info->gencode = EdFileReadChar();
    info->mat = EdFileReadChar();
    info->efftab = EdFileReadChar();
    info->radius = EdFileReadFloat();

    if (version < 6) {
        info->cuton = 0.0f;
        info->cutoff = 25.0f;
    } else {
        info->cuton = EdFileReadFloat();
        info->cutoff = EdFileReadFloat();
    }

    if (version < 10) {
        info->drawcutoff = 0.0f;
    } else {
        info->drawcutoff = EdFileReadFloat();
    }

    if (version < 7) {
        EdFileReadInt();
        EdFileReadInt();
    }

    info->emitmag = EdFileReadFloat();
    EdFileRead(&info->variable_emit, sizeof(NUVEC));
    if (version < 18) {
        EdFileRead(&dummy, sizeof(NUVEC));
    }
    EdFileRead(&info->variable_start, sizeof(NUVEC));
    if (version < 18) {
        EdFileRead(&dummy, sizeof(NUVEC));
    }

    if ((version == 18 || version == 19) && info->gensort == 6) {
        info->variable_emit.z *= 2.0f;
        info->variable_start.z *= 2.0f;
    }

    info->rsx = EdFileReadFloat();
    info->rsy = EdFileReadFloat();
    info->rsz = EdFileReadFloat();
    info->osx = EdFileReadFloat();
    info->osy = EdFileReadFloat();
    info->osz = EdFileReadFloat();
    info->rvx = EdFileReadFloat();
    info->rvy = EdFileReadFloat();
    info->rvz = EdFileReadFloat();
    info->ovx = EdFileReadFloat();
    info->ovy = EdFileReadFloat();
    info->ovz = EdFileReadFloat();
    info->grav = EdFileReadFloat();
    info->etime = EdFileReadFloat();
    info->uw = EdFileReadShort();
    info->frames = EdFileReadChar();
    info->rate = EdFileReadChar();
    info->uvanim = EdFileReadFloat();
    info->jibxfreq = EdFileReadFloat();
    info->jibxamp = EdFileReadFloat();
    info->jibyfreq = EdFileReadFloat();
    info->jibyamp = EdFileReadFloat();

    for (i = 0; i < 8; i++) {
        EdFileRead(&info->colslot[i], sizeof(DEBRIS_COLOUR_SLOT));
    }
    for (i = 0; i < 8; i++) {
        EdFileRead(&info->alpslot[i], sizeof(DEBRIS_ALPHA_SLOT));
    }

    if (version < 21) {
        info->distortx = 0.125f;
        info->distorty = 0.125f;
    } else {
        info->distortx = EdFileReadFloat();
        info->distorty = EdFileReadFloat();
    }

    info->minsize = EdFileReadFloat();
    info->maxsize = EdFileReadFloat();

    for (i = 0; i < 8; i++) {
        EdFileRead(&info->wslot[i], sizeof(DEBRIS_WIDTH_SLOT));
    }
    for (i = 0; i < 8; i++) {
        EdFileRead(&info->hslot[i], sizeof(DEBRIS_HEIGHT_SLOT));
    }

    info->minrot = EdFileReadFloat();
    info->maxrot = EdFileReadFloat();

    for (i = 0; i < 8; i++) {
        EdFileRead(&info->rotslot[i], sizeof(DEBRIS_ROTATION_SLOT));
    }
    for (i = 0; i < 8; i++) {
        EdFileRead(&info->jibxslot[i], sizeof(DEBRIS_JIBBER_X_SLOT));
    }
    for (i = 0; i < 8; i++) {
        EdFileRead(&info->jibyslot[i], sizeof(DEBRIS_JIBBER_Y_SLOT));
    }

    info->u1 = EdFileReadFloat();
    info->v1 = EdFileReadFloat();
    info->u2 = EdFileReadFloat();
    info->v2 = EdFileReadFloat();

    if (version >= 3) {
        for (i = 0; i < 8; i++) {
            EdFileRead(&info->sphereslot[i], sizeof(DEBRIS_COLLISION_SPHERE_SLOT));
        }
        info->numspheres = EdFileReadChar();
    } else {
        info->numspheres = 0;
    }

    if (version >= 17) {
        info->drawflag = EdFileReadChar();
    } else {
        info->drawflag = 0;
    }

    info->variable_key = -1;
    for (i = 0; i < 4; i++) {
        if (version >= 11) {
            EdFileRead(&info->sounds[i], sizeof(DEBRIS_SOUND));
        } else {
            info->sounds[i].id = -1;
            info->sounds[i].type = 0;
            info->sounds[i].delay = 0;
        }
    }

    if (version >= 16) {
        info->numghosts = EdFileReadInt();
        info->ghosttime = EdFileReadFloat();
    } else {
        info->numghosts = 0;
        info->ghosttime = 0.0f;
    }
}

/* Allocates a particle page, loads effect types and shelved instances from filename, and returns the page index or -1 on failure. */
int edppLoadPage(char *filename, char list, int scene) {
    const int min_version = 5;
    const int max_version = 21;
    debinftype dummy_effect;
    int version;
    int type_count;
    int ptl_count;
    int overflow;
    int page;
    int slot;
    int i;

    overflow = 0;
    page = -1;

    if (list == 0) {
        page = 0;
    } else {
        for (i = 1; i < 8; i++) {
            if (edpp_page_used[i] == 0) {
                page = i;
                break;
            }
        }
    }

    if (page == -1) {
        return -1;
    }

    EdFileSetMedia(1);
    if (EdFileOpen(filename, NUFILE_READ) == 0) {
        return -1;
    }

    version = EdFileReadInt();
    if (version < min_version || version > max_version) {
        EdFileClose();
        return -1;
    }

    type_count = EdFileReadInt();
    if (edpp_types_used + type_count > EDPP_MAX_TYPES) {
        overflow = (edpp_types_used + type_count) - EDPP_MAX_TYPES;
        type_count = EDPP_MAX_TYPES - edpp_types_used;
    }

    slot = 1;
    for (i = 0; i < type_count; i++) {
        while (debtab[slot] != NULL) {
            slot++;
        }
        FileLoadSingleEffectType(&effecttypes[slot], version, list);
        effecttypes[slot].pageid = page;
        debtab[slot] = &effecttypes[slot];
        UpdateTotalPtls(&effecttypes[slot]);
        edpp_types_used++;
    }

    for (i = 0; i < overflow; i++) {
        FileLoadSingleEffectType(&dummy_effect, version, list);
    }

    if (list == 1 || list == 2) {
        ptl_count = EdFileReadInt();
        if (edpp_instances_used + ptl_count > EDPP_MAX_PTLS) {
            ptl_count = EDPP_MAX_PTLS - edpp_instances_used;
        }

        slot = 0;
        for (i = 0; i < ptl_count; i++) {
            while (edpp_ptls[slot].handle != EDPP_HANDLE_FREE) {
                slot++;
            }

            edpp_ptls[slot].page_id = page;
            EdFileRead(&edpp_ptls[slot].pos, sizeof(NUVEC));

            if (version < 7) {
                edpp_ptls[slot].rotz = 0;
                edpp_ptls[slot].roty = 0;
                edpp_ptls[slot].emitrotz = EdFileReadInt();
                edpp_ptls[slot].emitroty = EdFileReadInt();
            } else {
                edpp_ptls[slot].rotz = EdFileReadShort();
                edpp_ptls[slot].roty = EdFileReadShort();
                edpp_ptls[slot].emitrotz = EdFileReadShort();
                edpp_ptls[slot].emitroty = EdFileReadShort();
            }

            if (version < 8) {
                edpp_ptls[slot].offset = 0;
            } else {
                edpp_ptls[slot].offset = EdFileReadInt();
            }

            EdFileRead(edpp_ptls[slot].name, sizeof(edpp_ptls[slot].name));
            edpp_ptls[slot].handle = EDPP_HANDLE_SHELVED;
            edpp_ptls[slot].type = LookupDebrisEffect(edpp_ptls[slot].name);

            if (version >= 9) {
                edpp_ptls[slot].trigger_type = EdFileReadInt();
                edpp_ptls[slot].trigger_id = EdFileReadInt();
                edpp_ptls[slot].trigger_var = EdFileReadFloat();
            } else {
                edpp_ptls[slot].trigger_type = 0;
                edpp_ptls[slot].trigger_id = -1;
                edpp_ptls[slot].trigger_var = 0.0f;
            }

            if (version >= 12) {
                edpp_ptls[slot].refrotz = EdFileReadShort();
                edpp_ptls[slot].refroty = EdFileReadShort();
                edpp_ptls[slot].refoff = EdFileReadFloat();
            } else {
                edpp_ptls[slot].refrotz = 0;
                edpp_ptls[slot].refroty = 0;
                edpp_ptls[slot].refoff = 0.0f;
            }

            if (version >= 13) {
                edpp_ptls[slot].refbounce = EdFileReadFloat();
            } else {
                edpp_ptls[slot].refbounce = 0.9f;
            }

            if (version >= 15) {
                edpp_ptls[slot].group_id = EdFileReadShort();
            } else {
                edpp_ptls[slot].group_id = 0;
            }

            edpp_instances_used++;
        }
    }

    EdFileClose();
    edppDetermineNearest(1.0f);
    edpp_page_scene[page] = scene;
    edpp_page_used[page] = 1;
    return page;
}

/* Re-creates all non-free particle emitter instances in the level, reapplying their parameters, and refreshes nearest selection. */
void edppRestartAllEffectsInLevel(void) {
    int i;

    for (i = 0; i < EDPP_MAX_PTLS; i++) {
        if (edpp_ptls[i].handle != EDPP_HANDLE_FREE) {
            edpp_ptls[i].handle = EDPP_HANDLE_FREE;
            edpp_ptls[i].type = LookupDebrisEffect(edpp_ptls[i].name);
            AddDebrisEffect(&edpp_ptls[i].handle, edpp_ptls[i].type,
                            edpp_ptls[i].pos.x, edpp_ptls[i].pos.y, edpp_ptls[i].pos.z);
            if (edpp_ptls[i].handle != EDPP_HANDLE_FREE) {
                DebrisOrientation(edpp_ptls[i].handle, edpp_ptls[i].rotz, edpp_ptls[i].roty);
                DebrisEmitterOrientation(edpp_ptls[i].handle, edpp_ptls[i].emitrotz, edpp_ptls[i].emitroty);
                DebrisStartOffset(edpp_ptls[i].handle, edpp_ptls[i].offset);
                DebrisSetTrigger(edpp_ptls[i].handle, edpp_ptls[i].trigger_type,
                                 edpp_ptls[i].trigger_id, edpp_ptls[i].trigger_var);
                DebrisReflectionOrientation(edpp_ptls[i].handle, edpp_ptls[i].refrotz, edpp_ptls[i].refroty,
                                            edpp_ptls[i].refoff, edpp_ptls[i].refbounce);
                DebrisSetGroupID(edpp_ptls[i].handle, edpp_ptls[i].group_id);
                DebrisSetRoomID(edpp_ptls[i].handle, edpp_page_scene[edpp_ptls[i].page_id]);
            }
        }
    }

    edpp_create_type = -1;
    edppDetermineNearest(1.0f);
}

/* Activates all shelved particle emitter instances belonging to page and configures their debris state. */
void edppStartPage(char page) {
    int i;

    for (i = 0; i < EDPP_MAX_PTLS; i++) {
        if (edpp_ptls[i].page_id == page && edpp_ptls[i].handle == EDPP_HANDLE_SHELVED) {
            edpp_ptls[i].handle = EDPP_HANDLE_FREE;
            edpp_ptls[i].type = LookupDebrisEffectPage(edpp_ptls[i].name, page);
            AddDebrisEffect(&edpp_ptls[i].handle, edpp_ptls[i].type,
                            edpp_ptls[i].pos.x, edpp_ptls[i].pos.y, edpp_ptls[i].pos.z);
            if (edpp_ptls[i].handle != EDPP_HANDLE_FREE) {
                DebrisOrientation(edpp_ptls[i].handle, edpp_ptls[i].rotz, edpp_ptls[i].roty);
                DebrisEmitterOrientation(edpp_ptls[i].handle, edpp_ptls[i].emitrotz, edpp_ptls[i].emitroty);
                DebrisStartOffset(edpp_ptls[i].handle, edpp_ptls[i].offset);
                DebrisSetTrigger(edpp_ptls[i].handle, edpp_ptls[i].trigger_type,
                                 edpp_ptls[i].trigger_id, edpp_ptls[i].trigger_var);
                DebrisReflectionOrientation(edpp_ptls[i].handle, edpp_ptls[i].refrotz, edpp_ptls[i].refroty,
                                            edpp_ptls[i].refoff, edpp_ptls[i].refbounce);
                DebrisSetGroupID(edpp_ptls[i].handle, edpp_ptls[i].group_id);
                DebrisSetRoomID(edpp_ptls[i].handle, edpp_page_scene[edpp_ptls[i].page_id]);
            } else {
                edpp_ptls[i].handle = EDPP_HANDLE_SHELVED;
            }
        }
    }
}

/* Destroys all instances and effect types belonging to page, returns their DMA buffers to the free pool, and marks the page unused. */
void edppClearPage(char page) {
    int i;
    int j;

    for (i = 0; i < EDPP_MAX_PTLS; i++) {
        if (edpp_ptls[i].page_id == page) {
            if (edpp_ptls[i].handle != EDPP_HANDLE_FREE) {
                if (edpp_ptls[i].handle != EDPP_HANDLE_SHELVED) {
                    DebFreeInstantly(&edpp_ptls[i].handle);
                }
                edpp_ptls[i].handle = EDPP_HANDLE_FREE;
                edpp_instances_used--;
            }
        }
    }

    for (i = 1; i < EDPP_MAX_TYPES; i++) {
        if (debtab[i] != NULL && debtab[i]->pageid == page) {
            for (j = 0; j < 512; j++) {
                if (debkeydata[j].type == i) {
                    int key = j;
                    DebFreeInstantly(&key);
                }
            }
            if (debtab[i]->DmaDebTypePointer != NULL) {
                freeDmaDebType--;
                DmaDebTypes[freeDmaDebType] = debtab[i]->DmaDebTypePointer;
                debtab[i]->DmaDebTypePointer = NULL;
            }
            debtab[i] = NULL;
            edpp_types_used--;
        }
    }

    edpp_page_used[page] = 0;
}

/* Clears all loaded particle pages, reloads general/level/character particle files, restarts effects, and shows a confirmation message (guess on default directory string). */
void cbFileLoadEffects(EdMenu *menu) {
    char filename[256];
    char gen_dir[256];
    char gen_name[256];
    char gen_ext[256];
    char lvl_dir[256];
    char lvl_name[256];
    char lvl_ext[256];
    int i;

    for (i = 0; i < 8; i++) {
        if (edpp_page_used[i] != 0) {
            edppClearPage(i);
        }
    }

    if (edbits_general_save_directory[0] == '\0') {
        sprintf(gen_dir, "."); /* guess: string at 0x00479ea8 */
    } else {
        strcpy(gen_dir, edbits_general_save_directory);
    }

    if (edbits_general_save_name[0] == '\0') {
        sprintf(gen_name, "particle");
    } else {
        strcpy(gen_name, edbits_general_save_name);
    }

    if (edbits_general_save_extension[0] == '\0') {
        sprintf(gen_ext, "ptl");
    } else {
        strcpy(gen_ext, edbits_general_save_extension);
    }

    if (edbits_level_save_directory[0] == '\0') {
        sprintf(lvl_dir, "."); /* guess: string at 0x00479ea8 */
    } else {
        strcpy(lvl_dir, edbits_level_save_directory);
    }

    if (edbits_level_save_name[0] == '\0') {
        sprintf(lvl_name, "particle");
    } else {
        strcpy(lvl_name, edbits_level_save_name);
    }

    if (edbits_level_save_extension[0] == '\0') {
        sprintf(lvl_ext, "ptl");
    } else {
        strcpy(lvl_ext, edbits_level_save_extension);
    }

    sprintf(filename, "%s\\%s.%s", gen_dir, gen_name, gen_ext);
    if (NuFileSize(filename) > 0) {
        edppLoadPage(filename, 0, 0);
    }

    sprintf(filename, "%s\\%s.%s", lvl_dir, lvl_name, lvl_ext);
    if (NuFileSize(filename) > 0) {
        edppLoadPage(filename, 1, 0);
    }

    sprintf(filename, "%s\\char.%s", gen_dir, gen_ext);
    if (NuFileSize(filename) > 0) {
        edppLoadPage(filename, 5, 0);
    }

    edppRestartAllEffectsInLevel();
    ShowMessageMenu(menu, "Loaded OK", 0x8000c000);
}

/* Serializes particle effect definitions for the requested list (and active instances when list == 2) to a memory card file. */
int edppMemCardSaveEffects(char *filename, char list) {
    int type_count = 0;
    int ptl_count = 0;
    int i;
    int j;

    for (i = 1; i < edpp_types_used; i++) {
        if (effecttypes[i].listid == list || list == 2) {
            type_count++;
        }
    }

    EdFileSetMedia(2);
    if (EdFileOpen(filename, NUFILE_WRITE) == 0) {
        return 0;
    }

    EdFileWriteInt(21);
    EdFileWriteInt(type_count);

    for (i = 1; i < edpp_types_used; i++) {
        if (effecttypes[i].listid == list || list == 2) {
            EdFileWrite(effecttypes[i].id, sizeof(effecttypes[i].id));
            EdFileWriteChar(effecttypes[i].listid);
            EdFileWriteShort(effecttypes[i].generate);
            EdFileWriteShort(effecttypes[i].debnum);
            EdFileWriteShort(effecttypes[i].ival_offset);
            EdFileWriteShort(effecttypes[i].ival_on);
            EdFileWriteShort(effecttypes[i].ival_on_ran);
            EdFileWriteShort(effecttypes[i].ival_off);
            EdFileWriteShort(effecttypes[i].ival_off_ran);
            EdFileWriteChar(effecttypes[i].gensort);
            EdFileWriteChar(effecttypes[i].gencode);
            EdFileWriteChar(effecttypes[i].mat);
            EdFileWriteChar(effecttypes[i].efftab);
            EdFileWriteFloat(effecttypes[i].radius);
            EdFileWriteFloat(effecttypes[i].cuton);
            EdFileWriteFloat(effecttypes[i].cutoff);
            EdFileWriteFloat(effecttypes[i].drawcutoff);
            EdFileWriteFloat(effecttypes[i].emitmag);
            EdFileWrite(&effecttypes[i].variable_emit, sizeof(NUVEC));
            EdFileWrite(&effecttypes[i].variable_start, sizeof(NUVEC));
            EdFileWriteFloat(effecttypes[i].rsx);
            EdFileWriteFloat(effecttypes[i].rsy);
            EdFileWriteFloat(effecttypes[i].rsz);
            EdFileWriteFloat(effecttypes[i].osx);
            EdFileWriteFloat(effecttypes[i].osy);
            EdFileWriteFloat(effecttypes[i].osz);
            EdFileWriteFloat(effecttypes[i].rvx);
            EdFileWriteFloat(effecttypes[i].rvy);
            EdFileWriteFloat(effecttypes[i].rvz);
            EdFileWriteFloat(effecttypes[i].ovx);
            EdFileWriteFloat(effecttypes[i].ovy);
            EdFileWriteFloat(effecttypes[i].ovz);
            EdFileWriteFloat(effecttypes[i].grav);
            EdFileWriteFloat(effecttypes[i].etime);
            EdFileWriteShort(effecttypes[i].uw);
            EdFileWriteChar(effecttypes[i].frames);
            EdFileWriteChar(effecttypes[i].rate);
            EdFileWriteFloat(effecttypes[i].uvanim);
            EdFileWriteFloat(effecttypes[i].jibxfreq);
            EdFileWriteFloat(effecttypes[i].jibxamp);
            EdFileWriteFloat(effecttypes[i].jibyfreq);
            EdFileWriteFloat(effecttypes[i].jibyamp);
            for (j = 0; j < 8; j++) {
                EdFileWrite(&effecttypes[i].colslot[j], sizeof(DEBRIS_COLOUR_SLOT));
            }
            for (j = 0; j < 8; j++) {
                EdFileWrite(&effecttypes[i].alpslot[j], sizeof(DEBRIS_ALPHA_SLOT));
            }
            EdFileWriteFloat(effecttypes[i].distortx);
            EdFileWriteFloat(effecttypes[i].distorty);
            EdFileWriteFloat(effecttypes[i].minsize);
            EdFileWriteFloat(effecttypes[i].maxsize);
            for (j = 0; j < 8; j++) {
                EdFileWrite(&effecttypes[i].wslot[j], sizeof(DEBRIS_WIDTH_SLOT));
            }
            for (j = 0; j < 8; j++) {
                EdFileWrite(&effecttypes[i].hslot[j], sizeof(DEBRIS_HEIGHT_SLOT));
            }
            EdFileWriteFloat(effecttypes[i].minrot);
            EdFileWriteFloat(effecttypes[i].maxrot);
            for (j = 0; j < 8; j++) {
                EdFileWrite(&effecttypes[i].rotslot[j], sizeof(DEBRIS_ROTATION_SLOT));
            }
            for (j = 0; j < 8; j++) {
                EdFileWrite(&effecttypes[i].jibxslot[j], sizeof(DEBRIS_JIBBER_X_SLOT));
            }
            for (j = 0; j < 8; j++) {
                EdFileWrite(&effecttypes[i].jibyslot[j], sizeof(DEBRIS_JIBBER_Y_SLOT));
            }
            EdFileWriteFloat(effecttypes[i].u1);
            EdFileWriteFloat(effecttypes[i].v1);
            EdFileWriteFloat(effecttypes[i].u2);
            EdFileWriteFloat(effecttypes[i].v2);
            for (j = 0; j < 8; j++) {
                EdFileWrite(&effecttypes[i].sphereslot[j], sizeof(DEBRIS_COLLISION_SPHERE_SLOT));
            }
            EdFileWriteChar(effecttypes[i].numspheres);
            EdFileWriteChar(effecttypes[i].drawflag);
            for (j = 0; j < 4; j++) {
                EdFileWrite(&effecttypes[i].sounds[j], sizeof(DEBRIS_SOUND));
            }
            EdFileWriteInt(effecttypes[i].numghosts);
            EdFileWriteFloat(effecttypes[i].ghosttime);
        }
    }

    if (list == 2) {
        for (i = 0; i < EDPP_MAX_PTLS; i++) {
            if (edpp_ptls[i].handle != EDPP_HANDLE_FREE) {
                ptl_count++;
            }
        }
        EdFileWriteInt(ptl_count);

        for (i = 0; i < EDPP_MAX_PTLS; i++) {
            if (edpp_ptls[i].handle != EDPP_HANDLE_FREE) {
                EdFileWrite(&edpp_ptls[i].pos, sizeof(NUVEC));
                EdFileWriteShort(edpp_ptls[i].rotz);
                EdFileWriteShort(edpp_ptls[i].roty);
                EdFileWriteShort(edpp_ptls[i].emitrotz);
                EdFileWriteShort(edpp_ptls[i].emitroty);
                EdFileWriteInt(edpp_ptls[i].offset);
                EdFileWrite(debtab[edpp_ptls[i].type]->id, sizeof(debtab[edpp_ptls[i].type]->id));
                EdFileWriteInt(edpp_ptls[i].trigger_type);
                EdFileWriteInt(edpp_ptls[i].trigger_id);
                EdFileWriteFloat(edpp_ptls[i].trigger_var);
                EdFileWriteShort(edpp_ptls[i].refrotz);
                EdFileWriteShort(edpp_ptls[i].refroty);
                EdFileWriteFloat(edpp_ptls[i].refoff);
                EdFileWriteFloat(edpp_ptls[i].refbounce);
                EdFileWriteShort(edpp_ptls[i].group_id);
            }
        }
    } else {
        EdFileWriteInt(0);
    }

    return EdFileClose() != 0;
}

/* Checks the memory card save limit for .eff files, saves all effects and instances under mcfilename, and shows a status message (guess on format string at 0x00479f38). */
void cbMemCardSaveEffects(EdMenu *menu) {
    char filename[256];

    sceMcGetDir(0, 0, "*.eff", 0, 10, mcdir);
    sceMcSync(0, NULL, &mcresult);
    if (mcresult >= 8) {
        ShowMessageMenu(menu, "Too Many Effects Saves", 0);
    } else {
        sprintf(filename, "%s.eff", mcfilename); /* guess: string at 0x00479f38 */
        if (edppMemCardSaveEffects(filename, 2) != 0) {
            ShowMessageMenu(menu, "Saved OK", 0x8000c000);
        } else {
            ShowMessageMenu(menu, "File Save Error", 0);
        }
    }
}

/* Checks the memory card save limit for .eft files, saves the active effect list types under mcfilename, and shows a status message (guess on format string at 0x00479f68). */
void cbMemCardSaveEffectTypes(EdMenu *menu) {
    char filename[256];

    sceMcGetDir(0, 0, "*.eft", 0, 10, mcdir);
    sceMcSync(0, NULL, &mcresult);
    if (mcresult >= 8) {
        ShowMessageMenu(menu, "Too Many Effect Type Saves", 0);
    } else {
        sprintf(filename, "%s.eft", mcfilename); /* guess: string at 0x00479f68 */
        if (edppMemCardSaveEffects(filename, edpp_effect_list) != 0) {
            ShowMessageMenu(menu, "Saved OK", 0x8000c000);
        } else {
            ShowMessageMenu(menu, "File Save Error", 0);
        }
    }
}

/* Deserializes a single particle effect definition from a memory card file into info according to version and listid. */
void MemCardLoadSingleEffectType(debinftype *info, int version, char listid) {
    NUVEC dummy;
    int i;

    EdFileRead(info->id, sizeof(info->id));
    info->listid = EdFileReadChar();
    if (listid != 2) {
        info->listid = listid;
    }

    info->generate = EdFileReadShort();
    info->debnum = EdFileReadShort();
    info->ival_offset = EdFileReadShort();
    info->ival_on = EdFileReadShort();
    info->ival_on_ran = EdFileReadShort();
    info->ival_off = EdFileReadShort();
    info->ival_off_ran = EdFileReadShort();
    info->gensort = EdFileReadChar();
    info->gencode = EdFileReadChar();
    info->mat = EdFileReadChar();
    info->efftab = EdFileReadChar();
    info->radius = EdFileReadFloat();
    info->cuton = EdFileReadFloat();
    info->cutoff = EdFileReadFloat();

    if (version < 10) {
        info->drawcutoff = 0.0f;
    } else {
        info->drawcutoff = EdFileReadFloat();
    }

    info->emitmag = EdFileReadFloat();
    EdFileRead(&info->variable_emit, sizeof(NUVEC));
    if (version < 18) {
        EdFileRead(&dummy, sizeof(NUVEC));
    }
    EdFileRead(&info->variable_start, sizeof(NUVEC));
    if (version < 18) {
        EdFileRead(&dummy, sizeof(NUVEC));
    }

    if ((version == 18 || version == 19) && info->gensort == 6) {
        info->variable_emit.z *= 2.0f;
        info->variable_start.z *= 2.0f;
    }

    info->rsx = EdFileReadFloat();
    info->rsy = EdFileReadFloat();
    info->rsz = EdFileReadFloat();
    info->osx = EdFileReadFloat();
    info->osy = EdFileReadFloat();
    info->osz = EdFileReadFloat();
    info->rvx = EdFileReadFloat();
    info->rvy = EdFileReadFloat();
    info->rvz = EdFileReadFloat();
    info->ovx = EdFileReadFloat();
    info->ovy = EdFileReadFloat();
    info->ovz = EdFileReadFloat();
    info->grav = EdFileReadFloat();
    info->etime = EdFileReadFloat();
    info->uw = EdFileReadShort();
    info->frames = EdFileReadChar();
    info->rate = EdFileReadChar();
    info->uvanim = EdFileReadFloat();
    info->jibxfreq = EdFileReadFloat();
    info->jibxamp = EdFileReadFloat();
    info->jibyfreq = EdFileReadFloat();
    info->jibyamp = EdFileReadFloat();

    for (i = 0; i < 8; i++) {
        EdFileRead(&info->colslot[i], sizeof(DEBRIS_COLOUR_SLOT));
    }
    for (i = 0; i < 8; i++) {
        EdFileRead(&info->alpslot[i], sizeof(DEBRIS_ALPHA_SLOT));
    }

    if (version < 21) {
        info->distortx = 0.125f;
        info->distorty = 0.125f;
    } else {
        info->distortx = EdFileReadFloat();
        info->distorty = EdFileReadFloat();
    }

    info->minsize = EdFileReadFloat();
    info->maxsize = EdFileReadFloat();

    for (i = 0; i < 8; i++) {
        EdFileRead(&info->wslot[i], sizeof(DEBRIS_WIDTH_SLOT));
    }
    for (i = 0; i < 8; i++) {
        EdFileRead(&info->hslot[i], sizeof(DEBRIS_HEIGHT_SLOT));
    }

    info->minrot = EdFileReadFloat();
    info->maxrot = EdFileReadFloat();

    for (i = 0; i < 8; i++) {
        EdFileRead(&info->rotslot[i], sizeof(DEBRIS_ROTATION_SLOT));
    }
    for (i = 0; i < 8; i++) {
        EdFileRead(&info->jibxslot[i], sizeof(DEBRIS_JIBBER_X_SLOT));
    }
    for (i = 0; i < 8; i++) {
        EdFileRead(&info->jibyslot[i], sizeof(DEBRIS_JIBBER_Y_SLOT));
    }

    info->u1 = EdFileReadFloat();
    info->v1 = EdFileReadFloat();
    info->u2 = EdFileReadFloat();
    info->v2 = EdFileReadFloat();

    for (i = 0; i < 8; i++) {
        EdFileRead(&info->sphereslot[i], sizeof(DEBRIS_COLLISION_SPHERE_SLOT));
    }
    info->numspheres = EdFileReadChar();

    if (version >= 17) {
        info->drawflag = EdFileReadChar();
    } else {
        info->drawflag = 0;
    }

    for (i = 0; i < 4; i++) {
        if (version >= 11) {
            EdFileRead(&info->sounds[i], sizeof(DEBRIS_SOUND));
        } else {
            info->sounds[i].id = -1;
            info->sounds[i].type = 0;
            info->sounds[i].delay = 0;
        }
    }

    if (version >= 16) {
        info->numghosts = EdFileReadInt();
        info->ghosttime = EdFileReadFloat();
    } else {
        info->numghosts = 0;
        info->ghosttime = 0.0f;
    }
}

/* Loads particle effect definitions (and instances when list is 1 or 2) from a memory card file. */
int edppMemCardLoadEffects(char *filename, char list) {
    int min_version = 14;
    int max_version = 21;
    int version;
    int ptl_count;
    int i;

    EdFileSetMedia(2);
    if (EdFileOpen(filename, NUFILE_READ) == 0) {
        return 0;
    }

    version = EdFileReadInt();
    if (version < min_version || version > max_version) {
        EdFileClose();
        return 0;
    }

    edpp_types_used = EdFileReadInt() + 1;
    for (i = 1; i < edpp_types_used; i++) {
        MemCardLoadSingleEffectType(&effecttypes[i], version, list);
    }

    for (i = edpp_types_used; i < EDPP_MAX_TYPES; i++) {
        effecttypes[i] = effecttypes[0];
    }

    for (i = 0; i < EDPP_MAX_TYPES; i++) {
        if (i < edpp_types_used) {
            debtab[i] = &effecttypes[i];
            UpdateTotalPtls(&effecttypes[i]);
        } else {
            debtab[i] = NULL;
        }
    }

    if (list == 1 || list == 2) {
        ParticleReset();
        ptl_count = EdFileReadInt();
        i = 0;
        if (ptl_count > EDPP_MAX_PTLS) {
            ptl_count = EDPP_MAX_PTLS;
        }

        while (i < ptl_count) {
            EdFileRead(&edpp_ptls[i].pos, sizeof(NUVEC));
            edpp_ptls[i].rotz = EdFileReadShort();
            edpp_ptls[i].roty = EdFileReadShort();
            edpp_ptls[i].emitrotz = EdFileReadShort();
            edpp_ptls[i].emitroty = EdFileReadShort();
            edpp_ptls[i].offset = EdFileReadInt();
            EdFileRead(edpp_ptls[i].name, sizeof(edpp_ptls[i].name));
            edpp_ptls[i].handle = i;
            edpp_ptls[i].type = LookupDebrisEffect(edpp_ptls[i].name);
            edpp_ptls[i].trigger_type = EdFileReadInt();
            edpp_ptls[i].trigger_id = EdFileReadInt();
            edpp_ptls[i].trigger_var = EdFileReadFloat();
            edpp_ptls[i].refrotz = EdFileReadShort();
            edpp_ptls[i].refroty = EdFileReadShort();
            edpp_ptls[i].refoff = EdFileReadFloat();
            edpp_ptls[i].refbounce = EdFileReadFloat();
            if (version >= 15) {
                edpp_ptls[i].group_id = EdFileReadShort();
            } else {
                edpp_ptls[i].group_id = 0;
            }
            i++;
        }
    }

    EdFileClose();

    for (i = 0; i < EDPP_MAX_TYPES; i++) {
        effecttypes[i].DmaDebTypePointer = NULL;
        effecttypes[i].variable_key = -1;
    }

    freeDmaDebType = 0;
    edppDetermineNearest(1.0f);
    return 1;
}

/* Clears all particle pages, loads the selected memory card effects file, restarts level effects, and shows a status message. */
void cbMemCardLoadEffects(EdMenu *menu, EdMenuItem *item) {
    char filename[256];
    int i;

    for (i = 0; i < 8; i++) {
        if (edpp_page_used[i] != 0) {
            edppClearPage(i);
        }
    }

    sprintf(filename, (char *)mcdir[item->id].EntryName);
    if (edppMemCardLoadEffects(filename, 2) != 0) {
        edppRestartAllEffectsInLevel();
        ShowMessageMenu(menu, "Loaded OK", 0x8000c000);
    } else {
        ShowMessageMenu(menu, "File Load Error", 0);
    }
}

/* Lists .eff files on the memory card and opens the load effects submenu (guess on 16-byte item style contents). */
void cbMemCardLoadEffectsMenu(EdMenu *menu, EdMenuItem *item) {
    EdItemStyle style = { { 1, 2, 3, 4 } }; /* guess: 16-byte local constant at 0x00479678 */
    int i;

    sceMcGetDir(0, 0, "*.eff", 0, 10, mcdir);
    sceMcSync(0, NULL, &mcresult);
    if (mcresult > 0) {
        loadeffectsmenu = eduiMenuCreate(70, 70, 180, 250, app_fnt,
                                         cbMemCardCancelLoadEffectsMenu, "Load Effects");
        if (loadeffectsmenu != NULL) {
            for (i = 0; i < mcresult; i++) {
                eduiMenuAddItem(loadeffectsmenu,
                                eduiItemSelCreate(i, &style, 0, 0, cbMemCardLoadEffects,
                                                  (char *)mcdir[i].EntryName));
            }
            eduiMenuAttach(menu, loadeffectsmenu);
            loadeffectsmenu->x = menu->x + 10;
            loadeffectsmenu->y = menu->y + 40;
        }
    }
}

/* Appends version-14 particle effect definitions from a memory card file into the remaining effect type slots. */
int edppMemCardMergeEffects(char *filename, char list) {
    int min_version = 14;
    int max_version = 14;
    int version;
    int count;
    int i;

    EdFileSetMedia(2);
    if (EdFileOpen(filename, NUFILE_READ) == 0) {
        return 0;
    }

    version = EdFileReadInt();
    if (version < min_version || version > max_version) {
        return 0;
    }

    count = EdFileReadInt();
    if (edpp_types_used + count > EDPP_MAX_TYPES) {
        count = EDPP_MAX_TYPES - edpp_types_used;
    }

    for (i = edpp_types_used; i < edpp_types_used + count; i++) {
        MemCardLoadSingleEffectType(&effecttypes[i], version, list);
    }

    for (i = edpp_types_used + count; i < EDPP_MAX_TYPES; i++) {
        effecttypes[i] = effecttypes[0];
    }

    for (i = edpp_types_used; i < edpp_types_used + count; i++) {
        debtab[i] = &effecttypes[i];
    }

    edpp_types_used += count;
    EdFileClose();

    for (i = 0; i < EDPP_MAX_TYPES; i++) {
        effecttypes[i].DmaDebTypePointer = NULL;
    }

    freeDmaDebType = 0;
    return 1;
}

/* Merges the selected memory card effect type file into the active effect list and shows a status message. */
void cbMemCardMergeEffects(EdMenu *menu, EdMenuItem *item) {
    char filename[256];

    sprintf(filename, (char *)mcdir[item->id].EntryName);
    if (edppMemCardMergeEffects(filename, edpp_effect_list) != 0) {
        ShowMessageMenu(menu, "Merged OK", 0x8000c000);
    } else {
        ShowMessageMenu(menu, "File Load Error", 0);
    }
}

/* Lists .eft files on the memory card and opens the merge effects submenu (guess on 16-byte item style contents). */
void cbMemCardMergeEffectsMenu(EdMenu *menu, EdMenuItem *item) {
    EdItemStyle style = { { 1, 2, 3, 4 } }; /* guess: 16-byte local constant at 0x00479678 */
    int i;

    sceMcGetDir(0, 0, "*.eft", 0, 10, mcdir);
    sceMcSync(0, NULL, &mcresult);
    if (mcresult > 0) {
        mergeeffectsmenu = eduiMenuCreate(70, 70, 180, 250, app_fnt,
                                          cbMemCardCancelMergeEffectsMenu, "Merge Effects");
        if (mergeeffectsmenu != NULL) {
            for (i = 0; i < mcresult; i++) {
                eduiMenuAddItem(mergeeffectsmenu,
                                eduiItemSelCreate(i, &style, 0, 0, cbMemCardMergeEffects,
                                                  (char *)mcdir[i].EntryName));
            }
            eduiMenuAttach(menu, mergeeffectsmenu);
            mergeeffectsmenu->x = menu->x + 10;
            mergeeffectsmenu->y = menu->y + 40;
        }
    }
}

/* Deletes the selected memory card effects file, closes the delete submenu, and attaches a status message to its parent menu. */
void cbMemCardDeleteEffects(EdMenu *menu, EdMenuItem *item) {
    EdMenu *detached = NULL;

    sceMcDelete(0, 0, (char *)mcdir[item->id].EntryName);
    sceMcSync(0, NULL, &mcresult);

    if (menu->attached != NULL) {
        detached = menu->attached;
        eduiMenuDetach(menu);
    }

    if (menu->cancel_cb != NULL) {
        menu->cancel_cb(menu, detached);
    }

    if (mcresult < 0) {
        ShowMessageMenu(detached, "File Delete Error", 0);
    } else {
        ShowMessageMenu(detached, "File Delete OK", 0x8000c000);
    }
}

/* Lists .eff files on the memory card and opens the delete effects submenu (guess on 16-byte item style contents). */
void cbMemCardDeleteEffectsMenu(EdMenu *menu, EdMenuItem *item) {
    EdItemStyle style = { { 1, 2, 3, 4 } }; /* guess: 16-byte local constant at 0x00479678 */
    int i;

    sceMcGetDir(0, 0, "*.eff", 0, 10, mcdir);
    sceMcSync(0, NULL, &mcresult);
    if (mcresult > 0) {
        deleteeffectsmenu = eduiMenuCreate(70, 70, 180, 250, app_fnt,
                                           cbMemCardCancelDeleteEffectsMenu, "Delete Effects");
        if (deleteeffectsmenu != NULL) {
            for (i = 0; i < mcresult; i++) {
                eduiMenuAddItem(deleteeffectsmenu,
                                eduiItemSelCreate(i, &style, 0, 0, cbMemCardDeleteEffects,
                                                  (char *)mcdir[i].EntryName));
            }
            eduiMenuAttach(menu, deleteeffectsmenu);
            deleteeffectsmenu->x = menu->x + 10;
            deleteeffectsmenu->y = menu->y + 40;
        }
    }
}

/* Prepares the memory card /ParticleData directory and opens the memory card submenu (guess on short path/wildcard strings and 16-byte item style contents). */
void cbMemCardMenu(EdMenu *menu, EdMenuItem *item) {
    EdItemStyle style = { { 0x80000000, 0x80000000, 0x80000000, 0x80000000 } }; /* guess: 16-byte local constant at 0x00479678 */

    sceMcGetInfo(0, 0, &mctype, &mcfree, &mcformat);
    sceMcSync(0, NULL, &mcresult);
    if (mcformat == 0) {
        sceMcFormat(0, 0);
        sceMcSync(0, NULL, &mcresult);
        sceMcGetInfo(0, 0, &mctype, &mcfree, &mcformat);
        sceMcSync(0, NULL, &mcresult);
    }

    sceMcChdir(0, 0, "/", NULL); /* guess: string at 0x00479fe8 */
    sceMcSync(0, NULL, &mcresult);
    sceMcGetDir(0, 0, "ParticleData", 0, 10, mcdir);
    sceMcSync(0, NULL, &mcresult);
    if (mcresult == 0) {
        sceMcMkdir(0, 0, "ParticleData");
        sceMcSync(0, NULL, &mcresult);
    }

    sceMcChdir(0, 0, "/ParticleData", NULL);
    sceMcSync(0, NULL, &mcresult);
    sceMcGetDir(0, 0, "*", 0, 10, mcdir); /* guess: string at 0x0047a010 */
    sceMcSync(0, NULL, &mcresult);

    memcardmenu = eduiMenuCreate(70, 70, 270, 250, app_fnt, cbCancelMemCardMenu, "Memory Card");
    if (memcardmenu != NULL) {
        eduiMenuAddItem(memcardmenu,
                        eduiItemSelCreate(1, &style, 0, 0, cbChangeFileNameMenu, "File Name..."));
        eduiMenuAddItem(memcardmenu,
                        eduiItemSelCreate(1, &style, 0, 0, cbMemCardSaveEffects, "Save All Effects"));
        eduiMenuAddItem(memcardmenu,
                        eduiItemSelCreate(1, &style, 0, 0, cbMemCardLoadEffectsMenu, "Load All Effects..."));

        if (edpp_effect_list == 0) {
            eduiMenuAddItem(memcardmenu,
                            eduiItemSelCreate(1, &style, 0, 0, cbMemCardSaveEffectTypes, "Save General Effect Types"));
            eduiMenuAddItem(memcardmenu,
                            eduiItemSelCreate(1, &style, 0, 0, cbMemCardMergeEffectsMenu, "Merge Effect Types > General..."));
        } else if (edpp_effect_list == 1) {
            eduiMenuAddItem(memcardmenu,
                            eduiItemSelCreate(1, &style, 0, 0, cbMemCardSaveEffectTypes, "Save Level Effect Types"));
            eduiMenuAddItem(memcardmenu,
                            eduiItemSelCreate(1, &style, 0, 0, cbMemCardMergeEffectsMenu, "Merge Effect Types > Level..."));
        } else if (edpp_effect_list == 5) {
            eduiMenuAddItem(memcardmenu,
                            eduiItemSelCreate(1, &style, 0, 0, cbMemCardSaveEffectTypes, "Save Char Effect Types"));
            eduiMenuAddItem(memcardmenu,
                            eduiItemSelCreate(1, &style, 0, 0, cbMemCardMergeEffectsMenu, "Merge Effect Types > Char..."));
        }

        eduiMenuAddItem(memcardmenu,
                        eduiItemSelCreate(1, &style, 0, 0, cbMemCardDeleteEffectsMenu, "Delete Effects..."));
        eduiMenuAddItem(memcardmenu,
                        eduiItemSelCreate(1, &style, 0, 0, cbMemCardEraseConfirm, "Erase Card"));

        eduiMenuAttach(menu, memcardmenu);
        memcardmenu->x = menu->x + 10;
        memcardmenu->y = menu->y + 40;
    }
}

/* Opens and attaches the clipboard submenu to cut, paste, or empty the particle effect clipboard (guess on 16-byte item style contents). */
void edptlcbClipboardMenu(EdMenu *menu, EdMenuItem *item) {
    EdItemStyle style = { { 0x80000000, 0x80000000, 0x80000000, 0x80000000 } }; /* guess: 16-byte local constant at 0x00479678 */
    char text[64];
    char list_name[32];
    debinftype *info;

    if (edpp_create_type != -1) {
        info = debtab[edpp_create_type];
        ptlclipmenu = eduiMenuCreate(70, 70, 300, 250, app_fnt,
                                     edptlcbCancelClipboardMenu, "Clipboard Menu");
        if (ptlclipmenu != NULL) {
            if (edpp_effect_list == 0) {
                sprintf(list_name, "General List");
            } else if (edpp_effect_list == 1) {
                sprintf(list_name, "Level List");
            } else if (edpp_effect_list == 5) {
                sprintf(list_name, "Char List");
            }

            if (edptl_clipboard_entry != -1) {
                sprintf(text, "Paste %s into %s", debtab[edptl_clipboard_entry]->id, list_name);
                eduiMenuAddItem(ptlclipmenu,
                                eduiItemSelCreate(1, &style, 0, 0, edptlcbPasteClipboard, text));
                eduiMenuAddItem(ptlclipmenu,
                                eduiItemSelCreate(1, &style, 0, 0, edptlcbEmptyClipboard, "Empty Clipboard"));
            } else {
                sprintf(text, "Cut %s from %s", info->id, list_name);
                eduiMenuAddItem(ptlclipmenu,
                                eduiItemSelCreate(1, &style, 0, 0, edptlcbCutClipboard, text));
            }

            eduiMenuAttach(menu, ptlclipmenu);
            ptlclipmenu->x = menu->x + 10;
            ptlclipmenu->y = menu->y + 40;
        }
    }
}

/* Opens and attaches the particle data management submenu (guess on 16-byte item style contents). */
void cbPtlDataMenu(EdMenu *menu, EdMenuItem *item) {
    EdItemStyle style = { { 0x80000000, 0x80000000, 0x80000000, 0x80000000 } }; /* 16-byte local constant at 0x00479678 */
    EdItemStyle disabled_style = { { 0x80808080, 0x80808080, 0x80808080, 0x80808080 } }; /* guess: 16-byte local constant at 0x0047a1b8 */

    ptldatamenu = eduiMenuCreate(70, 70, 180, 250, app_fnt, cbPtlCancelDataMenu, "Data Menu");
    if (ptldatamenu != NULL) {
        eduiMenuAddItem(ptldatamenu,
                        eduiItemSelCreate(1, &style, 0, 0, cbChangeNameMenu, "Type Name..."));

        if (edpp_create_type != -1) {
            eduiMenuAddItem(ptldatamenu,
                            eduiItemSelCreate(1, &style, 0, 0, cbPtlDeleteEffect, "Delete Effect"));
            eduiMenuAddItem(ptldatamenu,
                            eduiItemSelCreate(1, &style, 0, 0, cbPtlCopyEffect, "Copy Effect"));
        }

        if (edpp_effect_list == 0) {
            eduiMenuAddItem(ptldatamenu,
                            eduiItemSelCreate(1, &style, 0, 0, cbFileSaveEffects, "Save General list"));
        } else if (edpp_effect_list == 1) {
            eduiMenuAddItem(ptldatamenu,
                            eduiItemSelCreate(1, &style, 0, 0, cbFileSaveEffects, "Save Level list"));
        } else if (edpp_effect_list == 5) {
            eduiMenuAddItem(ptldatamenu,
                            eduiItemSelCreate(1, &style, 0, 0, cbFileSaveEffects, "Save Char list"));
        }

        eduiMenuAddItem(ptldatamenu,
                        eduiItemSelCreate(1, &style, 0, 0, cbFileLoadEffects, "Load all from file"));
        eduiMenuAddItem(ptldatamenu,
                        eduiItemSelCreate(1, &disabled_style, 0, 0, NULL, "Mem Card..."));

        if (edpp_create_type != -1) {
            eduiMenuAddItem(ptldatamenu,
                            eduiItemSelCreate(1, &style, 0, 0, edptlcbClipboardMenu, "Clipboard..."));
        }

        eduiMenuAttach(menu, ptldatamenu);
        ptldatamenu->x = menu->x + 10;
        ptldatamenu->y = menu->y + 40;
    }
}

/* Opens and attaches the emitter settings submenu for the nearest emitter's effect type (guess on 16-byte item style contents). */
void cbPtlEmitMenu(EdMenu *menu, EdMenuItem *item) {
    EdItemStyle style = { { 0x80000000, 0x80000000, 0x80000000, 0x80000000 } }; /* 16-byte local constant at 0x00479678 */
    EdItemStyle disabled_style = { { 0x80808080, 0x80808080, 0x80808080, 0x80808080 } }; /* guess: 16-byte local constant at 0x0047a1b8 */
    debinftype *info;

    if (edpp_nearest != -1 && edpp_ptls[edpp_nearest].handle != EDPP_HANDLE_FREE) {
        info = debtab[debkeydata[edpp_ptls[edpp_nearest].handle].type];
        ptlemitmenu = eduiMenuCreate(70, 70, 180, 300, app_fnt, cbPtlCancelEmitMenu, "Emitter Settings");
        if (ptlemitmenu != NULL) {
            eduiMenuAddItem(ptlemitmenu,
                            eduiItemSelCreate(1, &style, 0, 0, cbPtlEmitVelMenu, "Emitter Vel..."));
            eduiMenuAddItem(ptlemitmenu,
                            eduiItemSelCreate(1, &style, 0, 0, cbPtlGravMenu, "Gravity..."));

            if (info->gensort == 0 || info->gensort == 8 || info->gensort == 9 || info->gensort == 10) {
                eduiMenuAddItem(ptlemitmenu,
                                eduiItemSelCreate(1, &style, 0, 0, cbPtlVarStartMenu, "Random Start..."));
            } else if (info->gensort == 6 || info->gensort == 7 || info->gensort == 11) {
                eduiMenuAddItem(ptlemitmenu,
                                eduiItemSelCreate(1, &style, 0, 0, cbPtlVarStartMenu, "Base Emit Vector..."));
            }

            eduiMenuAddItem(ptlemitmenu,
                            eduiItemSelCreate(1, &style, 0, 0, cbPtlVarEmitMenu, "Emitter Variation..."));
            eduiMenuAddItem(ptlemitmenu,
                            eduiItemSelCreate(1, &style, 0, 0, cbChangeGenRateMenu, "Gen Rate..."));
            eduiMenuAddItem(ptlemitmenu,
                            eduiItemSelCreate(1, &style, 0, 0, cbChangeETimeMenu, "Particle Life..."));
            eduiMenuAddItem(ptlemitmenu,
                            eduiItemSelCreate(1, &style, 0, 0, cbPtlEmitTimeMenu, "Emitter Timing..."));
            eduiMenuAddItem(ptlemitmenu,
                            eduiItemSelCreate(1, &style, 0, 0, cbPtlCutOffMenu, "CutOff/On Radii..."));

            if (info->gensort == 0 || info->gensort == 6 || info->gensort == 7 || info->gensort == 8) {
                eduiMenuAddItem(ptlemitmenu,
                                eduiItemSelCreate(1, &style, 0, 0, edptlcbGhostMenu, "Particle Ghosts..."));
            } else {
                eduiMenuAddItem(ptlemitmenu,
                                eduiItemSelCreate(1, &disabled_style, 0, 0, NULL, "Particle Ghosts..."));
            }
        }

        eduiMenuAttach(menu, ptlemitmenu);
        ptlemitmenu->x = menu->x + 10;
        ptlemitmenu->y = menu->y + 40;
    }
}

/* Opens and attaches the generator sort type submenu for the nearest emitter's effect type (guess on 16-byte item style contents). */
void cbPtlGSortMenu(EdMenu *menu, EdMenuItem *item) {
    EdItemStyle style = { { 0x80000000, 0x80000000, 0x80000000, 0x80000000 } }; /* guess: 16-byte local constant at 0x00479678 */
    debinftype *info;

    if (edpp_nearest != -1 && edpp_ptls[edpp_nearest].handle != EDPP_HANDLE_FREE) {
        info = debtab[debkeydata[edpp_ptls[edpp_nearest].handle].type];
        ptlgsortmenu = eduiMenuCreate(70, 70, 180, 250, app_fnt, cbPtlCancelGSortMenu, "GenSort Type");
        if (ptlgsortmenu != NULL) {
            eduiMenuAddItem(ptlgsortmenu,
                            eduiItemCheckCreate(0, &style, info->gensort == 0, 1, cbPtlSelGSort, "Normal"));

            if (info->mat == 7) {
                eduiMenuAddItem(ptlgsortmenu,
                                eduiItemSelCreate(6, &edgrey, 0, 0, NULL, "Radial"));
                eduiMenuAddItem(ptlgsortmenu,
                                eduiItemSelCreate(7, &edgrey, 0, 0, NULL, "Radial Rotor"));
                eduiMenuAddItem(ptlgsortmenu,
                                eduiItemSelCreate(8, &edgrey, 0, 0, NULL, "Spheroid"));
                eduiMenuAddItem(ptlgsortmenu,
                                eduiItemSelCreate(9, &edgrey, 0, 0, NULL, "BounceY"));
                eduiMenuAddItem(ptlgsortmenu,
                                eduiItemSelCreate(10, &edgrey, 0, 0, NULL, "BounceXZ"));
                eduiMenuAddItem(ptlgsortmenu,
                                eduiItemSelCreate(11, &edgrey, 0, 0, NULL, "Improved Radial"));
            } else {
                eduiMenuAddItem(ptlgsortmenu,
                                eduiItemCheckCreate(6, &style, info->gensort == 6, 1, cbPtlSelGSort, "Radial"));
                eduiMenuAddItem(ptlgsortmenu,
                                eduiItemCheckCreate(7, &style, info->gensort == 7, 1, cbPtlSelGSort, "Radial Rotor"));
                eduiMenuAddItem(ptlgsortmenu,
                                eduiItemCheckCreate(8, &style, info->gensort == 8, 1, cbPtlSelGSort, "Spheroid"));
                eduiMenuAddItem(ptlgsortmenu,
                                eduiItemCheckCreate(9, &style, info->gensort == 9, 1, cbPtlSelGSort, "BounceY"));
                eduiMenuAddItem(ptlgsortmenu,
                                eduiItemCheckCreate(10, &style, info->gensort == 10, 1, cbPtlSelGSort, "BounceXZ"));
                eduiMenuAddItem(ptlgsortmenu,
                                eduiItemCheckCreate(11, &style, info->gensort == 11, 1, cbPtlSelGSort, "Improved Radial"));
            }
        }

        eduiMenuAttach(menu, ptlgsortmenu);
        ptlgsortmenu->x = menu->x + 10;
        ptlgsortmenu->y = menu->y + 40;
    }
}

/* Frees all active particle emitter handles, marks them for reactivation, and restarts all level effects. */
void edptlcbResetParticles(EdMenu *menu, EdMenuItem *item) {
    int i;

    for (i = 0; i < EDPP_MAX_PTLS; i++) {
        if (edpp_ptls[i].handle != EDPP_HANDLE_FREE) {
            DebFreeInstantly(&edpp_ptls[i].handle);
            edpp_ptls[i].handle = i;
        }
    }

    edppRestartAllEffectsInLevel();
}

/* Initializes particle editor materials, emitter/page tables, state globals, and the GenCode and Options menus (guess on 16-byte item style constant). */
void edppInit(void) {
    EdItemStyle style = { { 0x80000000, 0x80000000, 0x80000000, 0x80000000 } }; /* guess: 16-byte local constant at 0x00479678 */
    int i;

    edpp_first_time_this_level = 1;

    edpp_mtl = NuMtlCreate(1);
    edpp_mtl->attrib.cull = 2;
    edpp_mtl->attrib.zmode = 0;
    edpp_mtl->attrib.alpha = 0;
    edpp_mtl->diffuse.r = 0.5f;
    edpp_mtl->diffuse.g = 0.5f;
    edpp_mtl->diffuse.b = 0.5f;
    edpp_mtl->alpha = 1.0f;
    NuMtlUpdate(edpp_mtl);

    edpp_boxmtl = NuMtlCreate(1);
    edpp_boxmtl->diffuse.r = 0.5f;
    edpp_boxmtl->diffuse.g = 0.5f;
    edpp_boxmtl->diffuse.b = 0.5f;
    edpp_boxmtl->alpha = 1.0f;
    edpp_boxmtl->attrib.cull = 2;
    edpp_boxmtl->attrib.zmode = 3;
    edpp_boxmtl->attrib.alpha = 0;
    NuMtlUpdate(edpp_boxmtl);

    for (i = 0; i < EDPP_MAX_PTLS; i++) {
        edpp_ptls[i].handle = EDPP_HANDLE_FREE;
    }

    for (i = 0; i < 8; i++) {
        edpp_page_used[i] = 0;
    }

    edpp_instances_used = 0;
    edpp_nearest = -1;
    edpp_curr = -1;
    edpp_create_type = -1;
    edpp_effect_list = 0;
    edpp_emitrotz = 0;
    edpp_emitroty = 0;

    ptlgcodemenu = eduiMenuCreate(70, 70, 180, 250, app_fnt, NULL, "GenCode Type");
    if (ptlgcodemenu != NULL) {
        eduiMenuAddItem(ptlgcodemenu, eduiItemCheckCreate(1, &style, 0, 1, cbPtlSelGCode, "None"));
        eduiMenuAddItem(ptlgcodemenu, eduiItemCheckCreate(2, &style, 0, 1, cbPtlSelGCode, "Pos"));
        eduiMenuAddItem(ptlgcodemenu, eduiItemCheckCreate(3, &style, 0, 1, cbPtlSelGCode, "PosRev"));
        eduiMenuAddItem(ptlgcodemenu, eduiItemCheckCreate(4, &style, 0, 1, cbPtlSelGCode, "Splash"));
        eduiMenuAddItem(ptlgcodemenu, eduiItemCheckCreate(5, &style, 0, 1, cbPtlSelGCode, "AshRock"));
        eduiMenuAddItem(ptlgcodemenu, eduiItemCheckCreate(6, &style, 0, 1, cbPtlSelGCode, "PosRevTree"));
        eduiMenuAddItem(ptlgcodemenu, eduiItemCheckCreate(7, &style, 0, 1, cbPtlSelGCode, "PosAll"));
    }

    ptloptmenu = eduiMenuCreate(70, 70, 250, 300, app_fnt, cbPtlCancel, "Options");
    if (ptloptmenu != NULL) {
        eduiMenuAddItem(ptloptmenu, eduiItemSelCreate(1, &style, 0, 0, cbEffectListMenu, "Effect List..."));
        eduiMenuAddItem(ptloptmenu, eduiItemSelCreate(1, &style, 0, 0, cbPtlTypeMenu, "Particle Type..."));
        eduiMenuAddItem(ptloptmenu, eduiItemSelCreate(1, &style, 0, 0, cbPtlDataMenu, "Data Menu..."));
        eduiMenuAddItem(ptloptmenu, eduiItemSelCreate(1, &style, 0, 0, cbPtlGSortMenu, "GenSort Type..."));
        eduiMenuAddItem(ptloptmenu, eduiItemSelCreate(1, &style, 0, 0, cbPtlColMenu, "Particle Colour..."));
        eduiMenuAddItem(ptloptmenu, eduiItemSelCreate(1, &style, 0, 0, cbPtlTextureMenu, "Particle Texture..."));
        eduiMenuAddItem(ptloptmenu, eduiItemSelCreate(1, &style, 0, 0, cbPtlEmitMenu, "Emitter Settings..."));
        eduiMenuAddItem(ptloptmenu, eduiItemSelCreate(1, &style, 0, 0, cbPtlSizeMenu, "Particle Size..."));
        eduiMenuAddItem(ptloptmenu, eduiItemSelCreate(1, &style, 0, 0, cbPtlRotMenu, "Particle Rotation..."));
        eduiMenuAddItem(ptloptmenu, eduiItemSelCreate(1, &style, 0, 0, cbPtlJibMenu, "Particle Jibber..."));
        eduiMenuAddItem(ptloptmenu, eduiItemSelCreate(1, &style, 0, 0, edptlcbBounceMenu, "Particle Bounces..."));
        eduiMenuAddItem(ptloptmenu, eduiItemSelCreate(1, &style, 0, 0, edptlcbSoundsMenu, "Attached Sounds..."));
        eduiMenuAddItem(ptloptmenu, eduiItemSelCreate(1, &style, 0, 0, cbPtlCollMenu, "Collision Spheres..."));
        eduiMenuAddItem(ptloptmenu, eduiItemSelCreate(1, &style, 0, 0, cbPtlSScaleMenu, "Super Scale..."));
        eduiMenuAddItem(ptloptmenu, eduiItemSelCreate(1, &style, 0, 0, edptlcbDpadModeMenu, "Dpad Mode..."));
        eduiMenuAddItem(ptloptmenu, eduiItemSelCreate(1, &style, 0, 0, edptlcbSwitchMenu, "Switch Menu..."));
        eduiMenuAddItem(ptloptmenu, eduiItemSelCreate(1, &style, 0, 0, edptlcbGroupMenu, "Render Settings..."));
        eduiMenuAddItem(ptloptmenu, eduiItemSelCreate(1, &style, 0, 0, edptlcbPageMenu, "Test Page Menu..."));
        eduiMenuAddItem(ptloptmenu, eduiItemSelCreate(1, &style, 0, 0, edptlcbResetParticles, "Reset Particles"));
        eduiMenuAddItem(ptloptmenu, eduiItemToggleCreate(1, &style, 0, 1, cbPtlSnapToggle, "Snap"));
        eduiMenuAddItem(ptloptmenu, eduiItemSelCreate(1, &style, 0, 0, edptlcbJumpToGameLocation, "Jump To Game Location"));
    }
}

/* Destroys the particle editor's option and generator-code menus. */
void edppClose(void) {
    eduiMenuDestroy(ptloptmenu);
    eduiMenuDestroy(ptlgcodemenu);
}

/* Resets all particle emitter slots, page usage flags, and the active instance counter. */
void ParticleReset(void) {
    int i;

    for (i = 0; i < EDPP_MAX_PTLS; i++) {
        edpp_ptls[i].handle = EDPP_HANDLE_FREE;
    }

    for (i = 0; i < 8; i++) {
        edpp_page_used[i] = 0;
    }

    edpp_instances_used = 0;
}

/* Frees and clears all active and shelved particle emitter instances. */
void edppDestroyAllParticles(void) {
    int i;

    for (i = 0; i < EDPP_MAX_PTLS; i++) {
        if (edpp_ptls[i].handle != EDPP_HANDLE_FREE) {
            if (edpp_ptls[i].handle != EDPP_HANDLE_SHELVED) {
                DebFreeInstantly(&edpp_ptls[i].handle);
            }
            edpp_ptls[i].handle = EDPP_HANDLE_FREE;
            edpp_instances_used--;
        }
    }
}

/* Clears all non-default debris effect type slots and resets the type count to 1. */
void edppDestroyAllEffects(void) {
    int i;

    for (i = 1; i < EDPP_MAX_TYPES; i++) {
        debtab[i] = NULL;
    }

    edpp_types_used = 1;
}

/* Frees active debris handles for all emitters on page and marks them shelved. */
void edppStopPage(char page) {
    int i;

    for (i = 0; i < EDPP_MAX_PTLS; i++) {
        if (edpp_ptls[i].page_id == page) {
            if (edpp_ptls[i].handle != EDPP_HANDLE_FREE &&
                edpp_ptls[i].handle != EDPP_HANDLE_SHELVED) {
                DebFreeInstantly(&edpp_ptls[i].handle);
                edpp_ptls[i].handle = EDPP_HANDLE_SHELVED;
            }
        }
    }
}

/* Destroys particle emitter instance idx and decrements the active instance count. */
void edppPtlDestroy(int idx) {
    if (edpp_ptls[idx].handle != EDPP_HANDLE_FREE) {
        if (edpp_ptls[idx].handle != EDPP_HANDLE_SHELVED) {
            DebFreeInstantly(&edpp_ptls[idx].handle);
        }
        edpp_ptls[idx].handle = EDPP_HANDLE_FREE;
        edpp_instances_used--;
    }
}

/* Creates and attaches a message popup menu to menu, using green text when type == 1 (guess on 16-byte item style constant). */
void CreateMessageMenu(EdMenu *menu, char *message, int type) {
    EdItemStyle col = { { 0x800000c0, 0x800000c0, 0x800000c0, 0x800000c0 } }; /* guess: 16-byte constant at 0x004796c8 */

    if (type == 1) {
        col.col[0] = 0x8000c000;
    }

    messagemenu = eduiMenuCreate(70, 70, 180, 250, app_fnt, cbCancelMessageMenu, "Message");
    if (messagemenu != NULL) {
        eduiMenuAddItem(messagemenu, eduiItemSelCreate(1, &col, 0, 0, NULL, message));
        eduiMenuAttach(menu, messagemenu);
        messagemenu->x = menu->x + 10;
        messagemenu->y = menu->y + 40;
    }
}

/* Frees the active debris handle of particle emitter instance idx and marks it shelved. */
void edppPtlShelve(int idx) {
    if (edpp_ptls[idx].handle != EDPP_HANDLE_FREE &&
        edpp_ptls[idx].handle != EDPP_HANDLE_SHELVED) {
        DebFreeInstantly(&edpp_ptls[idx].handle);
        edpp_ptls[idx].handle = EDPP_HANDLE_SHELVED;
    }
}

/* Clears every currently used particle page. */
void edppDestroyAllPages(void) {
    int i;

    for (i = 0; i < 8; i++) {
        if (edpp_page_used[i] != 0) {
            edppClearPage(i);
        }
    }
}

/* Clears the multiple-copy emitter selection count and Y rotation offset. */
void edppMultipleCopyClear(void) {
    edpp_copy_source_count = 0;
    edpp_copyroty = 0;
}

/* Advances the particle editor frame, processing either the active menu or editor input, and returns non-zero when Start is pressed. */
int edppProc(NUPAD *pad) {
    int ret;

    edptl_count += 5;
    if (edpp_active_menu != NULL) {
        eduiMenuProcess(edpp_active_menu, pad);
        ret = 0;
    } else {
        edppDoInput(pad);
        edppDetermineNearest(1.0f);
        if ((pad->paddata_db & SCE_PADstart) != 0) {
            ret = 1;
        } else {
            ret = 0;
        }
    }

    return ret;
}

/* Sets the X-axis distortion of the nearest emitter's effect type from a slider item. */
void edptlcbChangeDistortX(EdMenu *menu, EdSliderItem *item) {
    debinftype *info;

    if (edpp_nearest != -1 && edpp_ptls[edpp_nearest].handle != EDPP_HANDLE_FREE) {
        info = debtab[debkeydata[edpp_ptls[edpp_nearest].handle].type];
        info->distortx = item->value;
    }
}

/* Sets the Y-axis distortion of the nearest emitter's effect type from a slider item. */
void edptlcbChangeDistortY(EdMenu *menu, EdSliderItem *item) {
    debinftype *info;

    if (edpp_nearest != -1 && edpp_ptls[edpp_nearest].handle != EDPP_HANDLE_FREE) {
        info = debtab[debkeydata[edpp_ptls[edpp_nearest].handle].type];
        info->distorty = item->value;
    }
}

/* Sets the gravity of the nearest emitter's effect type and its DMA particle header from a slider item. */
void cbPtlChangeGrav(EdMenu *menu, EdSliderItem *item) {
    debinftype *info;

    if (edpp_nearest != -1 && edpp_ptls[edpp_nearest].handle != EDPP_HANDLE_FREE) {
        info = debtab[debkeydata[edpp_ptls[edpp_nearest].handle].type];
        info->grav = item->value;
        info->DmaDebTypePointer->grav = item->value;
    }
}

/* Opens and attaches the text-picker submenu to rename the current debris effect type (guess on 16-byte item style contents). */
void cbChangeNameMenu(EdMenu *menu, EdMenuItem *item) {
    EdItemStyle style = { { 0x80000000, 0x80000000, 0x80000000, 0x80000000 } }; /* guess: 16-byte local constant at 0x00479678 */
    debinftype *info;

    if (edpp_create_type != -1) {
        info = debtab[edpp_create_type];
        namemenu = eduiMenuCreate(70, 70, 180, 250, app_fnt, cbCancelChangeNameMenu, "Type Name");
        if (namemenu != NULL) {
            eduiMenuAddItem(namemenu, eduiItemTextPickCreate(0, &style, cbChangeName, "Type Name"));
            strcpy(edui_last_item->text, info->id);
            edui_last_item->max_len = 15;
            eduiMenuAttach(menu, namemenu);
            namemenu->x = menu->x + 10;
            namemenu->y = menu->y + 40;
        }
    }
}

/* Deletes the particle effect stored in the clipboard and clears the clipboard entry. */
void edptlcbEmptyClipboard(EdMenu *menu, EdMenuItem *item) {
    int prev_type;

    prev_type = edpp_create_type;
    edpp_create_type = edptl_clipboard_entry;
    cbPtlDeleteEffect(menu);
    edpp_create_type = prev_type;
    edptl_clipboard_entry = -1;
}

/* Moves the clipboard effect into the current effect list, clears the clipboard, and closes the menu. */
void edptlcbPasteClipboard(EdMenu *menu, EdMenuItem *item) {
    EdMenu *detached = NULL;

    debtab[edptl_clipboard_entry]->listid = edpp_effect_list;
    edptl_clipboard_entry = -1;

    if (menu->attached != NULL) {
        detached = menu->attached;
        eduiMenuDetach(menu);
    }

    if (menu->cancel_cb != NULL) {
        menu->cancel_cb(menu, detached);
    }
}

/* Moves the current effect type to the clipboard list (4), records it in the clipboard, and closes the menu. */
void edptlcbCutClipboard(EdMenu *menu, EdMenuItem *item) {
    EdMenu *detached = NULL;

    debtab[edpp_create_type]->listid = 4;
    edptl_clipboard_entry = edpp_create_type;

    if (menu->attached != NULL) {
        detached = menu->attached;
        eduiMenuDetach(menu);
    }

    if (menu->cancel_cb != NULL) {
        menu->cancel_cb(menu, detached);
    }
}

/* Updates the reflection plane offset of the nearest emitter and its active debris instance from a slider item. */
void edptlcbApplyBounceOffset(EdMenu *menu, EdSliderItem *item) {
    debkeydatatype *keydata;

    if (edpp_nearest != -1 && edpp_ptls[edpp_nearest].handle != EDPP_HANDLE_FREE) {
        edpp_ptls[edpp_nearest].refoff = item->value;
        keydata = &debkeydata[edpp_ptls[edpp_nearest].handle];
        keydata->refoff = item->value;
    }
}

/* Updates the reflection bounce factor of the nearest emitter and its active debris instance from a slider item. */
void edptlcbApplyBounceFactor(EdMenu *menu, EdSliderItem *item) {
    debkeydatatype *keydata;

    if (edpp_nearest != -1 && edpp_ptls[edpp_nearest].handle != EDPP_HANDLE_FREE) {
        edpp_ptls[edpp_nearest].refbounce = item->value;
        keydata = &debkeydata[edpp_ptls[edpp_nearest].handle];
        keydata->refbounce = item->value;
    }
}

/* Sets the ghost separation time of the nearest emitter's effect type from a slider item. */
void edptlcbApplyGhostTime(EdMenu *menu, EdSliderItem *item) {
    debinftype *info;

    if (edpp_nearest != -1 && edpp_ptls[edpp_nearest].handle != EDPP_HANDLE_FREE) {
        info = debtab[debkeydata[edpp_ptls[edpp_nearest].handle].type];
        info->ghosttime = item->value;
    }
}

/* Sets the emitter velocity magnitude of the nearest emitter's effect type from a slider item. */
void cbPtlChangeEmitVel(EdMenu *menu, EdSliderItem *item) {
    debinftype *info;

    if (edpp_nearest != -1 && edpp_ptls[edpp_nearest].handle != EDPP_HANDLE_FREE) {
        info = debtab[debkeydata[edpp_ptls[edpp_nearest].handle].type];
        info->emitmag = item->value;
    }
}

/* Updates the X emit or start variance of the nearest emitter's effect type from a slider item. */
void cbPtlChangeX(EdMenu *menu, EdSliderItem *item) {
    debinftype *info;

    if (edpp_nearest != -1 && edpp_ptls[edpp_nearest].handle != EDPP_HANDLE_FREE) {
        info = debtab[debkeydata[edpp_ptls[edpp_nearest].handle].type];
        if (menu != NULL) {
            if (menu == ptlvaremitmenu) {
                info->variable_emit.x = item->value;
            } else if (menu == ptlvarstartmenu) {
                info->variable_start.x = item->value;
            }
        }
    }
}

/* Sets the cutoff radius of the nearest emitter's effect type, clamping cuton down to match. */
void cbPtlChangeCutOff(EdMenu *menu, EdSliderItem *item) {
    debinftype *info;

    if (edpp_nearest != -1 && edpp_ptls[edpp_nearest].handle != EDPP_HANDLE_FREE) {
        info = debtab[debkeydata[edpp_ptls[edpp_nearest].handle].type];
        info->cutoff = item->value;
        if (info->cutoff < info->cuton) {
            info->cuton = info->cutoff;
        }
    }
}

/* Sets the cuton radius of the nearest emitter's effect type, raising cutoff to match. */
void cbPtlChangeCutOn(EdMenu *menu, EdSliderItem *item) {
    debinftype *info;

    if (edpp_nearest != -1 && edpp_ptls[edpp_nearest].handle != EDPP_HANDLE_FREE) {
        info = debtab[debkeydata[edpp_ptls[edpp_nearest].handle].type];
        info->cuton = item->value;
        if (info->cuton > info->cutoff) {
            info->cutoff = info->cuton;
        }
    }
}

/* Sets the draw cutoff radius of the nearest emitter's effect type from a slider item. */
void cbPtlChangeDrawCutOff(EdMenu *menu, EdSliderItem *item) {
    debinftype *info;

    if (edpp_nearest != -1 && edpp_ptls[edpp_nearest].handle != EDPP_HANDLE_FREE) {
        info = debtab[debkeydata[edpp_ptls[edpp_nearest].handle].type];
        info->drawcutoff = item->value;
    }
}

/* Destroys and clears the generation-rate submenu. */
void cbCancelChangeGenRateMenu(EdMenu *menu) {
    eduiMenuDestroy(changegenratemenu);
    changegenratemenu = NULL;
}

/* Destroys and clears the particle-lifetime submenu. */
void cbCancelChangeETimeMenu(EdMenu *menu) {
    eduiMenuDestroy(etimemenu);
    etimemenu = NULL;
}

/* Selects the particle effect type from item->id, destroys the type submenu, and closes the active menu. */
void cbPtlSelType(EdMenu *menu, EdMenuItem *item) {
    eduiMenuDetach(menu);
    eduiMenuDestroy(menu);
    ptltypemenu = NULL;
    edpp_active_menu = NULL;
    edpp_create_type = item->id;
}

/* Sets the generator code of the nearest emitter's effect type and updates its active instance callback. */
void cbPtlSelGCode(EdMenu *menu, EdMenuItem *item) {
    debinftype *info;

    eduiMenuDetach(menu);
    edpp_active_menu = NULL;

    if (edpp_nearest != -1 && edpp_ptls[edpp_nearest].handle != EDPP_HANDLE_FREE) {
        info = debtab[debkeydata[edpp_ptls[edpp_nearest].handle].type];
        info->gencode = item->id - 1;
        debkeydata[edpp_ptls[edpp_nearest].handle].gencode = gencodetab[item->id - 1];
    }
}

/* Destroys and clears the message popup menu. */
void cbCancelMessageMenu(EdMenu *menu) {
    eduiMenuDestroy(messagemenu);
    messagemenu = NULL;
}

/* Switches the active effect list, picks the first effect type in that list, and detaches/notifies the menu. */
void cbSelEffectList(EdMenu *menu, EdMenuItem *item) {
    EdMenu *detached = NULL;
    int i;

    if (item->id != edpp_effect_list) {
        edpp_effect_list = item->id;
        edpp_create_type = -1;
        for (i = 1; i < EDPP_MAX_TYPES; i++) {
            if (debtab[i] != NULL && debtab[i]->listid == edpp_effect_list) {
                edpp_create_type = i;
                break;
            }
        }
    }

    if (menu->attached != NULL) {
        detached = menu->attached;
        eduiMenuDetach(menu);
    }

    if (menu->cancel_cb != NULL) {
        menu->cancel_cb(menu, detached);
    }
}

/* Destroys and clears the effect list submenu. */
void cbCancelEffectListMenu(EdMenu *menu) {
    eduiMenuDestroy(effectlistmenu);
    effectlistmenu = NULL;
}

/* Sets the trigger switch type on the nearest emitter and its active debris instance, and destroys the switch-type submenu. */
void edptlcbSetSwitchType(EdMenu *menu, EdMenuItem *item) {
    eduiMenuDetach(menu);
    eduiMenuDestroy(menu);
    edptl_switchtype_menu = NULL;

    if (edpp_nearest != -1 && edpp_ptls[edpp_nearest].handle != EDPP_HANDLE_FREE) {
        edpp_ptls[edpp_nearest].trigger_type = item->id;
        debkeydata[edpp_ptls[edpp_nearest].handle].trigger_type = item->id;
    }
}

/* Sets the trigger switch ID on the nearest emitter and its active debris instance from a slider item. */
void edptlcbSetSwitchId(EdMenu *menu, EdSliderItem *item) {
    int id;

    if (edpp_nearest != -1 && edpp_ptls[edpp_nearest].handle != EDPP_HANDLE_FREE) {
        id = item->value;
        edpp_ptls[edpp_nearest].trigger_id = id;
        debkeydata[edpp_ptls[edpp_nearest].handle].trigger_id = id;
    }
}

/* Sets the trigger switch variable on the nearest emitter and its active debris instance from a slider item. */
void edptlcbSetSwitchVar(EdMenu *menu, EdSliderItem *item) {
    if (edpp_nearest != -1 && edpp_ptls[edpp_nearest].handle != EDPP_HANDLE_FREE) {
        edpp_ptls[edpp_nearest].trigger_var = item->value;
        debkeydata[edpp_ptls[edpp_nearest].handle].trigger_var = item->value;
    }
}

/* Destroys and clears the switch-type submenu. */
void edptlcbCancelSwitchTypeMenu(EdMenu *menu) {
    eduiMenuDestroy(edptl_switchtype_menu);
    edptl_switchtype_menu = NULL;
}

/* Destroys and clears the switch configuration submenu. */
void edptlcbCancelSwitchMenu(EdMenu *menu) {
    eduiMenuDestroy(edptl_switch_menu);
    edptl_switch_menu = NULL;
}

/* Sets the master debris render group from a slider item. */
void edptlcbSetMasterGroup(EdMenu *menu, EdSliderItem *item) {
    debris_render_group = item->value;
}

/* Sets the render group ID on the nearest emitter and its active debris instance from a slider item. */
void edptlcbSetGroup(EdMenu *menu, EdSliderItem *item) {
    int group_id;

    if (edpp_nearest != -1 && edpp_ptls[edpp_nearest].handle != EDPP_HANDLE_FREE) {
        group_id = item->value;
        edpp_ptls[edpp_nearest].group_id = group_id;
        debkeydata[edpp_ptls[edpp_nearest].handle].group_id = group_id;
    }
}

/* Sets the draw-order flag of the nearest emitter's effect type from a menu item. */
void edptlcbSetDrawflag(EdMenu *menu, EdMenuItem *item) {
    debinftype *info;

    if (edpp_nearest != -1 && edpp_ptls[edpp_nearest].handle != EDPP_HANDLE_FREE) {
        info = debtab[debkeydata[edpp_ptls[edpp_nearest].handle].type];
        info->drawflag = item->id;
    }
}

/* Destroys and clears the draw-flag submenu. */
void edptlcbCancelDrawflagMenu(EdMenu *menu) {
    eduiMenuDestroy(edptl_drawflag_menu);
    edptl_drawflag_menu = NULL;
}

/* Destroys and clears the render settings (group) submenu. */
void edptlcbCancelGroupMenu(EdMenu *menu) {
    eduiMenuDestroy(edptl_group_menu);
    edptl_group_menu = NULL;
}

/* Destroys and clears the test page submenu. */
void edptlcbCancelPageMenu(EdMenu *menu) {
    eduiMenuDestroy(edptl_page_menu);
    edptl_page_menu = NULL;
}

/* Sets the particle editor D-pad control mode from a menu item. */
void edptlcbSetDpadMode(EdMenu *menu, EdMenuItem *item) {
    edpp_dpad_mode = item->id;
}

/* Destroys and clears the D-pad mode submenu. */
void edptlcbCancelDpadModeMenu(EdMenu *menu) {
    eduiMenuDestroy(dpadmodemenu);
    dpadmodemenu = NULL;
}

/* Destroys and clears the particle effect type submenu. */
void cbPtlCancelTypeMenu(EdMenu *menu) {
    eduiMenuDestroy(ptltypemenu);
    ptltypemenu = NULL;
}

/* Destroys and clears the particle colour submenu and its gradient item pointers. */
void cbPtlCancelColMenu(EdMenu *menu) {
    eduiMenuDestroy(ptlcolmenu);
    ptlcolmenu = NULL;
    grad_item = NULL;
    grad_alpha_item = NULL;
}

/* Destroys and clears the particle jibber submenu and its slider item pointers. */
void cbPtlCancelJibMenu(EdMenu *menu) {
    eduiMenuDestroy(ptljibmenu);
    ptljibmenu = NULL;
    grad_jib_x_freq_item = NULL;
    grad_jib_x_amp_item = NULL;
    grad_jib_y_freq_item = NULL;
    grad_jib_y_amp_item = NULL;
}

/* Destroys and clears the particle bounce submenu. */
void edptlcbCancelBounceMenu(EdMenu *menu) {
    eduiMenuDestroy(edptl_bounce_menu);
    edptl_bounce_menu = NULL;
}

/* Destroys and clears the particle ghost submenu. */
void edptlcbCancelGhostMenu(EdMenu *menu) {
    eduiMenuDestroy(edptl_ghost_menu);
    edptl_ghost_menu = NULL;
}

/* Sets the number of collision spheres of the nearest emitter's effect type from a slider item. */
void cbChangeNumCollSpheres(EdMenu *menu, EdSliderItem *item) {
    debinftype *info;

    if (edpp_nearest != -1 && edpp_ptls[edpp_nearest].handle != EDPP_HANDLE_FREE) {
        info = debtab[debkeydata[edpp_ptls[edpp_nearest].handle].type];
        info->numspheres = item->value;
    }
}

/* Sets sound slot 0's sound ID on the nearest emitter's effect type from a slider item. */
void edptlcbQuickSetSoundID(EdMenu *menu, EdSliderItem *item) {
    debinftype *info;

    if (edpp_nearest != -1 && edpp_ptls[edpp_nearest].handle != EDPP_HANDLE_FREE) {
        info = debtab[debkeydata[edpp_ptls[edpp_nearest].handle].type];
        info->sounds[0].id = item->value;
    }
}

/* Sets the selected sound slot's sound ID (mapping 9999 to -1) on the nearest emitter's effect type and destroys the sound ID submenu. */
void edptlcbSetSoundID(EdMenu *menu, EdMenuItem *item) {
    debinftype *info;
    int slot;
    int sound_id;

    eduiMenuDetach(menu);
    eduiMenuDestroy(menu);
    edptl_soundid_menu = NULL;

    slot = item->id >> 16;
    sound_id = item->id - (slot << 16);
    if (sound_id == 9999) {
        sound_id = -1;
    }

    if (edpp_nearest != -1 && edpp_ptls[edpp_nearest].handle != EDPP_HANDLE_FREE) {
        info = debtab[debkeydata[edpp_ptls[edpp_nearest].handle].type];
        info->sounds[slot].id = sound_id;
    }
}

/* Sets the selected sound slot's control mode on the nearest emitter's effect type and destroys the sound control submenu. */
void edptlcbSetSoundControl(EdMenu *menu, EdMenuItem *item) {
    debinftype *info;
    int slot;
    int type;

    eduiMenuDetach(menu);
    eduiMenuDestroy(menu);
    edptl_soundcontrol_menu = NULL;

    slot = item->id >> 16;
    type = item->id - (slot << 16);

    if (edpp_nearest != -1 && edpp_ptls[edpp_nearest].handle != EDPP_HANDLE_FREE) {
        info = debtab[debkeydata[edpp_ptls[edpp_nearest].handle].type];
        info->sounds[slot].type = type;
    }
}

/* Sets the delay of the sound slot identified by item->id on the nearest emitter's effect type from a slider item. */
void edptlcbChangeSoundDelay(EdMenu *menu, EdSliderItem *item) {
    debinftype *info;

    if (edpp_nearest != -1 && edpp_ptls[edpp_nearest].handle != EDPP_HANDLE_FREE) {
        info = debtab[debkeydata[edpp_ptls[edpp_nearest].handle].type];
        info->sounds[item->id].delay = item->value;
    }
}

/* Destroys and clears the sound ID submenu. */
void edptlcbCancelSoundIDMenu(EdMenu *menu) {
    eduiMenuDestroy(edptl_soundid_menu);
    edptl_soundid_menu = NULL;
}

/* Destroys and clears the sound control submenu. */
void edptlcbCancelSoundControlMenu(EdMenu *menu) {
    eduiMenuDestroy(edptl_soundcontrol_menu);
    edptl_soundcontrol_menu = NULL;
}

/* Destroys and clears the per-sound configuration submenu. */
void edptlcbCancelSoundXMenu(EdMenu *menu) {
    eduiMenuDestroy(edptl_soundx_menu);
    edptl_soundx_menu = NULL;
}

/* Destroys and clears the attached-sounds submenu. */
void edptlcbCancelSoundsMenu(EdMenu *menu) {
    eduiMenuDestroy(edptl_sounds_menu);
    edptl_sounds_menu = NULL;
}

/* Destroys and clears the collision spheres submenu and its envelope item pointer. */
void cbPtlCancelCollMenu(EdMenu *menu) {
    eduiMenuDestroy(collmenu);
    collmenu = NULL;
    coll_env_item = NULL;
}

/* Destroys and clears the particle size submenu and its gradient and slider item pointers. */
void cbPtlCancelSizeMenu(EdMenu *menu) {
    eduiMenuDestroy(ptlsizemenu);
    ptlsizemenu = NULL;
    grad_size_w_item = NULL;
    grad_size_h_item = NULL;
    grad_size_min_item = NULL;
    grad_size_max_item = NULL;
}

/* Destroys and clears the particle rotation submenu and its gradient and slider item pointers. */
void cbPtlCancelRotMenu(EdMenu *menu) {
    eduiMenuDestroy(ptlrotmenu);
    ptlrotmenu = NULL;
    grad_rot_item = NULL;
    grad_rot_min_item = NULL;
    grad_rot_max_item = NULL;
}

/* Destroys and clears the cutoff/cuton radii submenu. */
void cbPtlCancelCutOffMenu(EdMenu *menu) {
    eduiMenuDestroy(ptlcutoffmenu);
    ptlcutoffmenu = NULL;
}

/* Destroys and clears the emitter variation submenu. */
void cbPtlCancelVarEmitMenu(EdMenu *menu) {
    eduiMenuDestroy(ptlvaremitmenu);
    ptlvaremitmenu = NULL;
}

/* Destroys and clears the random start / base emit vector submenu. */
void cbPtlCancelVarStartMenu(EdMenu *menu) {
    eduiMenuDestroy(ptlvarstartmenu);
    ptlvarstartmenu = NULL;
}

/* Sets the effect scaling factor from a slider item. */
void edptlcbSetScaleFactor(EdMenu *menu, EdSliderItem *item) {
    edpp_scale_factor = item->value;
}

/* Destroys and clears the scale-effect submenu. */
void edptlcbCancelScaleEffectMenu(EdMenu *menu) {
    eduiMenuDestroy(edptl_scaleeffect_menu);
    edptl_scaleeffect_menu = NULL;
}

/* Sets the global particle editor super-scale factor from a slider item. */
void cbPtlChangeSScale(EdMenu *menu, EdSliderItem *item) {
    superscale = item->value;
}

/* Destroys and clears the super-scale submenu. */
void cbPtlCancelSScaleMenu(EdMenu *menu) {
    eduiMenuDestroy(sscalemenu);
    sscalemenu = NULL;
}

/* Destroys and clears the texture UV selection submenu (if open) and the texture submenu. */
void cbPtlCancelTextureMenu(EdMenu *menu) {
    if (textureselectmenu != NULL) {
        eduiMenuDestroy(textureselectmenu);
        textureselectmenu = NULL;
    }

    eduiMenuDestroy(texturemenu);
    texturemenu = NULL;
}

/* Destroys and clears the emitter timing submenu. */
void cbPtlCancelEmitTimeMenu(EdMenu *menu) {
    eduiMenuDestroy(emittimemenu);
    emittimemenu = NULL;
}

/* Destroys and clears the emitter velocity submenu. */
void cbPtlCancelEmitVelMenu(EdMenu *menu) {
    eduiMenuDestroy(ptlemitvelmenu);
    ptlemitvelmenu = NULL;
}

/* Destroys and clears the gravity submenu. */
void cbPtlCancelGravMenu(EdMenu *menu) {
    eduiMenuDestroy(ptlgravmenu);
    ptlgravmenu = NULL;
}

/* Local helper matching the inlined confirmation menu creation in cbMemCardEraseConfirm (guess on helper name and 16-byte item style constant). */
static void ShowConfirmMenu(EdMenu *menu, char *title, void (*yes_cb)()) {
    EdItemStyle style = { { 0x80000000, 0x80000000, 0x80000000, 0x80000000 } }; /* guess: 16-byte local constant at 0x00479678 */

    confirmmenu = eduiMenuCreate(70, 70, 180, 250, app_fnt, cbCancelConfirmMenu, title);
    if (confirmmenu != NULL) {
        eduiMenuAddItem(confirmmenu, eduiItemSelCreate(1, &style, 0, 0, cbConfirmMenuNo, "No"));
        eduiMenuAddItem(confirmmenu, eduiItemSelCreate(1, &style, 0, 0, yes_cb, "Yes"));
        eduiMenuAttach(menu, confirmmenu);
        confirmmenu->x = menu->x + 10;
        confirmmenu->y = menu->y + 40;
    }
}

/* Opens and attaches a Yes/No confirmation submenu for erasing the memory card. */
void cbMemCardEraseConfirm(EdMenu *menu, EdMenuItem *item) {
    ShowConfirmMenu(menu, "Erase Card?", cbMemCardErase);
}

/* Opens and attaches the text-picker submenu to edit the memory card save file name (guess on 16-byte item style constant). */
void cbChangeFileNameMenu(EdMenu *menu, EdMenuItem *item) {
    EdItemStyle style = { { 0x80000000, 0x80000000, 0x80000000, 0x80000000 } }; /* guess: 16-byte local constant at 0x00479678 */

    filenamemenu = eduiMenuCreate(70, 70, 180, 250, app_fnt, cbCancelChangeFileNameMenu, "File Name");
    if (filenamemenu != NULL) {
        eduiMenuAddItem(filenamemenu, eduiItemTextPickCreate(0, &style, cbChangeFileName, "File Name"));
        strcpy(edui_last_item->text, mcfilename);
        eduiMenuAttach(menu, filenamemenu);
        filenamemenu->x = menu->x + 10;
        filenamemenu->y = menu->y + 40;
    }
}

/* Destroys and clears the memory card load effects submenu. */
void cbMemCardCancelLoadEffectsMenu(EdMenu *menu) {
    eduiMenuDestroy(loadeffectsmenu);
    loadeffectsmenu = NULL;
}

/* Destroys and clears the memory card merge effects submenu. */
void cbMemCardCancelMergeEffectsMenu(EdMenu *menu) {
    eduiMenuDestroy(mergeeffectsmenu);
    mergeeffectsmenu = NULL;
}

/* Destroys and clears the memory card delete effects submenu. */
void cbMemCardCancelDeleteEffectsMenu(EdMenu *menu) {
    eduiMenuDestroy(deleteeffectsmenu);
    deleteeffectsmenu = NULL;
}

/* Destroys and clears the memory card submenu. */
void cbCancelMemCardMenu(EdMenu *menu) {
    eduiMenuDestroy(memcardmenu);
    memcardmenu = NULL;
}

/* Destroys and clears the clipboard submenu. */
void edptlcbCancelClipboardMenu(EdMenu *menu) {
    eduiMenuDestroy(ptlclipmenu);
    ptlclipmenu = NULL;
}

/* Destroys and clears the particle data submenu. */
void cbPtlCancelDataMenu(EdMenu *menu) {
    eduiMenuDestroy(ptldatamenu);
    ptldatamenu = NULL;
}

/* Destroys and clears the emitter settings submenu. */
void cbPtlCancelEmitMenu(EdMenu *menu) {
    eduiMenuDestroy(ptlemitmenu);
    ptlemitmenu = NULL;
}

/* Destroys and clears the generator sort type submenu. */
void cbPtlCancelGSortMenu(EdMenu *menu) {
    eduiMenuDestroy(ptlgsortmenu);
    ptlgsortmenu = NULL;
}

/* Updates the camera snap setting from the toggle menu item's state flag. */
void cbPtlSnapToggle(EdMenu *menu, EdToggleItem *item) {
    edpp_snap_enabled = item->state;
}

/* Closes the active particle editor menu. */
void cbPtlCancel(EdMenu *menu) {
    edpp_active_menu = NULL;
}

/* Captures the entry position from the game location or global camera and places the editor camera on first entry. */
void edppEnter(void) {
    NUVEC default_pos;

    memset(&default_pos, 0, sizeof(NUVEC));
    if (edmainQueryLocVec() != NULL) {
        entry_position = *edmainQueryLocVec();
    } else {
        entry_position.x = global_camera.mtx._30;
        entry_position.y = global_camera.mtx._31;
        entry_position.z = global_camera.mtx._32;
    }

    if (edpp_first_time_this_level != 0) {
        if (edmainQueryLocVec() != NULL) {
            edcamSetPosAng(edmainQueryLocVec(), 0, 0);
        } else {
            edcamSetPosAng(&default_pos, 0, 0);
        }
        edpp_first_time_this_level = 0;
    }
}

/* Empty apply callback for the particle editor module. */
void edppApply(void) {
}

/* Detaches the confirmation menu and invokes its cancel callback. */
void cbConfirmMenuNo(EdMenu *menu, EdMenuItem *item) {
    EdMenu *detached = NULL;

    if (menu->attached != NULL) {
        detached = menu->attached;
        eduiMenuDetach(menu);
    }

    if (menu->cancel_cb != NULL) {
        menu->cancel_cb(menu, detached);
    }
}

/* Destroys and clears the confirmation submenu. */
void cbCancelConfirmMenu(EdMenu *menu) {
    eduiMenuDestroy(confirmmenu);
    confirmmenu = NULL;
}

/* Detaches the erase confirmation menu, invokes its cancel callback, and shows a test message popup. */
void cbMemCardErase(EdMenu *menu, EdMenuItem *item) {
    EdMenu *detached = NULL;

    if (menu->attached != NULL) {
        detached = menu->attached;
        eduiMenuDetach(menu);
    }

    if (menu->cancel_cb != NULL) {
        menu->cancel_cb(menu, detached);
    }

    CreateMessageMenu(detached, "Test message", 0);
}

/* Destroys and clears the file name submenu. */
void cbCancelChangeFileNameMenu(EdMenu *menu) {
    eduiMenuDestroy(filenamemenu);
    filenamemenu = NULL;
}
