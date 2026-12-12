#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "qt6c/qt6c_rt.h"
#include "qt6c/qtcore.h"
#include "qt6c/qtgui.h"
#include "qt6c/qtwidgets.h"

typedef struct {
    int clicks;
    int destroyed;
    void *label;
} click_ctx;

static void on_clicked(bool checked, void *ud) {
    (void)checked;
    click_ctx *ctx = (click_ctx *)ud;
    ctx->clicks++;
    const char *msg = "Clicked from C11!";
    qt6c_QLabel_setText(ctx->label, msg, (ptrdiff_t)strlen(msg));
}

static void on_destroy_ctx(void *ud) {
    click_ctx *ctx = (click_ctx *)ud;
    ctx->destroyed++;
}

static int g_paint_calls = 0;

static void on_paint(void *self, void *ev, void *ud) {
    (void)ud;
    g_paint_calls++;
    qt6c_QWidget_super_PaintEvent(self, ev);
}

int main(void) {
    qt6c_rt_init();
    assert(qt6c_qtcore_check_layout() == NULL);
    assert(qt6c_qtgui_check_layout() == NULL);
    assert(qt6c_qtwidgets_check_layout() == NULL);

    const char *arg0 = "test_c_widgets";
    ptrdiff_t len0 = (ptrdiff_t)strlen(arg0);
    void *app = qt6c_application_new(arg0, &len0, 1);
    assert(app != NULL);

    void *w = qt6c_QWidget_new(NULL);
    qt6c_handle wh = qt6c_h_wrap(w, true, QT6C_OWN_OWNED);
    assert(qt6c_h_alive(wh));

    void *lay = qt6c_QVBoxLayout_new(w);
    const char *init_txt = "Hello C11";
    void *lbl = qt6c_QLabel_new_1(init_txt, (ptrdiff_t)strlen(init_txt), NULL);
    qt6c_handle lh = qt6c_h_wrap(lbl, true, QT6C_OWN_OWNED);
    qt6c_QBoxLayout_addWidget(lay, lbl);
    qt6c_h_set_state(lh, QT6C_OWN_PARENTED);

    const char *btn_txt = "Press";
    void *btn = qt6c_QPushButton_new_1(btn_txt, (ptrdiff_t)strlen(btn_txt), w);
    qt6c_QBoxLayout_addWidget(lay, btn);

    click_ctx ctx = {0, 0, lbl};
    void *conn = qt6c_QAbstractButton_clicked(btn, on_clicked, &ctx, on_destroy_ctx);
    assert(conn != NULL);

    qt6c_QWidget_override_PaintEvent(w, on_paint, NULL, NULL);
    qt6c_QWidget_resize(w, 320, 200);

    // Trigger click signal
    qt6c_QAbstractButton_click(btn);
    assert(ctx.clicks == 1);

    qt6c_str got = qt6c_QLabel_text(lbl);
    assert(got.len == (ptrdiff_t)strlen("Clicked from C11!"));
    assert(memcmp(got.data, "Clicked from C11!", (size_t)got.len) == 0);
    qt6c_str_free(got);

    // Grab offscreen screenshot (also exercises PaintEvent override)
    qt6c_rgba img = qt6c_tools_grab(w);
    assert(img.width > 0 && img.height > 0 && img.data != NULL);
    assert(g_paint_calls > 0);
    qt6c_rgba_free(img);

    // Delete parent widget: child label handle becomes dead, signal userdata destroyed!
    qt6c_rt_free_connection(conn);
    assert(qt6c_h_delete(wh, NULL));
    assert(!qt6c_h_alive(wh));
    assert(!qt6c_h_alive(lh));
    assert(qt6c_h_try_ptr(lh) == NULL);
    assert(ctx.destroyed == 1);

    qt6c_rt_delete_qobject(app);
    printf("PASS: test_c_widgets (clicks=%d, paints=%d, destroyed=%d)\n", ctx.clicks, g_paint_calls, ctx.destroyed);
    return 0;
}
