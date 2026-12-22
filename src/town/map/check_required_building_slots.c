#include "town/map/building_grid_g00638.h"
#include "common.h"
#include "town/map.h"
#include "modules/town_ovl_3fe0d0_p00.h"



#include "shared/object_node.h"
#include "town/data.h"

/* Checks fixed value pairs and requires all four table values among five indexed pairs. */
s32 check_required_building_slots(void)
{
    TownFiveWords pair_indices = building_pair_indices;
    TownFourWords required_values = required_building_slot_values;
    u8 *pair_base;
    s32 required_value;
    s32 required_num;
    s32 pair_num;
    u8 *data_base;
    s32 pair_count;
    s32 expected_value;

    expected_value = 3;
    if (D_800133BA != expected_value) {
        pair_base = D_80010000.save_image;
        if (pair_base[0x33BB] != expected_value) {
            return 0;
        }
    }
    expected_value = 0x29;
    if (D_800133E6 != expected_value) {
        pair_base = D_80010000.save_image;
        if (pair_base[0x33E7] != expected_value) {
            goto return_zero;
        }
    }
    expected_value = 7;
    if (D_800133C8 != expected_value) {
        pair_base = D_80010000.save_image;
        if (pair_base[0x33C9] != expected_value) {
            goto return_zero;
        }
    }
    expected_value = 10;
    if (D_800133A6 != expected_value) {
        pair_base = D_80010000.save_image;
        if (pair_base[0x33A7] != expected_value) {
return_zero:
            return 0;
        }
    }
    required_num = 0;
    data_base = (u8 *)0x80010000;
    pair_count = 5;
    do {
        pair_num = 0;
        required_value = required_values.value[required_num];
        do {
            pair_base = (u8 *)((u32)(pair_indices.value[pair_num] * 2) + (unsigned long)data_base);
            if ((pair_base[0x33A4] == required_value) || (pair_base[0x33A5] == required_value)) {
                break;
            }
            pair_num++;
        } while (pair_num < 5);
        if (pair_num == pair_count) {
            goto return_zero;
        }
        required_num++;
    } while (required_num < 4);
    return 1;
}
