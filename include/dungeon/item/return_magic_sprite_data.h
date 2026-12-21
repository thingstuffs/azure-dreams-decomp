#ifndef DUNGEON_ITEM_RETURN_MAGIC_SPRITE_DATA_H
#define DUNGEON_ITEM_RETURN_MAGIC_SPRITE_DATA_H
#include "shared/sprite_part_command.h"

#include "common.h"

struct ObjectNodeHeader;
struct ActorRecord;
extern struct ActorRecord *return_magic_effect_object;
extern struct ObjectNodeHeader *return_magic_fade_object;

/* Stack block both return magic routines pass to draw_transformed_sprite_with_clip_rect: the packed clip rectangle
 * (origin and extent words, also the RECT given to SetDrawArea) and the screen position of the drawn sprite. */
typedef struct ReturnMagicClipDraw {
    s32 clip_origin_xy;
    s32 clip_extent_wh;
    s16 screen_x;
    s16 screen_y;
} ReturnMagicClipDraw;

/* Sprite source installed by the return magic actor effects. */
extern SpritePartCommand return_magic_sprite_data[];

#endif
