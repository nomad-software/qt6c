// C11 runtime interface for qt6c (liveness handles, GUI-thread checks,
// event-loop posting, signal connection cleanup, and QApplication bootstrap).
#ifndef QT6C_RT_H
#define QT6C_RT_H

#include "qt6c_common.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef void (*qt6c_post_fn)(void *userdata);
typedef void (*qt6c_destroyed_fn)(void *obj);
typedef void (*qt6c_wrong_thread_fn)(void);

// Initialize main-thread tracking (call once from the GUI thread before Qt calls).
void qt6c_rt_init(void);
void qt6c_rt_set_wrong_thread_cb(qt6c_wrong_thread_fn cb);
void qt6c_rt_set_destroyed_cb(qt6c_destroyed_fn cb);

// Thread & application helpers.
bool qt6c_rt_is_gui_thread(void);
void qt6c_rt_check_gui_thread(void);
bool qt6c_rt_app_exists(void);
bool qt6c_rt_post(qt6c_post_fn fn, void *userdata, qt6c_destroy_fn destroy);
void qt6c_rt_process_events(void);

// QObject & connection helpers.
void qt6c_rt_watch(void *obj);
bool qt6c_rt_has_parent(void *obj);
bool qt6c_rt_dying(void *obj);
const char *qt6c_rt_class_name(void *obj);
void qt6c_rt_delete_qobject(void *obj);
void qt6c_rt_disconnect(void *conn);
void qt6c_rt_free_connection(void *conn);
void qt6c_rt_notify_dead(void *obj);

// Allocation helpers for C / Lumen callers and callbacks.
qt6c_str qt6c_alloc_str(const char *data, ptrdiff_t len);
void qt6c_free_str(qt6c_str s);
void qt6c_free_list(qt6c_list l);
void qt6c_free_strlist(qt6c_list l);
void qt6c_free_map(qt6c_map m);

// Generational handle table (liveness-checked QObject / plain-object handles).
// A zero handle {0, 0} represents null.
typedef enum {
    QT6C_OWN_OWNED = 0,
    QT6C_OWN_PARENTED = 1,
    QT6C_OWN_BORROWED = 2,
} qt6c_own_state;

qt6c_handle qt6c_h_wrap(void *ptr, bool is_qobject, int32_t own_state);
bool qt6c_h_is_null(qt6c_handle h);
bool qt6c_h_alive(qt6c_handle h);
// Returns the live raw pointer, or NULL if h is null or dead.
void *qt6c_h_try_ptr(qt6c_handle h);
// Returns a static human-readable reason why h is invalid/dead, or NULL if alive.
const char *qt6c_h_dead_reason(qt6c_handle h);
void qt6c_h_set_state(qt6c_handle h, int32_t own_state);
int32_t qt6c_h_state(qt6c_handle h);
// Deletes the underlying object (using deleter, or qt6c_rt_delete_qobject if NULL)
// and marks the handle dead. Returns false if the handle was already dead.
bool qt6c_h_delete(qt6c_handle h, void (*deleter)(void *));
// Marks the handle dead without deleting C++ memory (e.g. after deleteLater or
// non-watched deletion).
void qt6c_h_mark_dead(qt6c_handle h);

// Widgets-module helpers (linked from libqt6c_qtwidgets).
typedef struct {
    uint8_t *data;
    int32_t width;
    int32_t height;
} qt6c_rgba;

void *qt6c_application_new(const char *args, const ptrdiff_t *lens, ptrdiff_t n);
qt6c_rgba qt6c_tools_grab(void *widget);
void qt6c_rgba_free(qt6c_rgba img);

#ifdef __cplusplus
}
#endif

#endif
