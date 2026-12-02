#ifndef INVAR_TEXT_H
#define INVAR_TEXT_H

#include <stddef.h>

void bytes_zero(void *target, size_t count);
void bytes_copy(void *target, const void *source, size_t count);
int bytes_equal(const void *a, const void *b, size_t count);
size_t text_length(const char *text);
char *text_copy(char *target, const char *source, size_t capacity);
char *text_decimal(char *target, unsigned long number, unsigned minimum_digits);
int text_equal_folded(const char *a, const char *b);
int text_contains_folded(const char *text, const char *query);

#endif
