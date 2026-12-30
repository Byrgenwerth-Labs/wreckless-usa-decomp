#include "nu2.h"

/* Memory card icon defaults used until saveloadInit sets the title and file names. */
static sceMcIconSys mciconsys = {
    "PS2D", 0, 32, 0, 64,
    { { 64, 64, 0, 0 }, { 64, 64, 0, 0 }, { 64, 0, 0, 0 }, { 64, 0, 0, 0 } },
    { { 1.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f, 0.0f } },
    { { 0 } }, { 0.5f, 0.5f, 0.5f, 0.0f },
    "", "null.ico", "null.ico", "null.ico"
};
char saveload_prodcode[64] = "BIGGUN-00001";
char saveload_directory[64] = "/BIGGUN-00001";
static int iconsize = 0;
void *iconbuff = NULL;
saveload_status_enum saveload_status = SAVELOAD_STATUS_NONE;
int saveload_error = 0;
int saveload_cardtype = -1;
int saveload_freespace = -1;
int saveload_cardformatted = -1;
int saveload_cardchanged = 0;
int saveload_savepresent = 0;
char fname[32] = "";
char dname[32] = "";
int saveload_slotid = 0;
void *saveload_data = NULL;
int saveload_datasize = 0;
char saveload_slotname[32] = "";
int saveload_handle = 0;

static sceMcTblGetDir mcdir[18] __attribute__((aligned(64)));
static int mctype;
static int mcfree;
static int mcformat;
static int mcresult;

/* Poll port zero for an inserted memory card. */
static inline int check_card_present(void)
{
    sceMcGetInfo(0, 0, NULL, NULL, NULL);
    sceMcSync(0, NULL, &mcresult);
    return mcresult > -10;
}

/* Finds the game's save directory on the memory card and returns its entry count, 0 if absent, or -1 on error. */
int saveloadGetDirectory(void)
{
    char search[32];

    if (!check_card_present()) {
        return -1;
    }

    sceMcChdir(0, 0, "/", NULL);
    sceMcSync(0, NULL, &mcresult);
    if (mcresult != 0) {
        return -1;
    }

    sprintf(fname, "%s", saveload_prodcode);
    sprintf(dname, "/%s", fname);
    sprintf(search, "%s*", fname);

    sceMcGetDir(0, 0, fname, 0, 18, mcdir);
    sceMcSync(0, NULL, &mcresult);
    if (mcresult == 0) {
        return 0;
    }

    sceMcChdir(0, 0, dname, NULL);
    sceMcSync(0, NULL, &mcresult);
    if (mcresult != 0) {
        return -1;
    }

    sceMcGetDir(0, 0, search, 0, 18, mcdir);
    sceMcSync(0, NULL, &mcresult);
    if (mcresult == 0) {
        return -1;
    }
    return mcresult;
}

/* Synchronously saves a buffer to the specified slot, creating the save directory and icon files if needed. */
int saveloadSaveSlot(int slot, void *buffer, int size)
{
    char slotname[32];
    int dir;
    int fd;

    if (slot >= 4) {
        return 0;
    }

    dir = saveloadGetDirectory();
    if (dir == -1) {
        return 0;
    }

    if (dir == 0) {
        int dirfd;
        void *iconbuf;

        sceMcChdir(0, 0, "/", NULL);
        sceMcSync(0, NULL, &mcresult);
        if (mcresult != 0) {
            return 0;
        }

        sceMcMkdir(0, 0, fname);
        sceMcSync(0, NULL, &mcresult);
        if (mcresult != 0) {
            return 0;
        }

        sceMcChdir(0, 0, dname, NULL);
        sceMcSync(0, NULL, &mcresult);
        if (mcresult != 0) {
            return 0;
        }

        sceMcOpen(0, 0, fname, SCE_CREAT);
        sceMcSync(0, NULL, &mcresult);
        dirfd = mcresult;
        sceMcWrite(dirfd, &dir, 4);
        sceMcSync(0, NULL, &mcresult);
        sceMcClose(dirfd);
        sceMcSync(0, NULL, &mcresult);

        sceMcOpen(0, 0, "icon.sys", SCE_CREAT);
        sceMcSync(0, NULL, &mcresult);
        dirfd = mcresult;
        sceMcWrite(dirfd, &mciconsys, sizeof(mciconsys));
        sceMcSync(0, NULL, &mcresult);
        sceMcClose(dirfd);
        sceMcSync(0, NULL, &mcresult);

        iconsize = NuFileSize((char *)mciconsys.FnameView);
        iconbuf = NuStreamGetOutputBuffer(0);
        iconsize = NuFileLoadBuffer((char *)mciconsys.FnameView, iconbuf, 0x7fffffff);

        sceMcOpen(0, 0, (char *)mciconsys.FnameView, SCE_CREAT);
        sceMcSync(0, NULL, &mcresult);
        dirfd = mcresult;
        sceMcWrite(dirfd, iconbuf, iconsize);
        sceMcSync(0, NULL, &mcresult);
        sceMcClose(dirfd);
        sceMcSync(0, NULL, &mcresult);

        NuRndrSwapStreamBuffers();
    }

    sprintf(slotname, "%sslot%02d", fname, slot);
    sceMcGetDir(0, 0, slotname, 0, 18, mcdir);
    sceMcSync(0, NULL, &mcresult);
    if (mcresult == 1) {
        sceMcDelete(0, 0, slotname);
        sceMcSync(0, NULL, &mcresult);
        if (mcresult != 0) {
            return 0;
        }
    }

    sceMcOpen(0, 0, slotname, SCE_CREAT);
    sceMcSync(0, NULL, &mcresult);
    fd = mcresult;
    if (fd < 0) {
        return 0;
    }

    sceMcWrite(fd, buffer, size);
    sceMcSync(0, NULL, &mcresult);
    if (mcresult < 0) {
        return 0;
    }

    sceMcClose(fd);
    sceMcSync(0, NULL, &mcresult);
    if (mcresult < 0) {
        return 0;
    }

    return 1;
}

/* Synchronously loads the specified save slot into the caller's buffer. */
int saveloadLoadSlot(int slot, void *buffer, int size)
{
    char slotname[32];
    int dir;
    int fd;

    if (slot >= 4) {
        return 0;
    }

    dir = saveloadGetDirectory();
    if (dir == -1 || dir == 0) {
        return 0;
    }

    sprintf(slotname, "%sslot%02d", fname, slot);
    sceMcGetDir(0, 0, slotname, 0, 18, mcdir);
    sceMcSync(0, NULL, &mcresult);
    if (mcresult != 1) {
        return 0;
    }

    sceMcOpen(0, 0, slotname, SCE_RDONLY);
    sceMcSync(0, NULL, &mcresult);
    fd = mcresult;
    if (fd < 0) {
        return 0;
    }

    sceMcRead(fd, buffer, size);
    sceMcSync(0, NULL, &mcresult);
    if (mcresult < 0) {
        return 0;
    }

    sceMcClose(fd);
    sceMcSync(0, NULL, &mcresult);
    if (mcresult < 0) {
        return 0;
    }

    return 1;
}

/* Synchronously deletes a save slot, removing the save directory if it was the last slot. */
int saveloadDeleteSlot(int slot)
{
    char slotname[32];
    int count;

    if (slot >= 4) {
        return 0;
    }

    count = saveloadGetDirectory();
    if (count == -1 || count == 0) {
        return 0;
    }

    sprintf(slotname, "%sslot%02d", fname, slot);
    sceMcGetDir(0, 0, slotname, 0, 18, mcdir);
    sceMcSync(0, NULL, &mcresult);
    if (mcresult != 1) {
        return 0;
    }

    sceMcDelete(0, 0, slotname);
    sceMcSync(0, NULL, &mcresult);
    if (mcresult < 0) {
        return 0;
    }

    if (count == 2) {
        sceMcDelete(0, 0, fname);
        sceMcSync(0, NULL, &mcresult);
        sceMcDelete(0, 0, "icon.sys");
        sceMcSync(0, NULL, &mcresult);
        sceMcDelete(0, 0, "crash.ico");
        sceMcSync(0, NULL, &mcresult);
        sceMcChdir(0, 0, "/", NULL);
        sceMcSync(0, NULL, &mcresult);
        sceMcDelete(0, 0, fname);
        sceMcSync(0, NULL, &mcresult);
    }

    return 1;
}

/* Advances the asynchronous memory card polling, format, read, write, and delete state machine each frame. */
void saveloadASCallEachFrame(void)
{
    static int freqcount = 0;
    char search[32];
    int result;
    int sync;

    if (saveload_status == SAVELOAD_STATUS_NONE) {
        sceMcGetInfo(0, 0, &saveload_cardtype, &saveload_freespace, &saveload_cardformatted);
        saveload_status = SAVELOAD_STATUS_FULLCHECK;
        return;
    }

    sync = sceMcSync(1, NULL, &result);
    if (sync == -1) {
        freqcount++;
        if (freqcount >= 5) {
            freqcount = 0;
            sceMcGetInfo(0, 0, NULL, NULL, NULL);
            saveload_status = SAVELOAD_STATUS_QUICKCHECK;
        }
        return;
    }
    if (sync == 0) {
        return;
    }

    switch (saveload_status) {
    case SAVELOAD_STATUS_QUICKCHECK:
        if (result == 0) {
            saveload_status = SAVELOAD_STATUS_READY;
            saveload_error = 0;
            saveload_cardchanged = 0;
        } else if (result == -1 || result == -2) {
            sceMcGetInfo(0, 0, &saveload_cardtype, &saveload_freespace, &saveload_cardformatted);
            saveload_status = SAVELOAD_STATUS_FULLCHECK;
            saveload_cardchanged = 1;
        } else {
            if (saveload_cardtype != -1) {
                saveload_cardchanged = 1;
            } else {
                saveload_cardchanged = 0;
            }
            saveload_cardtype = -1;
            saveload_freespace = -1;
            saveload_cardformatted = -1;
            saveload_savepresent = 0;
            saveload_status = SAVELOAD_STATUS_READY;
            saveload_error = 0;
        }
        break;

    case SAVELOAD_STATUS_FULLCHECK:
        if (result == 0) {
            saveload_error = 0;
            saveload_cardchanged = 0;
            saveload_savepresent = 0;
            if (saveload_cardtype == 2 && saveload_cardformatted != 0) {
                sceMcGetDir(0, 0, saveload_directory, 0, 18, mcdir);
                saveload_status = SAVELOAD_STATUS_DIRCHECK;
            } else {
                saveload_status = SAVELOAD_STATUS_READY;
            }
        } else if (result == -1 || result == -2) {
            sceMcGetInfo(0, 0, &saveload_cardtype, &saveload_freespace, &saveload_cardformatted);
            saveload_status = SAVELOAD_STATUS_FULLCHECK;
            saveload_cardchanged = 1;
        } else {
            saveload_cardtype = -1;
            saveload_freespace = -1;
            saveload_cardformatted = -1;
            saveload_savepresent = 0;
            saveload_status = SAVELOAD_STATUS_READY;
            saveload_cardchanged = 1;
        }
        break;

    case SAVELOAD_STATUS_DIRCHECK:
        saveload_status = SAVELOAD_STATUS_READY;
        if (result == 1) {
            saveload_savepresent = 1;
        } else {
            saveload_savepresent = 0;
        }
        break;

    case SAVELOAD_STATUS_FORMATTING:
        sceMcGetInfo(0, 0, &saveload_cardtype, &saveload_freespace, &saveload_cardformatted);
        saveload_status = SAVELOAD_STATUS_FULLCHECK;
        if (result == 0) {
            saveload_error = 0;
        } else {
            saveload_error = 1;
        }
        break;

    case SAVELOAD_STATUS_READ01:
        if (result == 0) {
            sceMcOpen(0, 0, saveload_slotname, SCE_RDONLY);
            saveload_status = SAVELOAD_STATUS_READ02;
        } else {
            saveload_status = SAVELOAD_STATUS_READY;
            saveload_error = 5;
        }
        break;

    case SAVELOAD_STATUS_READ02:
        if (result >= 0) {
            saveload_handle = result;
            sceMcRead(saveload_handle, saveload_data, saveload_datasize);
            saveload_status = SAVELOAD_STATUS_READ03;
        } else {
            saveload_status = SAVELOAD_STATUS_READY;
            saveload_error = 2;
        }
        break;

    case SAVELOAD_STATUS_READ03:
        if (result >= 0) {
            sceMcClose(saveload_handle);
            saveload_status = SAVELOAD_STATUS_READ04;
        } else {
            saveload_status = SAVELOAD_STATUS_READY;
            saveload_error = 2;
        }
        break;

    case SAVELOAD_STATUS_READ04:
        if (result == 0) {
            saveload_status = SAVELOAD_STATUS_READY;
            saveload_error = 0;
        } else {
            saveload_status = SAVELOAD_STATUS_READY;
            saveload_error = 2;
        }
        break;

    case SAVELOAD_STATUS_WRITE01:
        if (result == -4) {
            sceMcMkdir(0, 0, saveload_directory);
            saveload_status = SAVELOAD_STATUS_WRITEDIR01;
        } else if (result == 0) {
            sceMcGetDir(0, 0, saveload_prodcode, 0, 18, mcdir);
            saveload_status = SAVELOAD_STATUS_WRITE02;
        } else {
            saveload_status = SAVELOAD_STATUS_READY;
            saveload_error = 3;
        }
        break;

    case SAVELOAD_STATUS_WRITE02:
        if (result == 1) {
            sceMcOpen(0, 0, saveload_slotname, SCE_CREAT);
            saveload_status = SAVELOAD_STATUS_WRITE03;
        } else if (result == 0) {
            sceMcOpen(0, 0, (char *)mciconsys.FnameView, SCE_CREAT);
            saveload_status = SAVELOAD_STATUS_WRITEDIR03;
        } else {
            saveload_status = SAVELOAD_STATUS_READY;
            saveload_error = 3;
        }
        break;

    case SAVELOAD_STATUS_WRITE03:
        if (result >= 0) {
            saveload_handle = result;
            sceMcWrite(saveload_handle, saveload_data, saveload_datasize);
            saveload_status = SAVELOAD_STATUS_WRITE04;
        } else {
            saveload_status = SAVELOAD_STATUS_READY;
            saveload_error = 3;
        }
        break;

    case SAVELOAD_STATUS_WRITE04:
        if (result >= 0) {
            sceMcClose(saveload_handle);
            saveload_status = SAVELOAD_STATUS_WRITE05;
        } else {
            saveload_status = SAVELOAD_STATUS_READY;
            saveload_error = 3;
        }
        break;

    case SAVELOAD_STATUS_WRITE05:
        if (result == 0) {
            sceMcGetInfo(0, 0, &saveload_cardtype, &saveload_freespace, &saveload_cardformatted);
            saveload_status = SAVELOAD_STATUS_FULLCHECK;
            saveload_error = 0;
        } else {
            saveload_status = SAVELOAD_STATUS_READY;
            saveload_error = 3;
        }
        break;

    case SAVELOAD_STATUS_WRITEDIR01:
        if (result == 0) {
            sceMcChdir(0, 0, saveload_directory, NULL);
            saveload_status = SAVELOAD_STATUS_WRITEDIR02;
        } else {
            saveload_status = SAVELOAD_STATUS_READY;
            saveload_error = 3;
        }
        break;

    case SAVELOAD_STATUS_WRITEDIR02:
        if (result == 0) {
            sceMcOpen(0, 0, (char *)mciconsys.FnameView, SCE_CREAT);
            saveload_status = SAVELOAD_STATUS_WRITEDIR03;
        } else {
            saveload_status = SAVELOAD_STATUS_READY;
            saveload_error = 3;
        }
        break;

    case SAVELOAD_STATUS_WRITEDIR03:
        if (result >= 0) {
            saveload_handle = result;
            sceMcWrite(saveload_handle, iconbuff, iconsize);
            saveload_status = SAVELOAD_STATUS_WRITEDIR04;
        } else {
            saveload_status = SAVELOAD_STATUS_READY;
            saveload_error = 3;
        }
        break;

    case SAVELOAD_STATUS_WRITEDIR04:
        if (result >= 0) {
            sceMcClose(saveload_handle);
            saveload_status = SAVELOAD_STATUS_WRITEDIR04a;
        } else {
            saveload_status = SAVELOAD_STATUS_READY;
            saveload_error = 3;
        }
        break;

    case SAVELOAD_STATUS_WRITEDIR04a:
        if (result == 0) {
            sceMcOpen(0, 0, "icon.sys", SCE_CREAT);
            saveload_status = SAVELOAD_STATUS_WRITEDIR04b;
        } else {
            saveload_status = SAVELOAD_STATUS_READY;
            saveload_error = 3;
        }
        break;

    case SAVELOAD_STATUS_WRITEDIR04b:
        if (result >= 0) {
            saveload_handle = result;
            sceMcWrite(saveload_handle, &mciconsys, sizeof(mciconsys));
            saveload_status = SAVELOAD_STATUS_WRITEDIR04c;
        } else {
            saveload_status = SAVELOAD_STATUS_READY;
            saveload_error = 3;
        }
        break;

    case SAVELOAD_STATUS_WRITEDIR04c:
        if (result >= 0) {
            sceMcClose(saveload_handle);
            saveload_status = SAVELOAD_STATUS_WRITEDIR05;
        } else {
            saveload_status = SAVELOAD_STATUS_READY;
            saveload_error = 3;
        }
        break;

    case SAVELOAD_STATUS_WRITEDIR05:
        if (result == 0) {
            sceMcOpen(0, 0, saveload_prodcode, SCE_CREAT);
            saveload_status = SAVELOAD_STATUS_WRITEDIR06;
        } else {
            saveload_status = SAVELOAD_STATUS_READY;
            saveload_error = 3;
        }
        break;

    case SAVELOAD_STATUS_WRITEDIR06:
        if (result >= 0) {
            saveload_handle = result;
            sceMcWrite(saveload_handle, &saveload_handle, 4);
            saveload_status = SAVELOAD_STATUS_WRITEDIR07;
        } else {
            saveload_status = SAVELOAD_STATUS_READY;
            saveload_error = 3;
        }
        break;

    case SAVELOAD_STATUS_WRITEDIR07:
        if (result >= 0) {
            sceMcClose(saveload_handle);
            saveload_status = SAVELOAD_STATUS_WRITEDIR08;
        } else {
            saveload_status = SAVELOAD_STATUS_READY;
            saveload_error = 3;
        }
        break;

    case SAVELOAD_STATUS_WRITEDIR08:
        if (result >= 0) {
            sceMcOpen(0, 0, saveload_slotname, SCE_CREAT);
            saveload_status = SAVELOAD_STATUS_WRITE03;
        } else {
            saveload_status = SAVELOAD_STATUS_READY;
            saveload_error = 3;
        }
        break;

    case SAVELOAD_STATUS_DELETE01:
        if (result == 0) {
            sceMcDelete(0, 0, saveload_slotname);
            saveload_status = SAVELOAD_STATUS_DELETE02;
        } else {
            saveload_status = SAVELOAD_STATUS_READY;
            saveload_error = 4;
        }
        break;

    case SAVELOAD_STATUS_DELETE02:
        if (result == 0) {
            sprintf(search, "%sslot*", saveload_prodcode);
            sceMcGetDir(0, 0, search, 0, 18, mcdir);
            saveload_status = SAVELOAD_STATUS_DELETE03;
        } else {
            saveload_status = SAVELOAD_STATUS_READY;
            saveload_error = 4;
        }
        break;

    case SAVELOAD_STATUS_DELETE03:
        if (result > 0) {
            sceMcGetInfo(0, 0, &saveload_cardtype, &saveload_freespace, &saveload_cardformatted);
            saveload_status = SAVELOAD_STATUS_FULLCHECK;
            saveload_error = 0;
        } else if (result == 0) {
            sceMcDelete(0, 0, saveload_prodcode);
            saveload_status = SAVELOAD_STATUS_DELETE04;
        } else {
            saveload_status = SAVELOAD_STATUS_READY;
            saveload_error = 4;
        }
        break;

    case SAVELOAD_STATUS_DELETE04:
        if (result == 0) {
            sceMcDelete(0, 0, "icon.sys");
            saveload_status = SAVELOAD_STATUS_DELETE05;
        } else {
            saveload_status = SAVELOAD_STATUS_READY;
            saveload_error = 4;
        }
        break;

    case SAVELOAD_STATUS_DELETE05:
        if (result == 0) {
            sceMcDelete(0, 0, (char *)mciconsys.FnameView);
            saveload_status = SAVELOAD_STATUS_DELETE06;
        } else {
            saveload_status = SAVELOAD_STATUS_READY;
            saveload_error = 4;
        }
        break;

    case SAVELOAD_STATUS_DELETE06:
        if (result == 0) {
            sceMcChdir(0, 0, "/", NULL);
            saveload_status = SAVELOAD_STATUS_DELETE07;
        } else {
            saveload_status = SAVELOAD_STATUS_READY;
            saveload_error = 4;
        }
        break;

    case SAVELOAD_STATUS_DELETE07:
        if (result == 0) {
            sceMcDelete(0, 0, saveload_prodcode);
            saveload_status = SAVELOAD_STATUS_DELETE08;
        } else {
            saveload_status = SAVELOAD_STATUS_READY;
            saveload_error = 4;
        }
        break;

    case SAVELOAD_STATUS_DELETE08:
        if (result == 0) {
            sceMcGetInfo(0, 0, &saveload_cardtype, &saveload_freespace, &saveload_cardformatted);
            saveload_status = SAVELOAD_STATUS_FULLCHECK;
            saveload_error = 0;
        } else {
            saveload_status = SAVELOAD_STATUS_READY;
            saveload_error = 4;
        }
        break;
    }
}

/* Loads a memory card icon file into the caller-supplied buffer and records its size and pointer. */
int saveloadLoadIcon(char *filename, void *buffer)
{
    iconsize = NuFileSize(filename);
    iconbuff = buffer;
    NuFileLoadBuffer(filename, buffer, iconsize);
    return iconsize;
}

/* Synchronously checks whether a memory card is inserted in port 0, slot 0. */
int saveloadCheckCardPresent(void)
{
    return check_card_present();
}

/* Synchronously checks whether the inserted memory card is a PS2 memory card. */
int saveloadCheckCardType(void)
{
    sceMcGetInfo(0, 0, &mctype, NULL, NULL);
    sceMcSync(0, NULL, &mcresult);
    if (mcresult > -10 && mctype == 2) {
        return 1;
    }
    return 0;
}

/* Synchronously checks whether a formatted PS2 memory card is present. */
int saveloadCheckCardFormatted(void)
{
    sceMcGetInfo(0, 0, &mctype, NULL, &mcformat);
    sceMcSync(0, NULL, &mcresult);
    if (mcresult < -9) {
        return 0;
    }
    if (mctype != 2) {
        return 0;
    }
    if (mcformat != 1) {
        return 0;
    }
    return 1;
}

/* Synchronously checks free space in KB on a formatted PS2 card, or returns free KB if size <= 0. */
int saveloadCheckCardFreeSpace(int size)
{
    sceMcGetInfo(0, 0, &mctype, &mcfree, &mcformat);
    sceMcSync(0, NULL, &mcresult);
    if (mcresult < -9) {
        return 0;
    }
    if (mctype != 2) {
        return 0;
    }
    if (mcformat != 1) {
        return 0;
    }
    if (size <= 0) {
        return mcfree;
    }
    if (mcfree >= size) {
        return 1;
    }
    return 0;
}

/* Synchronously formats the memory card in port 0, slot 0 and returns 1 on success. */
int saveloadFormatCard(void)
{
    sceMcFormat(0, 0);
    sceMcSync(0, NULL, &mcresult);
    return mcresult == 0;
}

/* Synchronously unformats the memory card in port 0, slot 0 and returns 1 on success. */
int saveloadUnFormatCard(void)
{
    sceMcUnformat(0, 0);
    sceMcSync(0, NULL, &mcresult);
    return mcresult == 0;
}

/* Returns the number of save slots present in the save directory, or 0 if none or on error. */
int saveloadCheckSlotsUsed(void)
{
    int count;

    count = saveloadGetDirectory();
    if (count == -1 || count == 0) {
        return 0;
    }
    return count - 1;
}

/* Initializes the product code, save directory, icon filenames, title text, and title line-break offset. */
void saveloadInit(char *product, char *icon, char *title, unsigned short linebreak)
{
    if (product != NULL) {
        sprintf(saveload_prodcode, product);
        sprintf(saveload_directory, "/%s", product);
    }
    if (icon != NULL) {
        sprintf((char *)mciconsys.FnameView, icon);
        sprintf((char *)mciconsys.FnameCopy, icon);
        sprintf((char *)mciconsys.FnameDel, icon);
    }
    if (title != NULL) {
        memcpy(mciconsys.TitleName, title, sizeof(mciconsys.TitleName));
    }
    mciconsys.OffsLF = linebreak * 2;
}

/* Starts an asynchronous memory card format when the state machine is ready. */
void saveloadASFormat(void)
{
    if (saveload_status == SAVELOAD_STATUS_READY) {
        sceMcFormat(0, 0);
        saveload_status = SAVELOAD_STATUS_FORMATTING;
    }
}

/* Starts an asynchronous load of the specified save slot into the caller's buffer. */
void saveloadASLoad(int slot, void *buffer, int size)
{
    if (slot >= 4) {
        return;
    }

    saveload_slotid = slot;
    saveload_data = buffer;
    saveload_datasize = size;
    sprintf(saveload_slotname, "%sslot%02d", saveload_prodcode, slot);
    sceMcChdir(0, 0, saveload_directory, NULL);
    saveload_status = SAVELOAD_STATUS_READ01;
}

/* Starts an asynchronous save of the caller's buffer to the specified save slot. */
void saveloadASSave(int slot, void *buffer, int size)
{
    if (slot >= 4) {
        return;
    }

    saveload_slotid = slot;
    saveload_data = buffer;
    saveload_datasize = size;
    sprintf(saveload_slotname, "%sslot%02d", saveload_prodcode, slot);
    sceMcChdir(0, 0, saveload_directory, NULL);
    saveload_status = SAVELOAD_STATUS_WRITE01;
}

/* Starts an asynchronous deletion of the specified save slot. */
void saveloadASDelete(int slot)
{
    if (slot >= 4) {
        return;
    }

    saveload_slotid = slot;
    sprintf(saveload_slotname, "%sslot%02d", saveload_prodcode, slot);
    sceMcChdir(0, 0, saveload_directory, NULL);
    saveload_status = SAVELOAD_STATUS_DELETE01;
}
