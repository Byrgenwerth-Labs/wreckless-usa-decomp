#include "nu2.h"

#define ERROR_FILE "..\\nu2.ps2\\nucore\\nuerror.c"
#define NU_ASSERT_FAILED 1
#define NU_ERROR_FAILED 2

#define TTY_IDLE (-1)
#define TTY_EE 'E'
#define TTY_HOST 'H'

/* Event names are guesses based on the six switch destinations. */
#define TTY_READ 1
#define TTY_READ_DONE 2
#define TTY_WRITE 3
#define TTY_WRITE_DONE 4
#define TTY_CHANNEL_ERROR 5
#define TTY_CHANNEL_CLOSED 6

int errmsg_to_file = 0;
static int allow_printf = 1;
static int err_msg_disabled = 0; /* Present in the original data, unused here. */
static int nuerror_status = 0;
static char *errfilepath;
static char *errfile;
static int errline;

/* Receive terminal input or advance the current send at each DECI2 event. */
void EventHandler(int event, int size, NuTTYChannel *channel)
{
    int length;

    switch (event) {
    case TTY_READ:
        length = size;
        if (length > NU_TTY_BUFFER_SIZE)
            length = NU_TTY_BUFFER_SIZE;
        sceDeci2ExRecv(channel->socket, channel->receive, length);
        break;
    case TTY_READ_DONE:
        break;
    case TTY_WRITE:
        length = sceDeci2ExSend(channel->socket, channel->data, channel->remaining);
        if (length < 0) {
            channel->remaining = TTY_IDLE;
        } else {
            channel->data += length;
            channel->remaining -= length;
        }
        break;
    case TTY_WRITE_DONE:
    case TTY_CHANNEL_ERROR:
    case TTY_CHANNEL_CLOSED:
    default:
        channel->remaining = TTY_IDLE;
        break;
    }
}

/* Send formatted text to a host terminal, falling back to the console on channel zero. */
void ttyPrintf(int channel, char *format, ...)
{
    NuTTYChannel *tty;
    NuTTYHeader *header;
    char *text;
    va_list args;

    if ((unsigned int)channel >= NU_TTY_CHANNELS)
        channel = 0;
    tty = &opt[channel];
    tty->data = (unsigned char *)((unsigned int)opt[channel].send | NU_UNCACHED);
    text = (char *)tty->data + sizeof(NuTTYHeader);
    va_start(args, format);
    vsprintf(text, format, args);
    va_end(args);
    tty->remaining = strlen(text) + sizeof(NuTTYHeader) + 1;
    header = (NuTTYHeader *)tty->data;
    header->length = tty->remaining;
    header->reserved = 0;
    header->protocol = NU_TTY_PROTOCOL + channel;
    header->source = TTY_EE;
    header->destination = TTY_HOST;
    header->flags = 0;
    if (tty->socket < 0) {
        if (channel == 0)
            scePrintf(text);
    } else if (sceDeci2ReqSend(tty->socket, TTY_HOST) >= 0) {
        /* The callback sets remaining to TTY_IDLE. This build hoists the
         * read out of the loop, so an asynchronous send can stall here. */
        while (tty->remaining >= 0)
            ;
    }
}

/* Open the ten DECI2 channels. */
static inline void OpenTerminals(void)
{
    int i;

    for (i = 0; i < NU_TTY_CHANNELS; i++) {
        printf("\n");
        opt[i].socket = sceDeci2Open(NU_TTY_PROTOCOL + i, &opt[i], EventHandler);
    }
}

/* Initialize the terminals on the first diagnostic. */
static inline void InitMessages(void)
{
    static int initialised = 0;

    if (!initialised) {
        initialised = 1;
        OpenTerminals();
    }
}

NuTTYChannel opt[NU_TTY_CHANNELS] = { 0 };

/* Print a fatal diagnostic, set the error flag and halt. */
static void NuErrorFunction(char *format, ...)
{
    char message[4096], prefix[256];
    va_list args;

    InitMessages();
    sprintf(prefix, "NuError - %s(%d) : ", errfile, errline);
    va_start(args, format);
    vsprintf(message, format, args);
    va_end(args);
    if (allow_printf) {
        printf(prefix);
        printf(message);
        printf("\n");
    }
    nuerror_status |= NU_ERROR_FAILED;
    for (;;)
        ;
}

/* Print a warning with its file and line. */
static void NuWarningFunction(char *format, ...)
{
    char message[1024], prefix[256];
    va_list args;

    InitMessages();
    sprintf(prefix, "NuWarning - %s(%d) : ", errfile, errline);
    va_start(args, format);
    vsprintf(message, format, args);
    va_end(args);
    if (allow_printf) {
        printf(prefix);
        printf(message);
        printf("\n");
    }
}

/* Debug output is disabled in this build. */
static void NuDebugMsgFunction(char *format, ...)
{
}

/* Channel-specific debug output is also disabled. */
static void NuDebugMsgFunctionTTY(int channel, char *format, ...)
{
}

/* Save the caller's complete path, base name and line number. */
static inline void SetMessageLocation(char *file, int line)
{
    errline = line;
    errfilepath = file;
    errfile = strrchr(file, '\\');
    if (errfile)
        errfile++;
    else
        errfile = file;
}

/* Resolve the printer after saving the fatal error location. */
static inline NuErrorFn *PrepareError(char *file, int line)
{
    SetMessageLocation(file, line);
    return NuErrorFunction;
}

/* Report a trapped error or assertion in the supplied context. */
void NuErrorCheck(char *message)
{
    if (nuerror_status) {
        if (nuerror_status & NU_ERROR_FAILED) {
            PrepareError(ERROR_FILE, 631)("NuError trapped - %s", message);
        }
        if (nuerror_status & NU_ASSERT_FAILED) {
            PrepareError(ERROR_FILE, 633)("ASSERT trapped - %s", message);
        }
    }
}

/* Prepare a fatal error and return its printer. */
NuErrorFn *NuErrorProlog(char *file, int line)
{
    return PrepareError(file, line);
}

/* Prepare a warning and return its printer. */
NuErrorFn *NuWarningProlog(char *file, int line)
{
    SetMessageLocation(file, line);
    return NuWarningFunction;
}

/* Record the location of a debug message. */
NuErrorFn *NuDebugMsgProlog(char *file, int line)
{
    SetMessageLocation(file, line);
    return NuDebugMsgFunction;
}

/* Record the location of a terminal message. */
NuTTYFn *NuDebugMsgPrologTTY(char *file, int line)
{
    SetMessageLocation(file, line);
    return NuDebugMsgFunctionTTY;
}

/* Print the failed assertion and set the status flag. */
void NuAssertMsg(char *file, int line, char *expression)
{
    printf("NuAssert - %s(%d) : assert(%s) failed!", file, line, expression);
    nuerror_status |= NU_ASSERT_FAILED;
}

/* Initialize the terminal channels. */
void ttyInit(void)
{
    OpenTerminals();
}
