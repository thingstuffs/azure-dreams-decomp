#ifndef DUNGEON_MONSTER_KEWNE_H
#define DUNGEON_MONSTER_KEWNE_H
#include "shared/sprite_part_command.h"

#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "sdk/libgpu_types.h"



void advance_actor_path_and_facing(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite, ActorRecord *actor);

void update_sleeping_hovering_monster(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor_state);
void advance_kewne_trail_attack(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void advance_kewne_ellipse_attack(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);

void advance_kewne_leap_attack(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);

void update_actor_animation_and_behavior(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *entity);

/* Directional frame entries; the full allocation extent is not inferred. */
extern u8 kewne_direction_frames[];

void create_linked_child_object(ActorRecord *parent_state);
void create_linked_source_object(ActorRecord *source_actor);
/* The ellipse follows the source node and fades when its action phase changes. */
typedef struct KewneEllipseEffect {
    s32 outer_color;
    s32 inner_color;
    u8 pad_08[4];
    s16 *source_facing;
    u8 *source_phase;
    u8 pad_14[2];
    u8 phase_at_spawn;
    u8 state;
    u8 pad_18[4];
    ObjectPosition *source_position;
} KewneEllipseEffect;

/* The ellipse spawns these sprites with a direction and a decaying speed. */
typedef struct KewneMotionSprite {
    /* PAD: Bytes 0x00-0x13, 0x16-0x31 keep the body layout. Nothing uses them after the node is cleared. */
    u8 pad_00[0x14];
    s16 direction;
    u8 pad_16[0x1C];
    s16 speed;
} KewneMotionSprite;

/* Draw area and texture origin prepared when the ellipse starts. */
typedef struct EllipseDrawRegion {
    RECT area;
    s16 texture_u;
    s16 texture_v;
} EllipseDrawRegion;

void advance_directional_effect_motion(KewneMotionSprite *state, ObjectPosition *position);
void spawn_randomized_motion_sprite(struct ObjectNodeHeader *parent, s16 direction, s32 color);
void update_ellipse_ring_effect(KewneEllipseEffect *effect, ObjectPosition *position, SpriteFrameState *sprite);

void create_ellipse_ring_effect(struct ObjectNodeHeader *parent, s16 *source_facing, u8 *source_phase);
void update_kewne_actor(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite);

struct ActorRecord *spawn_kewne_actor(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height);

void update_kewne_recoil(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);

void advance_turn_animation_and_restore_heading(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *animation, ActorRecord *actor);

void start_kewne_attack_action(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

#include "shared/dungeon_moving_views.h"
/* Each linked trail sprite follows its source after a different number of samples. */
typedef struct SpriteTrailHistory {
    u8 pad_00[0xC];
    s16 *source_facing;
    u8 pad_10[7];
    u8 fade_in_done;
    SpriteFrameState *source_sprite;
    ObjectPosition *source_position;
    u16 x_history[3];
    u16 y_history[3];
    u16 z_history[3];
    u8 pad_32[2];
    s16 delay;
} SpriteTrailHistory;

void create_three_trail_objects(struct ObjectNodeHeader *parent, s16 *source_facing);
void update_effect_fade_and_history(SpriteTrailHistory *effect, ObjectPosition *position, SpriteFrameState *sprite);

void update_kewne_charge_counter(ActorRecord *actor_state, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

extern u8 kewne_slot_c_reset_direction_frames[];

extern u8 kewne_defeat_direction_frames[];
extern u8 kewne_ellipse_attack_rise_direction_frames[8];
extern u8 kewne_ellipse_attack_strike_direction_frames[8];
extern u16 kewne_item_action_choice;
extern u8 kewne_leap_attack_direction_frames[];
extern SpritePartCommand kewne_linked_child_sprite_source[1];
extern u8 kewne_linked_ellipse_parameters[12];
extern u8 kewne_trail_attack_leap_direction_frames[];
extern u8 kewne_trail_attack_recover_direction_frames[];
extern u8 kewne_trail_attack_start_direction_frames[];
extern u8 kewne_trail_attack_strike_direction_frames[];
extern u8 kewne_hurt_direction_frames[];
extern u8 kewne_slot_c_hurt_direction_frames[];
extern u8 kewne_slot_c_idle_direction_frames[];
extern u8 kewne_slot_c_sleep_direction_frames[];
extern u8 kewne_slot_c_spell_direction_frames[];
extern u8 kewne_slot_c_turn_direction_frames[];
extern u8 kewne_slot_d_hurt_direction_frames[];
extern u8 kewne_slot_d_idle_direction_frames[];
extern u8 kewne_slot_d_sleep_direction_frames[];
extern u8 kewne_slot_d_spell_direction_frames[];
extern u8 kewne_slot_d_turn_direction_frames[];
extern u8 kewne_slot_f_hurt_direction_frames[];
extern u8 kewne_slot_f_idle_direction_frames[];
extern u8 kewne_slot_f_sleep_direction_frames[];
extern u8 kewne_slot_f_spell_direction_frames[];
extern u8 kewne_slot_f_turn_direction_frames[];
extern u8 kewne_spell_direction_frames[];

void update_actor_animation_and_dispatch_current(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *entity);
void update_actor_behavior_from_position(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *entity);
void update_creature_behavior_animation_and_facing(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *entity);

extern u8 kewne_effect_item_id;
extern u8 kewne_spell_duration_table[];
void update_carried_monster(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
s16 try_kewne_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *visual_data, ActorRecord *actor);

struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;

/* Linked copies of update_carried_monster. */
void func_8017531C(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, struct ActorRecord *);
void func_8017430C(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, struct ActorRecord *);
void func_80173AC0(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, struct ActorRecord *);
void func_80174890(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, struct ActorRecord *);
void func_80174520(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, struct ActorRecord *);
void func_8017412C(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, struct ActorRecord *);
void func_80173F28(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, struct ActorRecord *);
void func_80162574(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, struct ActorRecord *);
void func_8015C574(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, struct ActorRecord *);
void update_kewne_uncached_parent_motion(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, struct ActorRecord *);
void func_80174218(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, struct ActorRecord *);
void update_killer_parent_motion(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, struct ActorRecord *);
void func_80173D10(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, struct ActorRecord *);
void func_80174250(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, struct ActorRecord *);
void func_801737B8(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, struct ActorRecord *);
void func_80174598(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, struct ActorRecord *);
void func_801737C4(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, struct ActorRecord *);
void func_80174060(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, struct ActorRecord *);
void func_801743E8(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, struct ActorRecord *);
void func_80173900(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, struct ActorRecord *);

/* Linked copy of try_kewne_attack. */
s16 func_8015FF9C(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, struct ActorRecord *);

/* Linked copy of start_kewne_attack_action. */
void func_80160234(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, struct ActorRecord *);

/* Linked copy of update_kewne_charge_counter. */
void func_80160358(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, struct ActorRecord *);

/* create_ellipse_ring_effect at 0x8017586C. */
void create_parent_attached_effect(struct ObjectNodeHeader *, s16 *, u8 *);

/* ActorRecord.action_id of this monster; the values below 23 are in enum ActorState. */
enum KewneState {
    KEWNE_STATE_ELLIPSE_ATTACK = 0x17, /* rise with an ellipse ring, dive at the tile ahead and return */
    KEWNE_STATE_LEAP_ATTACK = 0x18, /* lunge along the floor at the tile ahead and slide back */
    KEWNE_STATE_IDLE_TURN = 0x19, /* turn on the spot when the player has stood in the idle pose */
};

/* ActorRecord.action_phase of the attack with the trails (Kewne and the uncached Kewne). */
enum KewneTrailAttackPhase {
    KEWNE_TRAIL_ATTACK_RISE = 0, /* draw back and rise, then create the trails; off screen do the damage at once and go to FINISH */
    KEWNE_TRAIL_ATTACK_LEAP = 1, /* fly forward in an arc */
    KEWNE_TRAIL_ATTACK_STRIKE = 2, /* do the damage at tick 10 and fly on */
    KEWNE_TRAIL_ATTACK_GLIDE_BACK = 3, /* slow down on the way back and sink */
    KEWNE_TRAIL_ATTACK_FINISH = 4, /* stop at the tile centre, spend MP, give control back */
};

/* ActorRecord.action_phase of the attack with the ellipse rings (Kewne and the uncached Kewne). */
enum KewneEllipseAttackPhase {
    KEWNE_ELLIPSE_ATTACK_BEGIN = 0, /* play the sound */
    KEWNE_ELLIPSE_ATTACK_DRAW_BACK = 1, /* draw back; off screen do the damage at once and go to FINISH */
    KEWNE_ELLIPSE_ATTACK_RISE = 2, /* rise, then create the rings, which last until the next phase */
    KEWNE_ELLIPSE_ATTACK_DIVE = 3, /* dive forward and do the damage */
    KEWNE_ELLIPSE_ATTACK_GLIDE_BACK = 4, /* slow down on the way back */
    KEWNE_ELLIPSE_ATTACK_FINISH = 5, /* wait for tick 7 (off screen go on at once), then stop at the tile centre, spend MP, give control back */
};

#endif
