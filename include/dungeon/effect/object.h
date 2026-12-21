#ifndef DUNGEON_EFFECT_OBJECT_H
#define DUNGEON_EFFECT_OBJECT_H

/* Function contracts owned by src/dungeon/effect/object/ (decision 74; maintained by tools/headers). */
#include "common.h"
struct ActorRecord;
struct ObjectNodeHeader;
struct SpritePartCommand;

/* Payload body shared by its allocator and positioned-effect updater. */
typedef struct PayloadObjectBody {
    /* PAD: Bytes 0x08-0x8B keep the body layout. No use after node clearing in source or traces. */
    struct ObjectNodeHeader *owner;
    struct SpritePartCommand *trail_source;
    u8 pad_08[0x84];
    s16 started;
    u16 frames_left;
} PayloadObjectBody;
#include "shared/object_node.h"
void create_oriented_offset_effect(ObjectNodeHeader *owner, struct SpritePartCommand *trail_source, s16 payloadShortValue);

/* Owner declarations appended by tools/headers (append-only; the lines above are hand-kept). */
void *create_egg_bomb_effect(struct ActorRecord *source, s32 *init_value, s16 unused_dispatch_mode);

#endif
