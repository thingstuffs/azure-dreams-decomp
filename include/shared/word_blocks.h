#ifndef SHARED_WORD_BLOCKS_H
#define SHARED_WORD_BLOCKS_H

#include "common.h"

/* Words moved together by one structure assignment. */
typedef struct WordBlock8 {
    s32 words[2];
} WordBlock8;

typedef struct WordBlock12 {
    s32 words[3];
} WordBlock12;

typedef struct WordBlock16 {
    s32 words[4];
} WordBlock16;

#endif
