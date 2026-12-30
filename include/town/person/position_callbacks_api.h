#ifndef TOWN_PERSON_POSITION_CALLBACKS_API_H
#define TOWN_PERSON_POSITION_CALLBACKS_API_H
#include "common.h"
struct ObjectPosition;

/* Place a sprite relative to its owner or move a person toward an offset town target. */
#include "shared/sprite_frame_state.h"
#include "shared/vector.h"
struct ObjectNodeHeader;
/* Body of the dimmed sprite that follows an owner node: create_gray_sprite_following_owner allocates it,
 * stores the owner node and installs place_at_owner_sprite_offset, which places it at the owner's
 * position and sprite offset. */
typedef struct GraySpriteUserBody {
    /* PAD: Bytes 0x00-0x9B keep the body layout. Nothing uses them after the node is cleared. */
    /* 0x00 */ u8 pad_00[0x9C];
    /* 0x9C */ struct ObjectNodeHeader *owner;
} GraySpriteUserBody;
void place_at_owner_sprite_offset(GraySpriteUserBody *sprite_user, struct ObjectPosition *position,
                                  SpriteFrameState *sprite);
struct TownObjectRecord;
void move_toward_offset_town_position(struct TownObjectRecord *actor, struct ObjectPosition *position,
                                      struct SpriteFrameState *sprite);

#endif
