#ifndef SHARED_TOWN_HANDLER_H
#define SHARED_TOWN_HANDLER_H
struct TownPlayerRecord;

#include "common.h"
#include "shared/town_object.h"
#include "records/Rec_D_80082D58.h"

/* The third argument is the destination carried through the handler helpers. */
void dispatch_selected_entry_if_nonzero(s32 *entries, struct TownPlayerRecord *record, struct SpriteFrameState *sprite);
void forward_selected_entry_value(s32 *values, struct TownPlayerRecord *selector, struct SpriteFrameState *sprite);
void store_entry_and_set_frame(s32 value, struct TownPlayerRecord *record, struct SpriteFrameState *sprite);
void set_sprite_frame_by_view_angle(u8 *sourceBytes, s32 selection, struct SpriteFrameState *sprite);

#endif
