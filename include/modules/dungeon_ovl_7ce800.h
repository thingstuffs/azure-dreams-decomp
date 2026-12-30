#ifndef DUNGEON_OVL_7CE800_H
#define DUNGEON_OVL_7CE800_H
struct ObjectPosition;
struct SpriteFrameState;
struct ObjectNodeHeader;
struct SlotViewMarkerBody;
struct MarkerTransitionBody;
struct LitMeshSprite;
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#include "dungeon/effect/sprite/unaligned_direction_steps.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/level/scripted_boundary.h"
#include "dungeon/actor/active_action_data.h"
#include "shared/sprite_source.h"
#include "dungeon/item.h"
#include "dungeon/monster/direction_offset.h"
struct LinkedParticleEffectBody;

struct TerrainParticleEmitterBody;
extern const PackedDirectionOffsets dungeon_7ce800_directions;
extern struct SlotViewMarkerBody *view_marker_slots[];
void animate_view_marker_sprite(struct ObjectNodeHeader *unused_first, ObjectPosition *unused_position,
                                SpriteFrameState *sprite);
void create_positioned_view_marker(s16 x, s16 y);
void update_view_marker_turn_and_block_cell(struct SlotViewMarkerBody *body, ObjectPosition *position,
                                            struct LitMeshSprite *mesh);
void create_slot_positioned_effect(s32 x, s32 y, s32 slot);
void trigger_view_marker_rotation(struct MarkerTransitionBody *transition);
void start_view_marker_transition(void);
void mark_selfi_actors(void);
void lift_scripted_map_boundary(void *body);
void create_boundary_lift_updater(void);
void mark_scripted_map_boundary(void);
s32 draw_linked_particle_effect_primitives(struct LinkedParticleEffectBody *body, struct ObjectPosition *position,
                                           struct SpriteFrameState *unused_sprite);
void create_linked_particle_controller(struct ActorRecord *source_actor);
struct ConvergingColorParticleBody;
void converge_particle_position_and_color(struct ConvergingColorParticleBody *transition, ObjectPosition *position,
                                          SpriteFrameState *sprite);
void create_converging_color_particle(struct ObjectNodeHeader *list_head, ObjectPosition *origin,
                                      struct ActorRecord *actor);
void create_owner_attached_color_effect(struct ActorRecord *owner);
struct ReverseDirectionParticleBody;
void update_reverse_direction_particle(struct ReverseDirectionParticleBody *motion, ObjectPosition *position);
void create_reverse_direction_particle(ObjectNodeHeader *source, s16 direction, s32 color);
void begin_kewne_scripted_event(void);
void finish_kewne_scripted_event(void);
s32 move_actor_beside_player(void);
void reset_active_object_action(void);
void emit_scattered_animated_particles(struct TerrainParticleEmitterBody *emitter);
s32 draw_particle_emitter_quads(struct TerrainParticleEmitterBody *body, struct ObjectPosition *unused_position,
                                struct SpriteFrameState *unused_sprite);
void move_sprite_until_animation_finishes(u16 *object_data, ObjectPosition *position, SpriteFrameState *sprite);

#endif
