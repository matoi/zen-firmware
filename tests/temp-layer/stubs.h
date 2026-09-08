#pragma once
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <errno.h>
#define ZMK_KEYMAP_LAYERS_LEN 10
#define CONFIG_ZMK_INPUT_PROCESSOR_TEMP_LAYER_MAX_ACTION_EVENTS 16
#define CONFIG_ZMK_LOG_LEVEL 0
#define K_FOREVER 0
#define K_NO_WAIT 0
#define K_MSEC(x) (x)
#define LOG_MODULE_DECLARE(...)
#define LOG_ERR(...)
#define LOG_WRN(...)
#define LOG_DBG(...)
#define ZMK_LISTENER(...)
#define ZMK_SUBSCRIPTION(...)
#define ZMK_EV_EVENT_BUBBLE 0
#define ZMK_INPUT_PROC_CONTINUE 0
#define DT_INST_FOREACH_STATUS_OKAY(fn)
#define CONTAINER_OF(ptr, type, field) ((type *)((char *)(ptr) - offsetof(type, field)))
struct device { void *data; const void *config; };
struct k_mutex { int unused; };
struct k_work { void (*callback)(struct k_work *); };
struct k_work_delayable { struct k_work work; bool pending; };
struct queue { unsigned char values[16][64]; size_t size; int read, write; };
#define K_MSGQ_DEFINE(name, size_, ...) struct queue name = {.size = size_}
#define K_WORK_DEFINE(name, fn) struct k_work name = {.callback = fn}
static int k_mutex_lock(struct k_mutex *m, int t) { return 0; }
static int k_mutex_unlock(struct k_mutex *m) { return 0; }
static void k_mutex_init(struct k_mutex *m) {}
static int k_msgq_put(struct queue *q, const void *item, int t) {
    assert(q->write - q->read < 16); assert(q->size <= 64);
    memcpy(q->values[q->write++ % 16], item, q->size); return 0;
}
static int k_msgq_get(struct queue *q, void *item, int t) {
    if(q->read == q->write) return -1;
    memcpy(item, q->values[q->read++ % 16], q->size); return 0;
}
static int k_work_submit(struct k_work *w) { return 0; }
static void k_work_init_delayable(struct k_work_delayable *w, void (*cb)(struct k_work *)) {w->work.callback=cb;w->pending=false;}
static int k_work_reschedule(struct k_work_delayable *w, int t) {w->pending=true;return 0;}
static int k_work_cancel_delayable(struct k_work_delayable *w) {w->pending=false;return 0;}
static struct k_work_delayable *k_work_delayable_from_work(struct k_work *w) {return CONTAINER_OF(w,struct k_work_delayable,work);}
static int64_t now = 2000;
static int64_t k_uptime_get(void) {return now;}
static bool active_layers[10];
static int zmk_keymap_layer_activate(uint8_t n) {active_layers[n]=true;return 0;}
static int zmk_keymap_layer_deactivate(uint8_t n) {active_layers[n]=false;return 0;}
static bool zmk_keymap_layer_active(uint8_t n) {return active_layers[n];}
static uint8_t zmk_keymap_layer_index_to_id(uint8_t n) {return n;}
struct zmk_position_state_changed {bool state;uint32_t position;};
struct zmk_keycode_state_changed {bool state;int64_t timestamp;};
typedef struct {int type;struct zmk_position_state_changed position;struct zmk_keycode_state_changed keycode;} zmk_event_t;
static const void *as_zmk_layer_state_changed(const zmk_event_t *e) {return e->type==1?e:NULL;}
static const struct zmk_position_state_changed *as_zmk_position_state_changed(const zmk_event_t *e) {return e->type==2?&e->position:NULL;}
static const struct zmk_keycode_state_changed *as_zmk_keycode_state_changed(const zmk_event_t *e) {return e->type==3?&e->keycode:NULL;}
struct input_event {int unused;};
struct zmk_input_processor_state {int unused;};
struct zmk_input_processor_driver_api {int (*handle_event)(const struct device *,struct input_event *,uint32_t,uint32_t,struct zmk_input_processor_state *);};
