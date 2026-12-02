#include "text.h"

void bytes_zero(void *target, size_t count)
{
    unsigned char *bytes = target;
    while (count--)
        *bytes++ = 0;
}

void bytes_copy(void *target, const void *source, size_t count)
{
    unsigned char *destination = target;
    const unsigned char *bytes = source;
    while (count--)
        *destination++ = *bytes++;
}

int bytes_equal(const void *a, const void *b, size_t count)
{
    const unsigned char *left = a, *right = b;
    while (count--)
        if (*left++ != *right++)
            return 0;
    return 1;
}

size_t text_length(const char *text)
{
    const char *end = text;
    while (*end)
        ++end;
    return end - text;
}

char *text_copy(char *target, const char *source, size_t capacity)
{
    if (!capacity)
        return target;
    while (--capacity && *source)
        *target++ = *source++;
    *target = '\0';
    return target;
}

/* The caller provides space for up to ten decimal digits and a terminator. */
char *text_decimal(char *target, unsigned long number, unsigned minimum_digits)
{
    char reversed[10];
    unsigned digits = 0;
    do {
        reversed[digits++] = (char)('0' + number % 10);
        number /= 10;
    } while (number || (digits < minimum_digits && digits < sizeof(reversed)));
    while (digits)
        *target++ = reversed[--digits];
    *target = '\0';
    return target;
}

static int folded(unsigned char c)
{
    return c >= 'A' && c <= 'Z' ? c + ('a' - 'A') : c;
}

int text_equal_folded(const char *a, const char *b)
{
    while (*a && folded(*a) == folded(*b)) {
        ++a;
        ++b;
    }
    return folded(*a) == folded(*b);
}

int text_contains_folded(const char *text, const char *query)
{
    const char *a, *b;
    if (!*query)
        return 1;
    for (; *text; ++text) {
        a = text;
        b = query;
        while (*b && folded(*a) == folded(*b)) {
            ++a;
            ++b;
        }
        if (!*b)
            return 1;
    }
    return 0;
}
