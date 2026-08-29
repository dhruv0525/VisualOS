/* SPDX-License-Identifier: MIT
 *
 * VisualOS - string.h
 *
 * Purpose:
 *   Public API for the freestanding memory/string helper library.
 *
 * Responsibility:
 *   Declares libc-independent replacements for the memory/string
 *   operations required across kernel subsystems.
 *
 * Milestone:
 *   M1 - Core Kernel Foundations
 */

#ifndef VISUALOS_STRING_H
#define VISUALOS_STRING_H

#include <stddef.h>

/*
 * Fills n bytes of memory beginning at dest with the constant c.
 *
 * Returns dest.
 */
void* memset(void* dest, int c, size_t n);

/*
 * Copies n bytes from src to dest.
 *
 * The behavior is undefined if the regions overlap.
 *
 * Returns dest.
 */
void* memcpy(void* dest, const void* src, size_t n);

/*
 * Copies n bytes from src to dest.
 *
 * Safely handles overlapping regions.
 *
 * Returns dest.
 */
void* memmove(void* dest, const void* src, size_t n);

/*
 * Compares the first n bytes of a and b.
 *
 * Returns 0 if equal, a negative value if a < b,
 * or a positive value if a > b.
 */
int memcmp(const void* a, const void* b, size_t n);

/*
 * Returns the length of the null-terminated string s.
 */
size_t strlen(const char* s);

/*
 * Returns the length of s, bounded to maxlen characters.
 *
 * Returns maxlen if no null terminator is found within maxlen
 * characters.
 */
size_t strnlen(const char* s, size_t maxlen);

/*
 * Compares the null-terminated strings a and b.
 *
 * Returns 0 if equal, a negative value if a < b,
 * or a positive value if a > b.
 */
int strcmp(const char* a, const char* b);

/*
 * Compares up to n characters of a and b.
 *
 * Returns 0 if the first n characters are equal, a negative
 * value if a < b, or a positive value if a > b.
 */
int strncmp(const char* a, const char* b, size_t n);

/*
 * Copies the null-terminated string src (including the null
 * terminator) into dest.
 *
 * The behavior is undefined if the regions overlap or if dest
 * is not large enough.
 *
 * Returns dest.
 */
char* strcpy(char* dest, const char* src);

/*
 * Copies up to n characters from src to dest.
 *
 * If n characters are copied without reaching the null
 * terminator, no null terminator is appended to dest.
 * Otherwise the remainder of dest is zero-filled.
 *
 * Returns dest.
 */
char* strncpy(char* dest, const char* src, size_t n);

/*
 * Appends the null-terminated string src to the end of the
 * null-terminated string dest.
 *
 * Returns dest.
 */
char* strcat(char* dest, const char* src);

/*
 * Returns a pointer to the first occurrence of c in s,
 * or NULL if c does not appear in s.
 */
char* strchr(const char* s, int c);

/*
 * Returns a pointer to the last occurrence of c in s,
 * or NULL if c does not appear in s.
 */
char* strrchr(const char* s, int c);

#endif