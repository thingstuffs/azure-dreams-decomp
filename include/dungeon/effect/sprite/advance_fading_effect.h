#include "dungeon/level/tile_flags.h"
#include "engine/scene.h"
#include "shared/sprite_frame_state.h"
#ifndef DUNGEON_OVL_188298C_H
#define DUNGEON_OVL_188298C_H
#include "sdk/libc.h"
#include "dungeon/level.h"
#include "dungeon/system.h"

struct SpriteFrameState;
#include "common.h"

#include "dungeon/effect/sprite.h"
#include "m2c_compat.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "records/Rec_D_80082E80.h"
#include "shared/dir_step.h"
#include "shared/gpu_packets.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/effect/spell_effect.h"
#include "sdk/abs.h"
#include "sdk/libgte.h"
struct ObjectNodeHeader;
typedef struct ovl_188298c_818632E4_Lookup {
    u8 pad00[8];
    void *key;
    u8 pad0C[8];
    u16 flags;
    u8 pad16[14];
    u8 cell_x;
    u8 cell_y;
} ovl_188298c_818632E4_Lookup;
typedef struct ovl_188298c_818632E4_RootPrefix {
    u8 pad00[8];
    ObjectPosition *motion;
    SpriteFrameState *lookup;
} ovl_188298c_818632E4_RootPrefix;
extern s32 check_entity_interaction_compatibility(void *kind, void *actor);
extern s32 generate_random_value(void);
#include "dungeon/effect/sprite/rising_entries.h"
extern void advance_sprite_animation_and_textures(void *a0);
extern void select_record_entry_and_value(void *state, void *entries, short index);
extern s32 register_node(); /* Unprototyped: two, three or four arguments; retail reads only the node and draw key. */
extern s32 check_left_tile_and_center_height(s32, s32, s16);
extern s16 get_surface_height_at_record(void *);
extern u8 countdown_sprite_entries[];
static __inline__ s32 first_delta_s32_s32(s32 end, s32 start);
void apply_status_to_nearby_actors(s32 x, s32 y, void *kind, s32 flags);
void fade_sprite_and_replay_once(RisingReplaySpriteBody *state, void *unused, SpriteFrameState *effect);
void spawn_rising_sprite_at_source(LinkedTargetEffectBody *owner, ObjectPosition *source);
void animate_and_spawn_rising_sprite(RadiusDirectionalEffectsBody *state, ObjectPosition *context,struct SpriteFrameState *target);
void create_radius_directional_effects(LinkedTargetEffectBody *owner, ObjectPosition *origin_arg, s16 radius_arg, u8 *blocked_dirs);
s32 project_and_queue_shaded_line(LinkedTargetEffectBody *line, SpriteFrameState *unused_render_context);
void move_to_linked_object(LinkedTargetEffectBody *ctrl, ObjectPosition *motion, SpriteFrameState *render_data);
#endif
