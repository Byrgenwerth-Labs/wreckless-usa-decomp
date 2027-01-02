#include "nu3d.h"

#define SOURCE NU_FILE3D("nutexanm")
#define SCRIPT_SPACE 1024
#define REPEAT_FOREVER 0x7fffffff
#define EMIT(word) (parprog->code[parprog->eop++] = (word))

/* Our names for the script opcodes and comparison codes. */
enum {
    TA_TEX, TA_TEXADJ, TA_WAIT, TA_RATE = 5, TA_GOTO = 7, TA_GOSUB, TA_BTEX,
    TA_RET, TA_REPEAT, TA_REPEND, TA_UNTILTEX, TA_END, TA_XREF
};
enum { TA_EQ, TA_LT, TA_GT, TA_LE, TA_GE, TA_NE };

static NUTEXANIMPROG *sys_progs = NULL;
NuTexAnimList *ntal_first = NULL, *ntal_free = NULL;
int nta_labels[NTA_LABELS] = {0};
NuTexAnimList ntalsysbuff[NTA_LISTS] = {0};
static NUTEXANIMPROG *parprog;
static int labtabcnt, xdeflabtabcnt;
static char labtab[NTA_LABELS][NTA_LABEL_LEN+1];
static char xdeflabtab[NTA_GLOBALS][NTA_LABEL_LEN+1];
static unsigned int nta_sig_on, nta_sig_off, nta_sig_old;

static void pftaTex(NUFPAR *parser);
static void pftaTexAdj(NUFPAR *parser);
static void pftaWait(NUFPAR *parser);
static void pftaRate(NUFPAR *parser);
static void pftaOn(NUFPAR *parser);
static void pftaOff(NUFPAR *parser);
static void pftaLabel(NUFPAR *parser);
static void pftaGoto(NUFPAR *parser);
static void pftaBtex(NUFPAR *parser);
static void pftaGosub(NUFPAR *parser);
static void pftaRet(NUFPAR *parser);
static void pftaRepeat(NUFPAR *parser);
static void pftaRepend(NUFPAR *parser);
static void pftaUntiltex(NUFPAR *parser);
static void pftaEnd(NUFPAR *parser);
static void pftaScriptname(NUFPAR *parser);
static void pftaXDef(NUFPAR *parser);
static void pftaXRef(NUFPAR *parser);

static NUFPCOMJMP nutexanimcomtab[] = {
    {"tex", pftaTex},
    {"texadj", pftaTexAdj},
    {"wait", pftaWait},
    {"rate", pftaRate},
    {"on", pftaOn},
    {"off", pftaOff},
    {"label", pftaLabel},
    {"goto", pftaGoto},
    {"btex", pftaBtex},
    {"gosub", pftaGosub},
    {"ret", pftaRet},
    {"repeat", pftaRepeat},
    {"repend", pftaRepend},
    {"untiltex", pftaUntiltex},
    {"end", pftaEnd},
    {"scriptname", pftaScriptname},
    {"xdef", pftaXDef},
    {"xref", pftaXRef},
    {NULL, NULL}
};

/* Unlink a program and free it if allocated from the heap. */
void NuTexAnimProgDestroy(NUTEXANIMPROG *prog)
{
    if (prog->prev)
        prog->prev->succ = prog->succ;
    else
        sys_progs = prog->succ;
    if (prog->succ)
        prog->succ->prev = prog->prev;
    if (prog->dynalloc)
        NuMemFreeFn(prog, SOURCE, 170);
}

/* Write the program header and the used part of its code buffer. */
void NuTexAnimProgWrite(char *filename, NUTEXANIMPROG *prog)
{
    NUFILE file = NuFileOpen(filename, NUFILE_WRITE);
    if (file) {
        NuFileWrite(file, prog, sizeof(*prog) + prog->eop * sizeof(short));
        NuFileClose(file);
    }
}

/* Replace local label indices in branch operands with code positions. */
void NuTexAnimProgAssembleEnd(NUTEXANIMPROG *prog)
{
    short pc = 0;
    while (pc < prog->eop) {
        switch (prog->code[pc]) {
        case TA_TEXADJ: pc += 4; break;
        case TA_WAIT: pc += 3; break;
        case TA_RATE: pc += 3; break;
        case TA_BTEX:
            prog->code[pc+3] = nta_labels[prog->code[pc+3]];
            pc += 4;
            break;
        case TA_GOTO:
        case TA_GOSUB:
            prog->code[pc+1] = nta_labels[prog->code[pc+1]];
            pc += 2;
            break;
        case TA_RET: pc++; break;
        case TA_REPEAT: pc += 3; break;
        case TA_REPEND: pc++; break;
        case TA_UNTILTEX: pc += 3; break;
        case TA_END: pc++; break;
        case TA_TEX:
        case TA_XREF: pc += 2; break;
        }
    }
}

/* Release a dynamically allocated interpreter. */
void NuTexAnimEnvDestroy(NUTEXANIMENV *env)
{
    if (env->dynalloc)
        NuMemFreeFn(env, SOURCE, 350);
}

/* Emit a relative texture index change with lower and upper limits. */
static void pftaTexAdj(NUFPAR *parser)
{
    int step = NuFParGetInt(parser);
    int low = NuFParGetInt(parser);
    int high = NuFParGetInt(parser);
    EMIT(TA_TEXADJ);
    EMIT(step);
    EMIT(low);
    EMIT(high);
}

/* Intern a local label in the assembler. */
static inline int localLabel(char *name)
{
    int i;
    if (strlen(name) > NTA_LABEL_LEN)
        name[NTA_LABEL_LEN] = 0;
    for (i = 0; i < labtabcnt; i++) {
        if (!strcasecmp(labtab[i], name))
            return i;
    }
    if (labtabcnt >= NTA_LABELS)
        NuErrorProlog(SOURCE, 518)("Tex Anim Assembler Fatal Error: too many labels");
    NuStrCpy(labtab[labtabcnt++], name);
    return labtabcnt - 1;
}

/* Intern a global label in the assembler. */
static inline int globalLabel(char *name)
{
    int i;
    if (strlen(name) > NTA_LABEL_LEN)
        name[NTA_LABEL_LEN] = 0;
    for (i = 0; i < xdeflabtabcnt; i++) {
        if (!strcasecmp(xdeflabtab[i], name))
            return i;
    }
    if (xdeflabtabcnt >= NTA_GLOBALS)
        NuErrorProlog(SOURCE, 539)("Tex Anim Assembler Fatal Error: too many global labels");
    NuStrCpy(xdeflabtab[xdeflabtabcnt++], name);
    return xdeflabtabcnt - 1;
}

/* Bind a label to the current code position. */
static void pftaLabel(NUFPAR *parser)
{
    int id;
    NuFParGetWord(parser);
    id = localLabel(parser->wbuff);
    nta_labels[id] = parprog->eop;
}

/* Export an entry point for other animations. */
static void pftaXDef(NUFPAR *parser)
{
    int id;
    NuFParGetWord(parser);
    id = globalLabel(parser->wbuff);
    parprog->xdef_ids[parprog->xdef_cnt] = id;
    parprog->xdef_addrs[parprog->xdef_cnt] = parprog->eop;
    parprog->xdef_cnt++;
}

/* Emit an unconditional jump. */
static void pftaGoto(NUFPAR *parser)
{
    int id;
    NuFParGetWord(parser);
    id = localLabel(parser->wbuff);
    EMIT(TA_GOTO);
    EMIT(id);
}

/* Emit a notification to programs exporting this label. */
static void pftaXRef(NUFPAR *parser)
{
    int id;
    NuFParGetWord(parser);
    id = globalLabel(parser->wbuff);
    EMIT(TA_XREF);
    EMIT(id);
}

/* Decode the comparison operator after a conditional command. */
static inline int readComparison(NUFPAR *parser)
{
    int op;
    NuFParGetWord(parser);
    switch (parser->wbuff[0]) {
    case '=': op = TA_EQ; break;
    case '<':
        switch (parser->wbuff[1]) {
        case '>': op = TA_NE; break;
        case '=': op = TA_LE; break;
        default: op = TA_LT; break;
        }
        break;
    case '>': op = parser->wbuff[1] == '=' ? TA_GE : TA_GT; break;
    case '!': op = TA_NE; break;
    default:
        NuErrorProlog(SOURCE, 489)("unknown condition '%s' at line %d", parser->wbuff, parser->line_num);
        break;
    }
    return op;
}

/* Emit a conditional jump on the current texture index. */
static void pftaBtex(NUFPAR *parser)
{
    int op = readComparison(parser);
    int ix = NuFParGetInt(parser);
    int id;
    NuFParGetWord(parser);
    id = localLabel(parser->wbuff);
    EMIT(TA_BTEX);
    EMIT(op);
    EMIT(ix);
    EMIT(id);
}

/* Emit a subroutine call. */
static void pftaGosub(NUFPAR *parser)
{
    int id;
    NuFParGetWord(parser);
    id = localLabel(parser->wbuff);
    EMIT(TA_GOSUB);
    EMIT(id);
}

/* End a repeat block with a texture index test. */
static void pftaUntiltex(NUFPAR *parser)
{
    int op = readComparison(parser);
    int ix = NuFParGetInt(parser);
    EMIT(TA_UNTILTEX);
    EMIT(op);
    EMIT(ix);
}

/* Copy the script name into the program header. */
static void pftaScriptname(NUFPAR *parser)
{
    NuFParGetWord(parser);
    parser->wbuff[sizeof(parprog->name)] = 0;
    strcpy(parprog->name, parser->wbuff);
}

/* Initialise the shared header for both forms of program creation. */
static inline void initProgram(NUTEXANIMPROG *prog)
{
    int i;
    if (prog) {
        for (i = 0; i < NTA_SIGNALS; i++)
            prog->on_sig[i] = prog->off_sig[i] = -1;
        prog->eop = 0;
        prog->on_mask = 0;
        prog->off_mask = 0;
        prog->name[0] = 0;
        prog->xdef_cnt = 0;
        prog->dynalloc = 0;
    }
}

/* Advance the buffer cursor past the last instruction. */
static inline VARIPTR scriptEnd(NUTEXANIMPROG *prog)
{
    VARIPTR next;
    next.s16 = &prog->code[prog->eop];
    return next;
}

/* Assemble a text script, resolve forward references and link it into the list. */
NUTEXANIMPROG *NuTexAnimProgReadScript(VARIPTR *buffer, char *file)
{
    VARIPTR work;
    NUTEXANIMPROG *prog;
    NUFPAR *parser;
    int len;

    if (buffer) {
        work = *buffer;
        work.intaddr = NU_ALIGN4(work.intaddr);
    }
    else
        work.voidptr = NuMemAllocFn(SCRIPT_SPACE, SOURCE, 761);
    memset(labtab, 0, sizeof(labtab));
    labtabcnt = 0;
    parser = NuFParCreate(file);
    prog = NULL;
    if (parser) {
        NuFParPushCom(parser, nutexanimcomtab);
        prog = work.voidptr;
        initProgram(prog);
        parprog = prog;
        while (NuFParGetLine(parser)) {
            len = NuFParGetWord(parser);
            if (len && !NuFParInterpretWord(parser) && parser->wbuff[0]) {
                if (parser->wbuff[len-1] == ':') {
                    parser->wbuff[len-1] = 0;
                    nta_labels[localLabel(parser->wbuff)] = parprog->eop;
                }
            }
        }
        work = scriptEnd(prog);
        if (buffer)
            *buffer = work;
        NuFParDestroy(parser);
        NuTexAnimProgAssembleEnd(prog);
        prog->succ = sys_progs;
        if (sys_progs)
            sys_progs->prev = prog;
        prog->prev = NULL;
        sys_progs = prog;
    }
    return prog;
}

/* Compare the current texture with an instruction operand. */
static inline int testTexture(int ix, int op, int value)
{
    switch (op) {
    case TA_EQ: if (ix == value) return 1; break;
    case TA_LT: if (ix < value) return 1; break;
    case TA_GT: if (ix > value) return 1; break;
    case TA_LE: if (ix <= value) return 1; break;
    case TA_GE: if (ix >= value) return 1; break;
    case TA_NE: if (ix != value) return 1; break;
    default: NuErrorProlog(SOURCE, 443)("unknown condition code %d", op);
    }
    return 0;
}

/* Jump other running programs to their first matching global label. */
static inline void signalLabel(NUTEXANIMENV *sender, int id)
{
    NuTexAnimList *list;
    NUTEXANIM *anim;
    NUTEXANIMENV *env;
    NUTEXANIMPROG *prog;
    int i;

    for (list = ntal_first; list; list = list->next) {
        for (anim = list->head; anim; anim = anim->succ) {
            env = anim->env;
            if (env && env != sender && (prog = env->prog) && prog->xdef_cnt) {
                for (i = 0; i < prog->xdef_cnt; i++) {
                    if (prog->xdef_ids[i] == id) {
                        env->pc = prog->xdef_addrs[i];
                        env->pause_cnt = 0;
                        env->ra_ix = 0;
                        env->rep_ix = 0;
                        break;
                    }
                }
            }
        }
    }
}

/* Apply signal edges, then run until a frame change, wait or end. */
void NuTexAnimEnvProc(NUTEXANIMENV *env)
{
    NUTEXANIMPROG *prog = env->prog;
    int i, ix, done = 0;

    if (!prog)
        return;
    if (nta_sig_off & prog->off_mask) {
        for (i = 0; i < NTA_SIGNALS; i++) {
            if ((nta_sig_off & (1U << i)) & prog->off_mask) {
                env->pc = prog->off_sig[i];
                env->pause_cnt = 0;
                env->ra_ix = 0;
                env->rep_ix = 0;
                break;
            }
        }
    }
    if (nta_sig_on & prog->on_mask) {
        for (i = 0; i < NTA_SIGNALS; i++) {
            if ((nta_sig_on & (1U << i)) & prog->on_mask) {
                env->pc = prog->on_sig[i];
                env->pause_cnt = 0;
                env->ra_ix = 0;
                env->rep_ix = 0;
                break;
            }
        }
    }
    if (env->pause_cnt) {
        env->pause_cnt--;
        return;
    }

    while (!done) {
        switch (prog->code[env->pc]) {
        case TA_TEX:
            env->tex_ix = prog->code[env->pc+1];
            env->mtl->tid = env->tids[env->tex_ix];
            env->pc += 2;
            env->pause_cnt = env->pause;
            if (env->pause_r)
                env->pause_cnt += NuRand(NULL) % env->pause_r;
            done = 1;
            break;
        case TA_TEXADJ:
            ix = env->tex_ix + prog->code[env->pc+1];
            if (ix < prog->code[env->pc+2])
                ix = prog->code[env->pc+2];
            if (ix > prog->code[env->pc+3])
                ix = prog->code[env->pc+3];
            env->tex_ix = ix;
            env->mtl->tid = env->tids[ix];
            env->pc += 4;
            env->pause_cnt = env->pause;
            if (env->pause_r)
                env->pause_cnt += NuRand(NULL) % env->pause_r;
            done = 1;
            break;
        case TA_WAIT:
            env->pause_cnt = prog->code[env->pc+1];
            if (prog->code[env->pc+2])
                env->pause_cnt += NuRand(NULL) % prog->code[env->pc+2];
            env->pc += 3;
            done = 1;
            break;
        case TA_RATE:
            env->pause = prog->code[env->pc+1];
            env->pause_r = prog->code[env->pc+2];
            env->pc += 3;
            break;
        case TA_GOTO:
            env->pc = prog->code[env->pc+1];
            break;
        case TA_BTEX:
            if (testTexture(env->tex_ix, prog->code[env->pc+1], prog->code[env->pc+2]))
                env->pc = prog->code[env->pc+3];
            else
                env->pc += 4;
            break;
        case TA_GOSUB:
            if (env->ra_ix >= NTA_STACK)
                NuErrorProlog(SOURCE, 965)("TexAnim Processor Alert: Call Stack Overflow at (%d)", env->pc);
            env->ra[env->ra_ix++] = env->pc + 2;
            env->pc = prog->code[env->pc+1];
            break;
        case TA_RET:
            if (!env->ra_ix)
                NuErrorProlog(SOURCE, 973)("TexAnim Processor Alert: Call Stack Underflow at (%d)", env->pc);
            env->pc = env->ra[--env->ra_ix];
            break;
        case TA_REPEAT:
            if (env->rep_ix >= NTA_STACK)
                NuErrorProlog(SOURCE, 981)("TexAnim Processor Alert: Too Many Nested Repeat Loops at (%d)", env->pc);
            env->rep_count[env->rep_ix] = prog->code[env->pc+1];
            if (prog->code[env->pc+2])
                env->rep_count[env->rep_ix] += NuRand(NULL) % prog->code[env->pc+2];
            env->pc += 3;
            env->rep_start[env->rep_ix++] = env->pc;
            break;
        case TA_REPEND:
            if (!env->rep_ix)
                NuErrorProlog(SOURCE, 991)("TexAnim Processor Alert: REPEND without REPEAT at (%d)", env->pc);
            if (!env->rep_count[env->rep_ix-1]) {
                env->rep_ix--;
                env->pc++;
            } else {
                env->pc = env->rep_start[env->rep_ix-1];
                env->rep_count[env->rep_ix-1]--;
            }
            break;
        case TA_UNTILTEX:
            if (!env->rep_ix)
                NuErrorProlog(SOURCE, 1005)("TexAnim Processor Alert: UNTILTEX without REPEAT at (%d)", env->pc);
            if (testTexture(env->tex_ix, prog->code[env->pc+1], prog->code[env->pc+2]) ||
                !env->rep_count[env->rep_ix-1]) {
                env->rep_ix--;
                env->pc += 3;
            } else {
                env->pc = env->rep_start[env->rep_ix-1];
                env->rep_count[env->rep_ix-1]--;
            }
            break;
        case TA_END:
            done = 1;
            break;
        case TA_XREF:
            signalLabel(env, prog->code[env->pc+1]);
            env->pc += 2;
            break;
        }
    }
}

/* Take a list node from the pool and register the animation chain. */
void NuTexAnimAddList(NUTEXANIM *anim)
{
    NuTexAnimList *list;
    NuDisableVBlank();
    list = ntal_free;
    if (list) {
        ntal_free = list->next;
        list->head = anim;
        list->next = ntal_first;
        list->prev = NULL;
        if (ntal_first)
            ntal_first->prev = list;
        ntal_first = list;
    }
    NuEnableVBlank();
}

/* Unregister an animation chain and return its node to the pool. */
void NuTexAnimRemoveList(NUTEXANIM *anim)
{
    NuTexAnimList *list;
    NuDisableVBlank();
    for (list = ntal_first; list; list = list->next) {
        if (list->head == anim) {
            if (list->next)
                list->next->prev = list->prev;
            if (list->prev)
                list->prev->next = list->next;
            else
                ntal_first = list->next;
            list->next = ntal_free;
            ntal_free = list;
            NuEnableVBlank();
            return;
        }
    }
    NuEnableVBlank();
}

/* Release an animation and its execution state. */
void NuTexAnimDestroy(NUTEXANIM *anim)
{
    if (anim->env)
        NuTexAnimEnvDestroy(anim->env);
    if (anim->dynalloc)
        NuMemFreeFn(anim, SOURCE, 1195);
}

/* Build the free list and clear programs, external labels and signals. */
void NuTexAnimProgSysInit(void)
{
    int i;
    sys_progs = NULL;
    for (i = NTA_LISTS-2; i >= 0; i--)
        ntalsysbuff[i].next = &ntalsysbuff[i+1];
    ntalsysbuff[NTA_LISTS-1].next = NULL;
    ntal_first = NULL;
    ntal_free = ntalsysbuff;
    xdeflabtabcnt = 0;
    nta_sig_old = 0;
    nta_sig_off = 0;
    nta_sig_on = 0;
}

/* Forget the loaded program chain. */
void NuTexAnimProgRelease(void)
{
    sys_progs = NULL;
}

/* Look up a program by script name. */
NUTEXANIMPROG *NuTexAnimProgFind(char *name)
{
    NUTEXANIMPROG *prog = sys_progs;
    while (prog && strcasecmp(name, prog->name))
        prog = prog->succ;
    return prog;
}

/* Reserve a program header and space for the requested code bytes. */
NUTEXANIMPROG *NuTexAnimProgCreate(VARIPTR *buffer, int bytes, char *name)
{
    NUTEXANIMPROG *prog;
    if (buffer) {
        prog = buffer->voidptr;
        buffer->voidptr = prog + 1;
        buffer->u8 += bytes;
    } else {
        prog = NuMemAllocFn(sizeof(*prog) + bytes, SOURCE, 218);
    }
    if (prog) {
        initProgram(prog);
        if (!buffer)
            prog->dynalloc = 1;
        if (name)
            NuStrCpy(prog->name, name);
    }
    return prog;
}

/* Load a compiled animation and insert it at the head of the program list. */
NUTEXANIMPROG *NuTexAnimProgRead(VARIPTR *buffer, char *name)
{
    NUTEXANIMPROG *prog = NULL;
    NUFILE file = NuFileOpen(name, NUFILE_READ);
    int size;
    if (file) {
        size = NuFileOpenSize(file);
        if (buffer) {
            buffer->intaddr = NU_ALIGN4(buffer->intaddr);
            prog = buffer->voidptr;
            buffer->u8 += size;
        } else {
            prog = NuMemAllocFn(size, SOURCE, 276);
        }
        NuFileRead(file, prog, size);
        NuFileClose(file);
        prog->succ = sys_progs;
        if (sys_progs)
            sys_progs->prev = prog;
        sys_progs = prog;
        prog->prev = NULL;
        if (buffer)
            prog->dynalloc = 0;
        else
            prog->dynalloc = 1;
    }
    return prog;
}

/* Bind a program, material and texture list to a fresh interpreter. */
NUTEXANIMENV *NuTexAnimEnvCreate(VARIPTR *buffer, NUMTL *mtl, short *tids, NUTEXANIMPROG *prog)
{
    NUTEXANIMENV *env;
    if (buffer) {
        buffer->intaddr = NU_ALIGN4(buffer->intaddr);
        env = buffer->voidptr;
        buffer->u8 += sizeof(*env);
    } else {
        env = NuMemAllocFn(sizeof(*env), SOURCE, 378);
    }
    if (env) {
        env->prog = prog;
        env->mtl = mtl;
        env->tids = tids;
        env->pc = 0;
        env->rep_ix = 0;
        env->ra_ix = 0;
        env->pause = 0;
        env->pause_r = 0;
        env->pause_cnt = 0;
        env->tex_ix = 0;
        if (buffer)
            env->dynalloc = 0;
        else
            env->dynalloc = 1;
    }
    return env;
}

/* Rewind one interpreter and clear its stacks and timers. */
void NuTexAnimEnvReset(NUTEXANIMENV *env)
{
    if (env) {
        env->pc = 0;
        env->rep_ix = 0;
        env->ra_ix = 0;
        env->pause = 0;
        env->pause_r = 0;
        env->pause_cnt = 0;
        env->tex_ix = 0;
    }
}

/* Rewind every registered animation. */
void NuTexAnimRestart(void)
{
    NUTEXANIM *anim;
    NuTexAnimList *list;
    for (list = ntal_first; list; list = list->next)
        for (anim = list->head; anim; anim = anim->succ)
            NuTexAnimEnvReset(anim->env);
}

/* Record the rising and falling edges of the input bits. */
void NuTexAnimSetSignals(unsigned int signals)
{
    unsigned int changed = signals ^ nta_sig_old;
    nta_sig_on = changed & signals;
    nta_sig_off = changed & ~signals;
    nta_sig_old = signals;
}

/* Advance each interpreter on one chain. */
void NuTexAnimProcessList(NUTEXANIM *anim)
{
    for (; anim; anim = anim->succ)
        if (anim->env)
            NuTexAnimEnvProc(anim->env);
}

/* Search a chain by animation name. */
NUTEXANIM *NuTexAnimFind(NUTEXANIM *anim, char *name)
{
    for (; anim; anim = anim->succ)
        if (!strcasecmp(anim->ntaname, name))
            return anim;
    return NULL;
}

/* Create an animation with an embedded copy of its texture indices. */
NUTEXANIM *NuTexAnimCreate(VARIPTR *buffer, NUTEXANIMPROG *prog, NUMTL *mtl, short *tids, int count)
{
    NUTEXANIM *anim;
    int size;
    if (buffer) {
        buffer->intaddr = NU_ALIGN4(buffer->intaddr);
        anim = buffer->voidptr;
        size = count * sizeof(short);
        buffer->voidptr = anim + 1;
        buffer->u8 += size;
    } else {
        size = count * sizeof(short);
        anim = NuMemAllocFn(sizeof(*anim) + size, SOURCE, 1225);
    }
    anim->numtids = count;
    anim->succ = anim->prev = NULL;
    anim->mtl = mtl;
    anim->ntaname = NULL;
    anim->tids = (short *)(anim + 1);
    memcpy(anim->tids, tids, size);
    anim->env = NuTexAnimEnvCreate(buffer, mtl, anim->tids, prog);
    return anim;
}

/* Advance all registered animation chains. */
void NuTexAnimProcess(void)
{
    NuTexAnimList *list;
    for (list = ntal_first; list; list = list->next)
        NuTexAnimProcessList(list->head);
}

/* Clear a program header and mark its signal handlers unused. */
void NuTexAnimProgInit(NUTEXANIMPROG *prog)
{
    initProgram(prog);
}

/* Emit an absolute texture selection. */
static void pftaTex(NUFPAR *parser)
{
    int index = NuFParGetInt(parser);
    EMIT(TA_TEX);
    EMIT(index);
}

/* Emit the wait interval and its random range. */
static void pftaWait(NUFPAR *parser)
{
    int count = NuFParGetInt(parser);
    int range = NuFParGetInt(parser);
    EMIT(TA_WAIT);
    EMIT(count);
    EMIT(range);
}

/* Emit the frame delay and its random range. */
static void pftaRate(NUFPAR *parser)
{
    int count = NuFParGetInt(parser);
    int range = NuFParGetInt(parser);
    EMIT(TA_RATE);
    EMIT(count);
    EMIT(range);
}

/* Set the entry point for a rising signal. */
static void pftaOn(NUFPAR *parser)
{
    int bit = NuFParGetInt(parser);
    parprog->on_sig[bit] = parprog->eop;
    parprog->on_mask |= 1U << bit;
}

/* Set the entry point for a falling signal. */
static void pftaOff(NUFPAR *parser)
{
    int bit = NuFParGetInt(parser);
    parprog->off_sig[bit] = parprog->eop;
    parprog->off_mask |= 1U << bit;
}

/* Emit a return from a subroutine. */
static void pftaRet(NUFPAR *parser)
{
    EMIT(TA_RET);
}

/* Begin a repeat block. A zero count encodes an indefinite loop. */
static void pftaRepeat(NUFPAR *parser)
{
    int count = NuFParGetInt(parser);
    int range;
    if (!count)
        count = REPEAT_FOREVER;
    range = NuFParGetInt(parser);
    EMIT(TA_REPEAT);
    EMIT(count);
    EMIT(range);
}

/* Emit the counted loop terminator. */
static void pftaRepend(NUFPAR *parser)
{
    EMIT(TA_REPEND);
}

/* Emit an end instruction. */
static void pftaEnd(NUFPAR *parser)
{
    EMIT(TA_END);
}

/* Rewind each animation on a chain. */
void NuTexAnimResetList(NUTEXANIM *anim)
{
    for (; anim; anim = anim->succ)
        NuTexAnimEnvReset(anim->env);
}
