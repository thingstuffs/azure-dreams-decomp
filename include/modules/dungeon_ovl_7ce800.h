#ifndef DUNGEON_OVL_7CE800_H
#define DUNGEON_OVL_7CE800_H
struct ObjectNodeHeader;
struct SlotViewMarkerBody;
struct LitMeshSprite;
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#include "modules/dungeon_native_abi.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/level/scripted_boundary.h"
#include "dungeon/actor/active_action_data.h"
#include "shared/sprite_source.h"
#include "dungeon/item.h"
struct LinkedParticleEffectBody;

struct S_807AFC9C_4;
struct TerrainParticleEmitterBody;
extern const DirectionOffsets dungeon_7ce800_directions;
extern struct SlotViewMarkerBody *view_marker_slots[];
void animate_view_marker_sprite(struct ObjectNodeHeader *unused_first, ObjectPosition *unused_position, SpriteFrameState *sprite);
void create_positioned_view_marker(s16 x, s16 y);
void update_view_marker_rotation(struct SlotViewMarkerBody *body, ObjectPosition *position, struct LitMeshSprite *mesh);
void create_slot_positioned_effect(s16 x, s16 y, s32 slot);
void trigger_view_marker_rotation(void *data);
void start_view_marker_transition(void);
void mark_selfi_actors(void);
void lift_scripted_map_boundary(void *owner);
void create_boundary_lift_updater(void);
void mark_scripted_map_boundary(void);
s32 draw_linked_particle_effect_primitives(struct LinkedParticleEffectBody *body, u16 *origin);
void create_linked_particle_controller(struct ActorRecord *source_actor);
struct ConvergingColorParticleBody;
void converge_particle_position_and_color(struct ConvergingColorParticleBody *transition, ObjectPosition *position, SpriteFrameState *sprite);
void create_converging_color_particle(struct ObjectNodeHeader *spawn_arg, ObjectPosition *origin, struct ActorRecord *actor);
struct OwnerAttachedColorBody;
void update_owner_attached_color_effect(struct OwnerAttachedColorBody *effect, ObjectPosition *position, SpriteFrameState *sprite);
void create_owner_attached_color_effect(struct ActorRecord *owner);
struct ReverseDirectionParticleBody;
void advance_reverse_direction_particle(struct ReverseDirectionParticleBody *motion, ObjectPosition *position);
void create_reverse_direction_particle(ObjectNodeHeader *source, s16 state_value, s32 render_value);
void begin_active_object_action(void);
void finish_active_object_action(void);
s32 move_actor_beside_player(void);
void reset_active_object_action(void);
void emit_scattered_animated_particles(struct TerrainParticleEmitterBody *emitter);
s32 render_particle_effect_object(struct TerrainParticleEmitterBody *body, s32 caller_a1, SpriteFrameState *unused_sprite);
void move_sprite_until_animation_finishes(u16 *object_data, ObjectPosition *motion, SpriteFrameState *sprite);

#endif
