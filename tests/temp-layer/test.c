#include "stubs.h"
#include TEMP_LAYER_SOURCE
#include <stdio.h>
int main(void) {
    uint16_t excluded[] = {43,44};
    struct temp_layer_config config = {.excluded_positions=excluded,.num_positions=2,.require_prior_idle_ms=1000};
    struct temp_layer_data a = {0}, b = {0};
    struct device da = {.data=&a,.config=&config}, db = {.data=&b,.config=&config};
    temp_layer_init(&da); temp_layer_init(&db);
    assert(temp_layer_handle_event(&da,NULL,8,500,NULL)==0);
    assert(temp_layer_handle_event(&db,NULL,9,500,NULL)==0);
    layer_action_work_cb(NULL);
    assert(a.state.is_active && b.state.is_active && active_layers[8] && active_layers[9]);
    // A timeout belongs to the processor that scheduled it, not instance zero.
    layer_disable_callback(&b.timeouts[9].work.work); layer_action_work_cb(NULL);
    assert(a.state.is_active && !b.state.is_active && active_layers[8] && !active_layers[9]);
    zmk_event_t key = {.type=2,.position={.state=true,.position=43}};
    handle_position_state_changed(&da,&key); assert(a.state.is_active);
    key.position.position=1; handle_position_state_changed(&da,&key); assert(!a.state.is_active);
    // Typing suppresses activation until the configured idle interval expires.
    zmk_event_t typed = {.type=3,.keycode={.state=true,.timestamp=now}};
    handle_keycode_state_changed(&da,&typed);
    temp_layer_handle_event(&da,NULL,8,500,NULL); layer_action_work_cb(NULL); assert(!a.state.is_active);
    now+=1001; temp_layer_handle_event(&da,NULL,8,500,NULL); layer_action_work_cb(NULL); assert(a.state.is_active);
    assert(temp_layer_handle_event(&da,NULL,50,500,NULL)==-EINVAL);
    layer_disable_callback(&a.timeouts[8].work.work); layer_action_work_cb(NULL); assert(!active_layers[8]);
    puts("PASS: two processors, independent activation/timeouts, excluded positions, typing idle, invalid layer");
}
