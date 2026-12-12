#include "qt6c/qt6c_rt.h"

#include <QtCore/QCoreApplication>
#include <QtCore/QEventLoop>
#include <QtCore/QMetaObject>
#include <QtCore/QObject>
#include <QtCore/QThread>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace {

std::thread::id g_main_thread = std::this_thread::get_id();
qt6c_wrong_thread_fn g_wrong_thread_cb = nullptr;
qt6c_destroyed_fn g_destroyed_cb = nullptr;

// Watched QObjects so we only attach destroyed() once per live pointer.
std::unordered_set<QObject *> g_watched;

struct HandleSlot {
    void *ptr = nullptr;
    uint32_t gen = 1;
    uint8_t state = QT6C_OWN_OWNED;
    bool alive = false;
    bool is_qobject = false;
};

// Slot 0 is reserved for the null handle {0, 0}.
std::vector<HandleSlot> g_slots(1);
std::vector<uint32_t> g_free_slots;
std::unordered_map<void *, uint32_t> g_ptr_to_slot;

void invalidate_ptr(void *obj) {
    auto it = g_ptr_to_slot.find(obj);
    if (it != g_ptr_to_slot.end()) {
        uint32_t idx = it->second;
        g_ptr_to_slot.erase(it);
        if (idx > 0 && idx < g_slots.size()) {
            HandleSlot &s = g_slots[idx];
            s.alive = false;
            s.ptr = nullptr;
            s.gen++;
            if (s.gen == 0) s.gen = 1;
            g_free_slots.push_back(idx);
        }
    }
    if (g_destroyed_cb) {
        g_destroyed_cb(obj);
    }
}

struct DPeek : QObject {
    static QObjectData *of(QObject *o) { return (o->*(&DPeek::d_ptr)).data(); }
};

} // namespace

extern "C" {

void qt6c_rt_init(void) {
    g_main_thread = std::this_thread::get_id();
}

void qt6c_rt_set_wrong_thread_cb(qt6c_wrong_thread_fn cb) {
    g_wrong_thread_cb = cb;
}

void qt6c_rt_set_destroyed_cb(qt6c_destroyed_fn cb) {
    g_destroyed_cb = cb;
}

bool qt6c_rt_is_gui_thread(void) {
    QCoreApplication *app = QCoreApplication::instance();
    if (app) {
        return QThread::currentThread() == app->thread();
    }
    return std::this_thread::get_id() == g_main_thread;
}

void qt6c_rt_check_gui_thread(void) {
    QCoreApplication *app = QCoreApplication::instance();
    if (app && QThread::currentThread() != app->thread()) {
        if (g_wrong_thread_cb) {
            g_wrong_thread_cb();
            return;
        }
        std::fprintf(stderr, "qt6c: Qt GUI call made from a non-GUI thread\n");
        std::abort();
    }
}

bool qt6c_rt_app_exists(void) {
    return QCoreApplication::instance() != nullptr;
}

bool qt6c_rt_post(qt6c_post_fn fn, void *userdata, qt6c_destroy_fn destroy) {
    QCoreApplication *app = QCoreApplication::instance();
    if (!app || !fn) {
        if (destroy) destroy(userdata);
        return false;
    }
    auto g = std::make_shared<qt6c_cb_guard>(userdata, destroy);
    return QMetaObject::invokeMethod(app, [fn, g]() { fn(g->userdata); }, Qt::QueuedConnection);
}

void qt6c_rt_process_events(void) {
    QCoreApplication::processEvents(QEventLoop::AllEvents);
}

void qt6c_rt_watch(void *obj) {
    if (!obj) return;
    QObject *o = static_cast<QObject *>(obj);
    if (!g_watched.insert(o).second) {
        return;
    }
    static QObject *ctx = new QObject;
    QObject::connect(o, &QObject::destroyed, ctx, [o]() {
        g_watched.erase(o);
        invalidate_ptr(static_cast<void *>(o));
    });
}

bool qt6c_rt_has_parent(void *obj) {
    return obj && static_cast<QObject *>(obj)->parent() != nullptr;
}

bool qt6c_rt_dying(void *obj) {
    return obj && DPeek::of(static_cast<QObject *>(obj))->wasDeleted;
}

const char *qt6c_rt_class_name(void *obj) {
    if (!obj) return "";
    return static_cast<QObject *>(obj)->metaObject()->className();
}

void qt6c_rt_delete_qobject(void *obj) {
    delete static_cast<QObject *>(obj);
}

void qt6c_rt_disconnect(void *conn) {
    if (!conn) return;
    auto *c = static_cast<QMetaObject::Connection *>(conn);
    QObject::disconnect(*c);
}

void qt6c_rt_free_connection(void *conn) {
    delete static_cast<QMetaObject::Connection *>(conn);
}

void qt6c_rt_notify_dead(void *obj) {
    if (!obj) return;
    invalidate_ptr(obj);
}

qt6c_str qt6c_alloc_str(const char *data, ptrdiff_t len) {
    qt6c_str s;
    s.len = len;
    s.data = static_cast<char *>(std::malloc(len > 0 ? size_t(len) : 1));
    if (len > 0 && data) {
        std::memcpy(s.data, data, size_t(len));
    }
    return s;
}

void qt6c_free_str(qt6c_str s) { std::free(s.data); }
void qt6c_free_list(qt6c_list l) { std::free(l.data); }
void qt6c_free_strlist(qt6c_list l) { qt6c_strlist_free(l); }
void qt6c_free_map(qt6c_map m) { qt6c_map_free(m); }

qt6c_handle qt6c_h_wrap(void *ptr, bool is_qobject, int32_t own_state) {
    if (!ptr) {
        return qt6c_handle{0, 0};
    }
    if (is_qobject) {
        qt6c_rt_watch(ptr);
    }
    auto it = g_ptr_to_slot.find(ptr);
    if (it != g_ptr_to_slot.end()) {
        uint32_t idx = it->second;
        HandleSlot &s = g_slots[idx];
        if (own_state == QT6C_OWN_PARENTED && s.state == QT6C_OWN_OWNED) {
            s.state = QT6C_OWN_PARENTED;
        }
        return qt6c_handle{idx, s.gen};
    }
    uint32_t idx = 0;
    if (!g_free_slots.empty()) {
        idx = g_free_slots.back();
        g_free_slots.pop_back();
    } else {
        idx = static_cast<uint32_t>(g_slots.size());
        g_slots.emplace_back();
    }
    HandleSlot &s = g_slots[idx];
    s.ptr = ptr;
    s.state = static_cast<uint8_t>(own_state);
    s.alive = true;
    s.is_qobject = is_qobject;
    g_ptr_to_slot[ptr] = idx;
    return qt6c_handle{idx, s.gen};
}

bool qt6c_h_is_null(qt6c_handle h) {
    return h.slot == 0 && h.gen == 0;
}

bool qt6c_h_alive(qt6c_handle h) {
    if (h.slot == 0 || h.slot >= g_slots.size()) return false;
    const HandleSlot &s = g_slots[h.slot];
    return s.alive && s.gen == h.gen && s.ptr != nullptr;
}

void *qt6c_h_try_ptr(qt6c_handle h) {
    if (!qt6c_h_alive(h)) return nullptr;
    return g_slots[h.slot].ptr;
}

const char *qt6c_h_dead_reason(qt6c_handle h) {
    if (h.slot == 0 && h.gen == 0) {
        return "null Qt object handle";
    }
    if (qt6c_h_alive(h)) {
        return nullptr;
    }
    return "Qt object handle was destroyed (use-after-free prevented)";
}

void qt6c_h_set_state(qt6c_handle h, int32_t own_state) {
    if (!qt6c_h_alive(h)) return;
    g_slots[h.slot].state = static_cast<uint8_t>(own_state);
}

int32_t qt6c_h_state(qt6c_handle h) {
    if (!qt6c_h_alive(h)) return -1;
    return static_cast<int32_t>(g_slots[h.slot].state);
}

bool qt6c_h_delete(qt6c_handle h, void (*deleter)(void *)) {
    if (!qt6c_h_alive(h)) return false;
    HandleSlot &s = g_slots[h.slot];
    void *ptr = s.ptr;
    bool is_qobj = s.is_qobject;
    if (is_qobj && qt6c_rt_dying(ptr)) {
        return false;
    }
    invalidate_ptr(ptr);
    if (deleter) {
        deleter(ptr);
    } else if (is_qobj) {
        delete static_cast<QObject *>(ptr);
    }
    return true;
}

void qt6c_h_mark_dead(qt6c_handle h) {
    if (!qt6c_h_alive(h)) return;
    invalidate_ptr(g_slots[h.slot].ptr);
}

} // extern "C"
