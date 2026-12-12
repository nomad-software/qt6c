#include "qt6c/qt6c_gui_variant.h"
#include "qt6c/qt6c_rt.h"

#include <QtCore/QVariant>
#include <QtGui/QBrush>
#include <QtGui/QColor>
#include <QtGui/QCursor>
#include <QtGui/QFont>
#include <QtGui/QIcon>
#include <QtGui/QImage>
#include <QtGui/QKeySequence>
#include <QtGui/QPalette>
#include <QtGui/QPen>
#include <QtGui/QPixmap>
#include <QtGui/QRegion>
#include <QtGui/QTransform>

#include <cstring>

namespace {
template <typename T> void *wrap_val(const void *p) {
    if (!p) return new QVariant();
    return new QVariant(QVariant::fromValue(*static_cast<const T *>(p)));
}
template <typename T> void *take_val(const QVariant &v) {
    return new T(v.value<T>());
}
} // namespace

extern "C" {

void *qt6c_gui_variant_from(int32_t kind, const void *p) {
    qt6c_rt_check_gui_thread();
    switch (kind) {
    case QT6C_GV_ICON: return wrap_val<QIcon>(p);
    case QT6C_GV_FONT: return wrap_val<QFont>(p);
    case QT6C_GV_BRUSH: return wrap_val<QBrush>(p);
    case QT6C_GV_PIXMAP: return wrap_val<QPixmap>(p);
    case QT6C_GV_IMAGE: return wrap_val<QImage>(p);
    case QT6C_GV_PEN: return wrap_val<QPen>(p);
    case QT6C_GV_KEYSEQUENCE: return wrap_val<QKeySequence>(p);
    case QT6C_GV_CURSOR: return wrap_val<QCursor>(p);
    case QT6C_GV_PALETTE: return wrap_val<QPalette>(p);
    case QT6C_GV_TRANSFORM: return wrap_val<QTransform>(p);
    case QT6C_GV_REGION: return wrap_val<QRegion>(p);
    }
    return new QVariant();
}

void *qt6c_gui_variant_color(qt6c_color c) {
    qt6c_rt_check_gui_thread();
    return new QVariant(qt6c_to_QColor(c));
}

int32_t qt6c_gui_variant_kind(const void *v) {
    qt6c_rt_check_gui_thread();
    if (!v) return QT6C_GV_NONE;
    const QVariant &x = *static_cast<const QVariant *>(v);
    switch (x.typeId()) {
    case QMetaType::QIcon: return QT6C_GV_ICON;
    case QMetaType::QFont: return QT6C_GV_FONT;
    case QMetaType::QBrush: return QT6C_GV_BRUSH;
    case QMetaType::QPixmap: return QT6C_GV_PIXMAP;
    case QMetaType::QImage: return QT6C_GV_IMAGE;
    case QMetaType::QPen: return QT6C_GV_PEN;
    case QMetaType::QKeySequence: return QT6C_GV_KEYSEQUENCE;
    case QMetaType::QCursor: return QT6C_GV_CURSOR;
    case QMetaType::QPalette: return QT6C_GV_PALETTE;
    case QMetaType::QTransform: return QT6C_GV_TRANSFORM;
    case QMetaType::QRegion: return QT6C_GV_REGION;
    case QMetaType::QColor: return QT6C_GV_COLOR;
    }
    return QT6C_GV_NONE;
}

void *qt6c_gui_variant_take(const void *v, int32_t kind) {
    qt6c_rt_check_gui_thread();
    if (!v) return nullptr;
    const QVariant &x = *static_cast<const QVariant *>(v);
    switch (kind) {
    case QT6C_GV_ICON: return take_val<QIcon>(x);
    case QT6C_GV_FONT: return take_val<QFont>(x);
    case QT6C_GV_BRUSH: return take_val<QBrush>(x);
    case QT6C_GV_PIXMAP: return take_val<QPixmap>(x);
    case QT6C_GV_IMAGE: return take_val<QImage>(x);
    case QT6C_GV_PEN: return take_val<QPen>(x);
    case QT6C_GV_KEYSEQUENCE: return take_val<QKeySequence>(x);
    case QT6C_GV_CURSOR: return take_val<QCursor>(x);
    case QT6C_GV_PALETTE: return take_val<QPalette>(x);
    case QT6C_GV_TRANSFORM: return take_val<QTransform>(x);
    case QT6C_GV_REGION: return take_val<QRegion>(x);
    }
    return nullptr;
}

qt6c_color qt6c_gui_variant_to_color(const void *v) {
    qt6c_rt_check_gui_thread();
    if (!v) return qt6c_color{0, 0, 0, 0};
    return qt6c_from_QColor(static_cast<const QVariant *>(v)->value<QColor>());
}

void *qt6c_gui_image_from_bytes(const char *data, ptrdiff_t n, int32_t width, int32_t height, int64_t bytes_per_line, int64_t format) {
    qt6c_rt_check_gui_thread();
    QImage img(width, height, QImage::Format(format));
    if (img.isNull()) return new QImage();
    img.fill(0);
    if (!data || bytes_per_line < 0 || n <= 0) return new QImage(img);
    qsizetype rows = height;
    qsizetype line = qsizetype(bytes_per_line);
    qsizetype copy = qMin<qsizetype>(line, img.bytesPerLine());
    for (qsizetype y = 0; y < rows && (y + 1) * line <= n; y++) {
        std::memcpy(img.scanLine(int(y)), data + y * line, size_t(copy));
    }
    return new QImage(img);
}

} // extern "C"
