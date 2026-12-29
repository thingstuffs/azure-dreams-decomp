#ifndef DUNGEON_ACTOR_ATTACHMENT_FRAMES_H
#define DUNGEON_ACTOR_ATTACHMENT_FRAMES_H

#include "common.h"

/* Actor and item throws use this group to look up the launch height offset, with a fallback if the attachment is
 * missing. */
typedef struct DropFrameSelection {
    u8 pad_00[2];
    u8 group_index;
} DropFrameSelection;

#endif
