#ifndef DUNGEON_OVL_7CE800_H
#define DUNGEON_OVL_7CE800_H
struct ObjectNodeHeader;
struct SlotViewMarkerBody;
struct LitMeshSprite;
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "m2c_compat.h"
#include "shared/entity.h"
#include "modules/dungeon_native_abi.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/level/scripted_boundary.h"
extern ObjectNodeHeader *active_action_object; /* first actor node create_kewne_actor_at_tile allocates; readers take NODE_BODY of it */
#include "shared/sprite_source.h"
struct LinkedParticleEffectBody;

struct S_807AFC9C_4;
struct S_807B09A0_0;
/* ABI view of this overlay's packed unit direction table. */
typedef struct DirectionOffsets {
    u16 x0;
    u16 y0;
    u16 x1;
    u16 y1;
    u16 x2;
    u16 y2;
    u16 x3;
    u16 y3;
    u16 x4;
    u16 y4;
    u16 x5;
    u16 y5;
    u16 x6;
    u16 y6;
    u16 x7;
    u16 y7;
} __attribute__((packed)) DirectionOffsets;
extern const DirectionOffsets dungeon_7ce800_directions;
extern struct SlotViewMarkerBody *view_marker_slots[];
void animate_view_marker_sprite(struct ObjectNodeHeader *unused_first, ObjectPosition *unused_second, SpriteFrameState *value);
void create_positioned_view_marker(s16 x, s16 y);
void update_view_marker_rotation(struct SlotViewMarkerBody *state, ObjectPosition *position, struct LitMeshSprite *target);
void create_slot_positioned_effect(s16 x, s16 y, s32 slot);
void trigger_view_marker_rotation(void *data);
void start_view_marker_transition(void);
void mark_selfi_actors(void);
void lift_scripted_map_boundary(void *owner);
void create_boundary_lift_updater(void);
void mark_scripted_map_boundary(void);
s32 draw_linked_particle_effect_primitives(struct LinkedParticleEffectBody *object, u16 *origin);
void create_linked_particle_controller(void *sourceData);
struct ConvergingColorParticleBody;
void converge_particle_position_and_color(struct ConvergingColorParticleBody *transition, ObjectPosition *position, SpriteFrameState *color);
void create_converging_color_particle(struct ObjectNodeHeader *spawn_arg, ObjectPosition *origin, struct S_807AFC9C_4 *source);
struct OwnerAttachedColorBody;
void update_owner_attached_color_effect(struct OwnerAttachedColorBody *effect, ObjectPosition *position, SpriteFrameState *tint);
void create_owner_attached_color_effect(void *parent_data);
struct ReverseDirectionParticleBody;
void advance_reverse_direction_particle(struct ReverseDirectionParticleBody *motion, ObjectPosition *position);
void create_reverse_direction_particle(EntityRec *source, s16 state_value, s32 render_value);
void begin_active_object_action(void);
#include "dungeon/item.h"
void finish_active_object_action(void);
s32 move_actor_beside_player(void);
void reset_active_object_action(void);
void emit_scattered_animated_particles(struct S_807B09A0_0 *emitter);
s32 render_particle_effect_object(struct S_807B09A0_0 *object, s32 caller_a1, SpriteFrameState *caller_a2);
void move_sprite_until_animation_finishes(u16 *object_data, ObjectPosition *motion, SpriteFrameState *update_state);
/* ABI view of the local projection word passed to the GTE helper. */
typedef struct {
    s32 projection_flag;
} ParticleProjectionWork;

#endif
