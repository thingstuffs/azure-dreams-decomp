/* Sorts an array of signed words. */
#include "common.h"
#include "engine/entity.h"
#include "slus.h"

/* Compare two signed words by subtraction. */
int compare_int_values(void *left, void *right)
{
    int *left_value = left;
    int *right_value = right;

    return *left_value - *right_value;
}

/* Sort the array of four-byte elements using compare_int_values. */
void sort_signed_word_array(int count, int *words)
{
    void *base = words;

    sort_with_comparator(base, count, sizeof(*words), compare_int_values);
}
