#ifndef DUNGEON_EFFECT_OBJECT_H
#define DUNGEON_EFFECT_OBJECT_H

/* Prototypes of the functions defined in src/dungeon/effect/object/. */
#include "common.h"
struct ActorRecord;
struct ObjectNodeHeader;
struct SpritePartCommand;

/* Payload body shared by the function that creates it and the positioned-effect updater. */
typedef struct PayloadObjectBody {
    /* PAD: Bytes 0x08-0x8B keep the body layout. Nothing uses them after the node is cleared. */
    struct ObjectNodeHeader *owner;
    struct SpritePartCommand *trail_source;
    u8 pad_08[0x84];
    s16 started;
    u16 frames_left;
} PayloadObjectBody;
#include "shared/object_node.h"
void create_oriented_offset_effect(ObjectNodeHeader *owner, struct SpritePartCommand *trail_source, s16 payloadShortValue);

/* Functions and data declared for other files. */
struct DungeonItemEntry;
void *create_egg_bomb_effect(struct ActorRecord *actor, struct DungeonItemEntry *item, s16 unused_dispatch_mode);

#endif
