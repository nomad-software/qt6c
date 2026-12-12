// Hand-written QtGui QVariant boxing/unboxing and QImage pixel-copy helpers.
#ifndef QT6C_GUI_VARIANT_H
#define QT6C_GUI_VARIANT_H

#include "qt6c_common.h"

#ifdef __cplusplus
extern "C" {
#endif

enum {
    QT6C_GV_NONE = 0,
    QT6C_GV_ICON = 1,
    QT6C_GV_FONT = 2,
    QT6C_GV_BRUSH = 3,
    QT6C_GV_PIXMAP = 4,
    QT6C_GV_IMAGE = 5,
    QT6C_GV_PEN = 6,
    QT6C_GV_KEYSEQUENCE = 7,
    QT6C_GV_CURSOR = 8,
    QT6C_GV_PALETTE = 9,
    QT6C_GV_TRANSFORM = 10,
    QT6C_GV_REGION = 11,
    QT6C_GV_COLOR = 12,
};

void *qt6c_gui_variant_from(int32_t kind, const void *p);
void *qt6c_gui_variant_color(qt6c_color c);
int32_t qt6c_gui_variant_kind(const void *v);
void *qt6c_gui_variant_take(const void *v, int32_t kind);
qt6c_color qt6c_gui_variant_to_color(const void *v);
void *qt6c_gui_image_from_bytes(const char *data, ptrdiff_t n, int32_t width, int32_t height, int64_t bytes_per_line, int64_t format);

#ifdef __cplusplus
}
#endif

#endif
