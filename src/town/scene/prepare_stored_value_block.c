#include "town/scene/home_value_records.h"
#include "town/scene/component_values_data.h"
#include "common.h"
#include "town/scene.h"
#include "town/scene/motion.h"

#include "town/data.h"

u8 *prepare_stored_value_block(void)
{
    u8 **stored_value = &D_80017D4C;

    copy_callback_value_to_destination(*stored_value, home_leading_component_values);
    return *stored_value;
}
