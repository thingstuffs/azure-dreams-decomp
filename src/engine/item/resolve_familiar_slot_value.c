#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/entity.h"

#include "engine/item.h"
#include "slus.h"
extern s32 familiar_record_slots[];
extern int func_80021300(int a0);
extern int card_boot_timeout_operation(int a0);
/* Resolves an indexed value and converts it unless its code is 2. */
int resolve_familiar_slot_value(int index)
{
    s32 value;
    s32 value_code;
    if (is_type_twenty(index)) {
        value = *(s32 *)&((PlayerRecord *)primary_actor_record)->unk_124;
    }
    else {
        value = familiar_record_slots[index];
    }
    value_code = func_80021300(value);
    if (value_code != 2) {
        value = card_boot_timeout_operation(value_code);
    }
    return value;
}
