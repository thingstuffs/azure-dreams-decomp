#ifndef DUNGEON_ITEM_RETURN_MAGIC_SPRITE_DATA_H
#define DUNGEON_ITEM_RETURN_MAGIC_SPRITE_DATA_H
#include "shared/gpu_packets.h"
#include "shared/sprite_part_command.h"

#include "common.h"

struct ObjectNodeHeader;
struct ActorRecord;
extern struct ActorRecord *return_magic_effect_object;
extern struct ObjectNodeHeader *return_magic_fade_object;

/* Stack block both return magic routines pass to draw_transformed_sprite_with_clip_rect: the clip rectangle
 * (written as two words, also given to SetDrawArea) and the screen position of the drawn sprite. */
typedef struct ReturnMagicClipDraw {
    GpuRectBuffer clip;
    s16 screen_x;
    s16 screen_y;
} ReturnMagicClipDraw;

/* Sprite source installed by the return magic actor effects. */
extern SpritePartCommand return_magic_sprite_data[];

#endif
