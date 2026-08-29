/* SPDX-License-Identifier: MIT
 *
 * VisualOS - string.c
 *
 * Purpose:
 *   Implements the freestanding memory/string helper library.
 *
 * Responsibility:
 *   Provides libc-independent replacements for the memory/string
 *   operations required across kernel subsystems.
 *
 * Milestone:
 *   M1 - Core Kernel Foundations
 */

#include "string.h"

void* memset(void* dest, int c, size_t n)
{
    unsigned char* d = (unsigned char*)dest;

    for (size_t i = 0; i < n; i++)
    {
        d[i] = (unsigned char)c;
    }

    return dest;
}

void* memcpy(void* dest, const void* src, size_t n)
{
    unsigned char* d = (unsigned char*)dest;
    const unsigned char* s = (const unsigned char*)src;

    for (size_t i = 0; i < n; i++)
    {
        d[i] = s[i];
    }

    return dest;
}

void* memmove(void* dest, const void* src, size_t n)
{
    unsigned char* d = (unsigned char*)dest;
    const unsigned char* s = (const unsigned char*)src;

    if (d == s || n == 0)
    {
        return dest;
    }

    if (d < s)
    {
        for (size_t i = 0; i < n; i++)
        {
            d[i] = s[i];
        }
    }
    else
    {
        size_t i = n;

        while (i > 0)
        {
            i--;
            d[i] = s[i];
        }
    }

    return dest;
}

int memcmp(const void* a, const void* b, size_t n)
{
    const unsigned char* x = (const unsigned char*)a;
    const unsigned char* y = (const unsigned char*)b;

    for (size_t i = 0; i < n; i++)
    {
        if (x[i] != y[i])
        {
            return (int)x[i] - (int)y[i];
        }
    }

    return 0;
}

size_t strlen(const char* s)
{
    size_t length = 0;

    while (s[length] != '\0')
    {
        length++;
    }

    return length;
}

size_t strnlen(const char* s, size_t maxlen)
{
    size_t length = 0;

    while (length < maxlen && s[length] != '\0')
    {
        length++;
    }

    return length;
}

int strcmp(const char* a, const char* b)
{
    while (*a != '\0' && *a == *b)
    {
        a++;
        b++;
    }

    return (int)(unsigned char)*a - (int)(unsigned char)*b;
}

int strncmp(const char* a, const char* b, size_t n)
{
    for (size_t i = 0; i < n; i++)
    {
        if (a[i] != b[i] || a[i] == '\0')
        {
            return (int)(unsigned char)a[i] - (int)(unsigned char)b[i];
        }
    }

    return 0;
}

char* strcpy(char* dest, const char* src)
{
    char* d = dest;

    while ((*d++ = *src++) != '\0')
    {
    }

    return dest;
}

char* strncpy(char* dest, const char* src, size_t n)
{
    size_t i = 0;

    for (; i < n && src[i] != '\0'; i++)
    {
        dest[i] = src[i];
    }

    for (; i < n; i++)
    {
        dest[i] = '\0';
    }

    return dest;
}

char* strcat(char* dest, const char* src)
{
    char* d = dest;

    while (*d != '\0')
    {
        d++;
    }

    while ((*d++ = *src++) != '\0')
    {
    }

    return dest;
}

char* strchr(const char* s, int c)
{
    const char ch = (char)c;

    while (*s != '\0')
    {
        if (*s == ch)
        {
            return (char*)s;
        }

        s++;
    }

    if (ch == '\0')
    {
        return (char*)s;
    }

    return NULL;
}

char* strrchr(const char* s, int c)
{
    const char ch = (char)c;
    const char* last = NULL;

    while (*s != '\0')
    {
        if (*s == ch)
        {
            last = s;
        }

        s++;
    }

    if (ch == '\0')
    {
        return (char*)s;
    }

    return (char*)last;
}