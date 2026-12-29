#include "nu2.h"

/* Append src including its terminator. */
void NuStrCat(char *dst, char *src)
{
    while (*dst)
        dst++;
    do {
        *dst++ = *src;
    } while (*src++);
}

/* Copy a terminated string. */
void NuStrCpy(char *dst, char *src)
{
    do {
        *dst++ = *src;
    } while (*src++);
}

/* Count the characters preceding the terminator. */
int NuStrLen(char *s)
{
    int length = 0;

    while (*s) {
        s++;
        length++;
    }
    return length;
}

/* Return the first occurrence of pattern in text. */
char *NuStrStr(char *text, char *pattern)
{
    char *p, *s;

    while (*text) {
        p = pattern;
        s = text;
        while (*p && *s && *s == *p) {
            p++;
            s++;
        }
        if (!*p)
            return text;
        text++;
    }
    return NULL;
}

#define UPPER(c) ((c) >= 'a' && (c) <= 'z' ? (c) - ('a' - 'A') : (c))

/* Search without distinguishing upper and lower case. */
char *NuStrIStr(char *text, char *pattern)
{
    char *p, *s;

    while (*text) {
        p = pattern;
        s = text;
        while (*p && *s) {
            if (UPPER(*s) != UPPER(*p))
                break;
            p++;
            s++;
        }
        if (!*p)
            return text;
        text++;
    }
    return NULL;
}

/* Compare strings in ASCII upper case, sorting a null pointer first. */
int NuStrICmp(char *a, char *b)
{
    char ca, cb;

    if (!a)
        return -1;
    if (!b)
        return 1;
    do {
        ca = UPPER(*a);
        cb = UPPER(*b);
        if (ca > cb)
            return 1;
        if (ca < cb)
            return -1;
        a++;
        b++;
    } while (ca && cb);
    return 0;
}
