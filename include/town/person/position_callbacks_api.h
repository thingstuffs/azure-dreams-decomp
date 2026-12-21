#ifndef TOWN_PERSON_POSITION_CALLBACKS_API_H
#define TOWN_PERSON_POSITION_CALLBACKS_API_H
#include "common.h"
struct ObjectPosition;

/* Owner declarations appended by tools/headers (append-only; the lines above are hand-kept). */
#include "shared/sprite_frame_state.h"
#include "shared/vector.h"
struct ObjectNodeHeader;
/* Body of the dimmed sprite that follows an owner node: create_gray_sprite_user_object allocates it,
 * stores the owner node and installs place_at_owner_sprite_offset, which places it at the owner's
 * position and sprite offset. */
typedef struct GraySpriteUserBody {
    /* PAD: Bytes 0x00-0x9B keep the body layout. No use after node clearing in source or traces. */
    /* 0x00 */ u8 pad_00[0x9C];
    /* 0x9C */ struct ObjectNodeHeader *owner;
} GraySpriteUserBody;
void place_at_owner_sprite_offset(GraySpriteUserBody *object, struct ObjectPosition *out_pos, SpriteFrameState *state);
struct TownObjectRecord;
void move_toward_offset_town_position(struct TownObjectRecord *actor, struct ObjectPosition *position, struct SpriteFrameState *completion_arg);

#endif
