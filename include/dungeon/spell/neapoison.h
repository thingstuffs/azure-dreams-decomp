#include "dungeon/level/tile_flags.h"
#include "engine/scene.h"
#include "shared/sprite_frame_state.h"
#ifndef DUNGEON_SPELL_NEAPOISON_H
#define DUNGEON_SPELL_NEAPOISON_H
#include "sdk/libc.h"
#include "dungeon/level.h"
#include "dungeon/system.h"

struct SpriteFrameState;
#include "common.h"
#include "engine/node/registration.h"

#include "dungeon/effect/sprite.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "shared/dir_step.h"
#include "shared/gpu_packets.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/effect/spell_effect.h"
#include "sdk/abs.h"
#include "sdk/libgte.h"
#include "dungeon/system/random.h"
struct ObjectNodeHeader;
#include "dungeon/effect/sprite/rising_entries.h"
#include "engine/graphics/sprite_animation.h"
#include "dungeon/effect/fading_motion_helpers.h"
#include "dungeon/player/object.h"
void fade_sprite_and_replay_once(RisingReplaySpriteBody *body, ObjectPosition *unused_position,
                                 SpriteFrameState *sprite);
void spawn_expanding_sprite_above_source(LinkedTargetEffectBody *owner, ObjectPosition *origin);
void animate_and_spawn_expanding_sprite(RadiusDirectionalEffectsBody *body, ObjectPosition *position,
                                        struct SpriteFrameState *sprite);
void create_radius_directional_effects(LinkedTargetEffectBody *owner, ObjectPosition *origin, s16 radius_arg,
                                       u8 *blocked_dirs);
s32 project_and_queue_shaded_line(LinkedTargetEffectBody *line, SpriteFrameState *unused_sprite);
void update_neapoison_spell(LinkedTargetEffectBody *ctrl, ObjectPosition *position, SpriteFrameState *sprite);
#endif
