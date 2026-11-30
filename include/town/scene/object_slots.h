#ifndef TOWN_SCENE_OBJECT_SLOTS_H
#define TOWN_SCENE_OBJECT_SLOTS_H
#include "shared/town_object.h"

/* Scene object callbacks that register fixed scene slots. */
struct SpriteFrameState;

void initialize_scene_slot_1_context(TownObjectRecord *object, ObjectPosition *unused, struct SpriteFrameState *context);
void init_fon_person(TownObjectRecord *object, ObjectPosition *unused, struct SpriteFrameState *context);
void initialize_scene_slot_3(TownObjectRecord *object, ObjectPosition *unused, struct SpriteFrameState *context);
void initialize_scene_slot_52_context(TownObjectRecord *object, ObjectPosition *unused, struct SpriteFrameState *context);
void initialize_scene_slot_54(TownObjectRecord *object, ObjectPosition *unused, struct SpriteFrameState *context);
void initialize_scene_slot_56(TownObjectRecord *object, ObjectPosition *unused, struct SpriteFrameState *context);
void initialize_scene_slot_60_context(TownObjectRecord *object, ObjectPosition *unused, struct SpriteFrameState *context);
void initialize_scene_slot_41_context(TownObjectRecord *object, ObjectPosition *unused, struct SpriteFrameState *context);
void initialize_scene_slot_42_context(TownObjectRecord *object, ObjectPosition *unused, struct SpriteFrameState *context);
void initialize_scene_slot_27(TownObjectRecord *object, ObjectPosition *unused, struct SpriteFrameState *context);
void init_mother_person(TownObjectRecord *object, ObjectPosition *unused, struct SpriteFrameState *context);
void initialize_scene_slot_59_context(TownObjectRecord *object, ObjectPosition *unused, struct SpriteFrameState *context);
void initialize_scene_slot_31(TownObjectRecord *object, ObjectPosition *unused, struct SpriteFrameState *context);
void initialize_scene_slot_68(TownObjectRecord *object, ObjectPosition *unused, struct SpriteFrameState *context);
void init_mia_pool_person(TownObjectRecord *object, ObjectPosition *unused, struct SpriteFrameState *context);
void init_vivian_pool_person(TownObjectRecord *object, ObjectPosition *unused, struct SpriteFrameState *context);
void initialize_scene_slot_11_context(TownObjectRecord *object, ObjectPosition *unused, struct SpriteFrameState *context);
void init_patty_pool_person(TownObjectRecord *object, ObjectPosition *unused, struct SpriteFrameState *context);
void init_fur_pool_person(TownObjectRecord *object, ObjectPosition *unused, struct SpriteFrameState *context);
void initialize_scene_slot_13(TownObjectRecord *object, ObjectPosition *unused, struct SpriteFrameState *context);
void init_ghosh_sibling_pool_person(TownObjectRecord *object, ObjectPosition *unused, struct SpriteFrameState *context);
void init_ghosh_pool_person(TownObjectRecord *object, ObjectPosition *unused, struct SpriteFrameState *context);
void init_cellist_person(TownObjectRecord *object, ObjectPosition *unused, struct SpriteFrameState *context);

#include "town/scene/motion.h"

void initialize_scene_slot_16(TownObjectRecord *object, ObjectPosition *unused, struct SpriteFrameState *context);

void initialize_scene_slot_41(TownObjectRecord *object, ObjectPosition *unused, struct SpriteFrameState *context);

void initialize_scene_slot_42(TownObjectRecord *object, ObjectPosition *unused, struct SpriteFrameState *context);

extern u8 D_800D51C8[];
extern u8 D_800D51D0[];
extern u8 D_800D51F8[];
extern u8 D_800D51FC[];
extern u8 D_800D5A50[];
extern u8 D_800D5A58[];
extern u8 D_800D5A80[];
extern u8 D_800D5A84[];
extern u8 D_800D5D18[];
extern u8 D_800D5D20[];
extern u8 D_800D5D48[];
extern u8 D_800D5D4C[];
extern u8 D_800D5E80[];
extern u8 D_800D5E88[];
extern u8 D_800D5EB0[];
extern u8 D_800D5EB4[];
extern u8 D_800D5F68[];
extern u8 D_800D5F70[];
extern u8 D_800D5F98[];
extern u8 D_800D5F9C[];
extern u8 D_800D600C[];
extern u8 D_800D6014[];
extern u8 D_800D603C[];
extern u8 D_800D6048[];
extern u8 D_800D63BC[];
extern u8 D_800D63C4[];
extern u8 D_800D63EC[];
extern u8 D_800D63F0[];
extern u8 D_800D6490[];
extern u8 D_800D6498[];
extern u8 D_800D64C0[];
extern u8 D_800D64C4[];
extern u8 D_800D77C0[];
extern u8 D_800D77C8[];
extern u8 D_800D77F0[];
extern u8 D_800D77F4[];
extern u8 D_800D78C8[];
extern u8 D_800D78D0[];
extern u8 D_800D78F8[];
extern u8 D_800D78FC[];
extern u8 D_800D793C[];
extern u8 D_800D7944[];
extern u8 D_800D796C[];
extern u8 D_800D7970[];
extern u8 D_800D79B0[];
extern u8 D_800D79B8[];
extern u8 D_800D79E0[];
extern u8 D_800D79E4[];
extern u8 D_800D7A24[];
extern u8 D_800D7A2C[];
extern u8 D_800D7A54[];
extern u8 D_800D7A58[];
extern u8 D_800D7A98[];
extern u8 D_800D7AA0[];
extern u8 D_800D7AC8[];
extern u8 D_800D7ACC[];
extern u8 D_800D7B0C[];
extern u8 D_800D7B14[];
extern u8 D_800D7B3C[];
extern u8 D_800D7B40[];
extern u8 D_800D7B80[];
extern u8 D_800D7B88[];
extern u8 D_800D7BB0[];
extern u8 D_800D7BB4[];
extern u8 D_800D7BF4[];
extern u8 D_800D7BFC[];
extern u8 D_800D7C24[];
extern u8 D_800D7C28[];
extern u8 D_800D7C7C[];
extern u8 D_800D7C84[];
extern u8 D_800D7CAC[];
extern u8 D_800D7CB0[];
#endif
