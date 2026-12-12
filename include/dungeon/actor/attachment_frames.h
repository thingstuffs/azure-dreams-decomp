#ifndef DUNGEON_ACTOR_ATTACHMENT_FRAMES_H
#define DUNGEON_ACTOR_ATTACHMENT_FRAMES_H

#include "common.h"

/* Throws and dropped items take their initial height from the source
 * sprite's selected attachment frame. */
typedef struct DropFrameSelection {
    u8 pad_00[2];
    u8 index;
} DropFrameSelection;

typedef struct DropFrame {
    u8 pad_00[4];
    struct SpriteAttachmentEntry *attachments;
} DropFrame;

typedef struct DropSpriteFrames {
    DropFrame **frames;
} DropSpriteFrames;

#endif
