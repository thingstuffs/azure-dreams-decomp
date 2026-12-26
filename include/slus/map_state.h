#ifndef SLUS_MAP_STATE_H
#define SLUS_MAP_STATE_H

#include "engine/message.h"

struct MapRuntimeState;
struct CdReadCommand;
typedef void (*MapChangeCallback)(struct MapRuntimeState *, struct CdReadCommand *);

struct TownRectangle;

struct InputRecord {
    s16 scene_selector; /* SCENE_TOWN: map_index selects a row of town_building_records; SCENE_PLACE: of town_map_variants */
    s16 map_index;
    u16 x_offset;
    u16 y_offset;
    struct CdReadCommand *descriptor;
    MapChangeCallback callback;
    u16 facing_index;
    u16 alternate;
};

/* Map transitions copy the entire pending record to the active one (0x30 bytes on PS1). */
typedef struct MapRuntimeState {
    struct CdReadCommand *loaded_descriptor;
    struct CdReadCommand *next_descriptor;
    u8 pad_08[4];
    u16 facing_angle;
    s16 alternate;
    struct TownRectangle *position;
    u16 x_offset;
    u16 y_offset;
    s16 scene_selector;
    s16 map_index;
    ScriptNative *service_handlers;
    void **variable_addresses;
    MapChangeCallback callback;
    u16 previous_scene_selector;
    s16 previous_map_index;
    u8 pad_2C[4];
} MapRuntimeState;

extern MapRuntimeState map_runtime_state;
extern MapRuntimeState map_change_state;

#endif
