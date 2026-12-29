#include "nu2.h"

int old_line_pos;
nufpcomfn *fnInterpreterError;

/* Inlined helper matching NuGetChar (defined later in this file). */
static inline char nufpar_get_char(NUFPAR *fp)
{
    int start;
    int len;
    int bytes;

    start = 0;
    if (fp->buffend >= 0) {
        start = fp->buffend;
    }
    if (fp->cpos > fp->buffend) {
        if (fp->buffend + 1 >= fp->size) {
            return 0;
        }
        len = fp->size - start;
        if (len > 4096) {
            len = 4096;
        }
        bytes = NuFileRead(fp->fh, fp->fbuff, len);
        fp->buffstart = fp->buffend + 1;
        fp->buffend += bytes;
        if (bytes == 0) {
            return 0;
        }
    }
    return fp->fbuff[fp->cpos++ - fp->buffstart];
}

/* Reads the next non-empty, non-comment line into fp->lbuff and returns its length. */
int NuFParGetLine(NUFPAR *fp)
{
    int len;
    char c;
    int eol;

    len = 0;
    fp->line_pos = 0;
    fp->line_num++;
    while (1) {
        c = nufpar_get_char(fp);
        switch (c) {
        case '\0':
            fp->lbuff[len] = '\0';
            return len;
        case '\r':
            nufpar_get_char(fp);
            /* fall through */
        case '\n':
            if (len != 0) {
                fp->lbuff[len] = '\0';
                return len;
            }
            fp->line_num++;
            break;
        case ';':
            if (len == 0) {
                eol = 0;
                while (!eol) {
                    c = nufpar_get_char(fp);
                    switch (c) {
                    case '\0':
                        eol = 1;
                        break;
                    case '\r':
                        nufpar_get_char(fp);
                        /* fall through */
                    case '\n':
                        eol = 1;
                        break;
                    }
                }
                len = 0;
                fp->line_pos = 0;
                fp->line_num++;
                break;
            }
            /* fall through */
        default:
            fp->lbuff[len & 0xff] = c;
            len++;
            break;
        }
    }
}

/*
 * NuFParGetWord precedes NuFParGetInt and NuFParGetFloat so EE GCC 2.9 (-O3)
 * inlines it into both and defers the out-of-line copy to the end of the file,
 * matching the binary's address order.
 */

/* Extracts the next whitespace/comma-delimited (or quoted) word from fp->lbuff into fp->wbuff and returns its length. */
int NuFParGetWord(NUFPAR *fp)
{
    int len;
    int in_quotes;
    char c;

    len = 0;
    old_line_pos = fp->line_pos;
    in_quotes = 0;
    while (fp->lbuff[fp->line_pos & 0xff] != '\0') {
        c = fp->lbuff[fp->line_pos];
        switch (c) {
        case ' ':
        case '\t':
        case ',':
            if (!in_quotes) {
                if (len != 0) {
                    fp->wbuff[len & 0xff] = '\0';
                    return len;
                }
                break;
            }
            /* fall through */
        default:
            if (c == '"') {
                in_quotes = 1 - in_quotes;
            } else {
                fp->wbuff[len & 0xff] = c;
                len++;
            }
            break;
        }
        fp->line_pos++;
    }
    fp->wbuff[len & 0xff] = '\0';
    return len;
}

/* Restores fp->line_pos to the position recorded before the last NuFParGetWord call. */
void NuFParUnGetWord(NUFPAR *fp)
{
    fp->line_pos = old_line_pos;
}

/* Reads the next word from the current line and parses it as an integer, or returns 0 if empty. */
int NuFParGetInt(NUFPAR *fp)
{
    NuFParGetWord(fp);
    if (fp->wbuff[0] != '\0') {
        return atoi(fp->wbuff);
    }
    return 0;
}

/* Reads the next word from the current line and parses it as a float, or returns 0.0f if empty. */
float NuFParGetFloat(NUFPAR *fp)
{
    NuFParGetWord(fp);
    if (fp->wbuff[0] != '\0') {
        return atof(fp->wbuff);
    }
    return 0.0f;
}

/* Pops the top command jump table from the parser command stack if non-empty. */
void NuFParPopCom(NUFPAR *fp)
{
    if (fp->compos >= 0) {
        fp->compos--;
    }
}

/* Pushes a command jump table onto the parser command stack, returning the new index or -1 if full. */
int NuFParPushCom(NUFPAR *fp, NUFPCOMJMP *com)
{
    if (fp->compos >= 7) {
        return -1;
    }
    fp->compos++;
    fp->comstack[fp->compos] = com;
    return fp->compos;
}

/* Dispatches fp->wbuff against the active command jump table (guess: strcmp vs strcasecmp at 0x264880), calling fnInterpreterError if unmatched. */
int NuFParInterpretWord(NUFPAR *fp)
{
    int i;

    if (fp->wbuff[0] == '\0') {
        return 0;
    }
    if (fp->wbuff[0] == ';') {
        return 0;
    }
    if (fp->compos >= 0) {
        for (i = 0; fp->comstack[fp->compos][i].fname != NULL; i++) {
            if (strcmp(fp->comstack[fp->compos][i].fname, fp->wbuff) == 0) {
                fp->comstack[fp->compos][i].func(fp);
                return 1;
            }
        }
    }
    if (fnInterpreterError != NULL) {
        fnInterpreterError(fp);
    }
    return 0;
}

/* Restores parser character and line positions from pos, invalidating the buffered range if outside it. */
void NuFParSetPos(NUFPAR *fp, NUFPARPOS *pos)
{
    fp->cpos = pos->cpos;
    fp->line_pos = pos->line_pos;
    if (fp->cpos < fp->buffstart || fp->cpos > fp->buffend) {
        fp->buffend = fp->cpos - 1;
    }
}

/* Saves the current parser line and buffer positions into pos. */
void NuFParGetPos(NUFPAR *fp, NUFPARPOS *pos)
{
    pos->line_num = fp->line_num;
    pos->line_pos = fp->line_pos;
    pos->cpos = fp->cpos;
    pos->buffstart = fp->buffstart;
    pos->buffend = fp->buffend;
}

void NuFParClose(NUFPAR *fp);

/* Frees a file parser instance and closes its underlying file handle. */
void NuFParDestroy(NUFPAR *fp)
{
    NUFILE fh;

    fh = fp->fh;
    NuFParClose(fp);
    NuFileClose(fh);
}

/* Frees a file parser instance. */
void NuFParClose(NUFPAR *fp)
{
    NuMemFreeFn(fp, "..\\nu2.ps2\\nucore\\nufpar.c", 327);
}

/* Allocates and initialises a file parser for an already-open file handle. */
NUFPAR *NuFParOpen(NUFILE fh)
{
    NUFPAR *fp;

    fp = NuMemAllocFn(sizeof(NUFPAR), "..\\nu2.ps2\\nucore\\nufpar.c", 341);
    if (fp != NULL) {
        memset(fp, 0, sizeof(NUFPAR));
        fp->fh = fh;
        fp->buffend = -1;
        fp->line_num = -1;
        fp->compos = -1;
        fp->size = NuFileOpenSize(fh);
    }
    return fp;
}

/* Opens a file for reading and creates a file parser for it, returning NULL on failure. */
NUFPAR *NuFParCreate(char *filename)
{
    NUFILE fh;
    NUFPAR *fp;

    fh = NuFileOpen(filename, NUFILE_READ);
    if (fh != 0) {
        fp = NuFParOpen(fh);
        if (fp != NULL) {
            return fp;
        }
        NuFileClose(fh);
    }
    return NULL;
}

/* Sets the interpreter error callback and returns the previous handler. */
nufpcomfn *NuFParSetInterpreterErrorHandler(nufpcomfn *fn)
{
    nufpcomfn *old;

    old = fnInterpreterError;
    fnInterpreterError = fn;
    return old;
}

/* Returns the next character from the parser's file buffer, refilling it from the file as needed, or 0 at EOF. */
char NuGetChar(NUFPAR *fp)
{
    int start;
    int len;
    int bytes;

    start = (fp->buffend > -1) ? fp->buffend : 0;
    if (fp->cpos > fp->buffend) {
        if (fp->buffend + 1 >= fp->size) {
            return 0;
        }
        len = fp->size - start;
        bytes = NuFileRead(fp->fh, fp->fbuff, MIN(len, 4096));
        fp->buffstart = fp->buffend + 1;
        fp->buffend += bytes;
        if (bytes == 0) {
            return 0;
        }
    }
    return fp->fbuff[fp->cpos++ - fp->buffstart];
}
