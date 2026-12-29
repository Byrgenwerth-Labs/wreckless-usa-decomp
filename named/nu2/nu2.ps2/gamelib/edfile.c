#include "nu2.h"
#include "edfile.h"

int edfile_media;
NUFILE edfile_handle = -1;
int edfile_write_flag;
int edfile_mcresult;
char edfile_buffer[EDFILE_BUFFER_SIZE];
int edfile_lock[2];
int edfile_buffer_pointer;

/* Clears the editor file transfer buffer, lock state (guess), and buffer cursor. */
void EdFileResetBuffers(void) {
    memset(edfile_buffer, 0, EDFILE_BUFFER_SIZE);
    edfile_buffer_pointer = 0;
    edfile_lock[0] = edfile_lock[1] = 0;
}

/* Fills the transfer buffer from the active file or memory card handle. */
void EdFileFillBuffer(void) {
    if (edfile_handle != -1) {
        switch (edfile_media) {
        case EDFILE_MEDIA_NONE:
            break;
        case EDFILE_MEDIA_FILE:
            NuFileRead(edfile_handle, edfile_buffer, EDFILE_BUFFER_SIZE);
            edfile_buffer_pointer = 0;
            break;
        case EDFILE_MEDIA_MEMCARD:
            NuMcRead(edfile_handle, edfile_buffer, EDFILE_BUFFER_SIZE, 0);
            edfile_buffer_pointer = 0;
            break;
        }
    }
}

/* Writes any buffered bytes to the active file or memory card handle. */
void EdFileFlushBuffer(void) {
    if (edfile_handle != -1 && edfile_buffer_pointer != 0) {
        switch (edfile_media) {
        case EDFILE_MEDIA_NONE:
            break;
        case EDFILE_MEDIA_FILE:
            NuFileWrite(edfile_handle, edfile_buffer, edfile_buffer_pointer);
            edfile_buffer_pointer = 0;
            break;
        case EDFILE_MEDIA_MEMCARD:
            NuMcWrite(edfile_handle, edfile_buffer, edfile_buffer_pointer, 0);
            edfile_buffer_pointer = 0;
            break;
        }
    }
}

/* Opens a file on the currently selected media for reading or writing. */
int EdFileOpen(char *filename, NUFILEMODE mode) {
    if (edfile_handle != -1) {
        return 0;
    }

    EdFileResetBuffers();
    edfile_handle = -1;
    edfile_write_flag = 0;

    switch (edfile_media) {
    case EDFILE_MEDIA_NONE:
        break;
    case EDFILE_MEDIA_FILE:
        switch (mode) {
        case NUFILE_WRITE:
            edfile_write_flag = 1;
            edfile_handle = NuFileOpen(filename, NUFILE_WRITE);
            if (edfile_handle > 0) {
                return 1;
            }
            edfile_handle = -1;
            return 0;
        case NUFILE_READ:
            edfile_handle = NuFileOpen(filename, NUFILE_READ);
            if (edfile_handle > 0) {
                EdFileFillBuffer();
                return 1;
            }
            edfile_handle = -1;
            return 0;
        }
        break;

    case EDFILE_MEDIA_MEMCARD:
        switch (mode) {
        case NUFILE_WRITE:
            sceMcOpen(0, 0, filename, SCE_CREAT);
            sceMcSync(0, NULL, &edfile_mcresult);
            if (edfile_mcresult < 0) {
                return 0;
            }
            edfile_handle = edfile_mcresult;
            edfile_write_flag = 1;
            return 1;
        case NUFILE_READ:
            sceMcOpen(0, 0, filename, SCE_RDONLY);
            sceMcSync(0, NULL, &edfile_mcresult);
            if (edfile_mcresult < 0) {
                return 0;
            }
            edfile_handle = edfile_mcresult;
            EdFileFillBuffer();
            return 1;
        }
        break;
    }

    return 0;
}

/* Flushes any pending writes and closes the currently open editor file. */
int EdFileClose(void) {
    if (edfile_handle == -1) {
        return 0;
    }

    if (edfile_write_flag) {
        EdFileFlushBuffer();
    }

    switch (edfile_media) {
    case EDFILE_MEDIA_NONE:
        break;
    case EDFILE_MEDIA_FILE:
        NuFileClose(edfile_handle);
        edfile_media = EDFILE_MEDIA_NONE;
        edfile_handle = -1;
        return 1;
    case EDFILE_MEDIA_MEMCARD:
        sceMcClose(edfile_handle);
        sceMcSync(0, NULL, NULL);
        edfile_media = EDFILE_MEDIA_NONE;
        edfile_handle = -1;
        return 1;
    }

    return 0;
}

/* Writes a block of bytes into the editor file buffer, flushing full blocks. */
void EdFileWrite(void *data, int size) {
    char *src = (char *)data;

    while (size > 0) {
        int chunk = EDFILE_BUFFER_SIZE - edfile_buffer_pointer;
        if (chunk > size) {
            chunk = size;
        }
        memcpy(&edfile_buffer[edfile_buffer_pointer], src, chunk);
        src += chunk;
        size -= chunk;
        edfile_buffer_pointer += chunk;
        if (edfile_buffer_pointer == EDFILE_BUFFER_SIZE) {
            EdFileFlushBuffer();
        }
    }
}

/* Reads a block of bytes from the editor file buffer, refilling as needed. */
void EdFileRead(void *data, int size) {
    char *dst = (char *)data;

    while (size > 0) {
        int chunk = EDFILE_BUFFER_SIZE - edfile_buffer_pointer;
        if (chunk > size) {
            chunk = size;
        }
        memcpy(dst, &edfile_buffer[edfile_buffer_pointer], chunk);
        dst += chunk;
        size -= chunk;
        edfile_buffer_pointer += chunk;
        if (edfile_buffer_pointer == EDFILE_BUFFER_SIZE) {
            EdFileFillBuffer();
        }
    }
}

/* Reads a 32-bit float from the open editor file. */
float EdFileReadFloat(void) {
    float value;
    EdFileRead(&value, sizeof(float));
    return value;
}

/* Reads a 32-bit signed integer from the open editor file. */
int EdFileReadInt(void) {
    int value;
    EdFileRead(&value, sizeof(int));
    return value;
}

/* Reads a 32-bit unsigned integer from the open editor file. */
unsigned int EdFileReadUnsignedInt(void) {
    unsigned int value;
    EdFileRead(&value, sizeof(unsigned int));
    return value;
}

/* Reads a 16-bit signed integer from the open editor file. */
short EdFileReadShort(void) {
    short value;
    EdFileRead(&value, sizeof(short));
    return value;
}

/* Reads an 8-bit signed character from the open editor file. */
char EdFileReadChar(void) {
    char value;
    EdFileRead(&value, sizeof(char));
    return value;
}

/* Opens a memory card file, reads size bytes into buffer, and closes it. */
int EdFileReadMemCard(char *filename, int size, void *buffer) {
    edfile_media = EDFILE_MEDIA_MEMCARD;
    if (!EdFileOpen(filename, NUFILE_READ)) {
        return 0;
    }
    EdFileRead(buffer, size);
    return EdFileClose();
}

/* Sets the active media type used by subsequent EdFile operations. */
void EdFileSetMedia(int media) {
    edfile_media = media;
}

/* Writes a 32-bit float to the open editor file. */
void EdFileWriteFloat(float value) {
    EdFileWrite(&value, sizeof(float));
}

/* Writes a 32-bit signed integer to the open editor file. */
void EdFileWriteInt(int value) {
    EdFileWrite(&value, sizeof(int));
}

/* Writes a 32-bit unsigned integer to the open editor file. */
void EdFileWriteUnsignedInt(unsigned int value) {
    EdFileWrite(&value, sizeof(unsigned int));
}

/* Writes a 16-bit signed integer to the open editor file. */
void EdFileWriteShort(short value) {
    EdFileWrite(&value, sizeof(short));
}

/* Writes an 8-bit character to the open editor file. */
void EdFileWriteChar(char value) {
    EdFileWrite(&value, sizeof(char));
}

/* Opens a memory card file, writes size bytes from buffer, and closes it. */
int EdFileWriteMemCard(char *filename, int size, void *buffer) {
    EdFileSetMedia(EDFILE_MEDIA_MEMCARD);
    if (!EdFileOpen(filename, NUFILE_WRITE)) {
        return 0;
    }
    EdFileWrite(buffer, size);
    return EdFileClose();
}
