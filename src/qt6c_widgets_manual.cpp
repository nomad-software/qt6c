#include "qt6c/qt6c_rt.h"

#include <QtGui/QImage>
#include <QtGui/QPixmap>
#include <QtWidgets/QApplication>
#include <QtWidgets/QLayout>
#include <QtWidgets/QWidget>

#include <cstdlib>
#include <cstring>

namespace {
int g_qt6c_argc = 0;
char **g_qt6c_argv = nullptr;
} // namespace

extern "C" {

void *qt6c_application_new(const char *args, const ptrdiff_t *lens, ptrdiff_t n) {
    // QApplication stores references to argc and argv for its entire lifetime.
    g_qt6c_argc = int(n);
    g_qt6c_argv = new char *[size_t(n) + 1];
    for (ptrdiff_t i = 0; i < n; i++) {
        g_qt6c_argv[i] = new char[size_t(lens[i]) + 1];
        if (lens[i] > 0) {
            std::memcpy(g_qt6c_argv[i], args, size_t(lens[i]));
        }
        g_qt6c_argv[i][lens[i]] = 0;
        args += lens[i];
    }
    g_qt6c_argv[n] = nullptr;
    return static_cast<void *>(new QApplication(g_qt6c_argc, g_qt6c_argv));
}

qt6c_rgba qt6c_tools_grab(void *widget) {
    QWidget *w = static_cast<QWidget *>(widget);
    w->ensurePolished();
    if (!w->isVisible()) {
        if (QLayout *l = w->layout()) l->activate();
        if (!w->testAttribute(Qt::WA_Resized)) w->adjustSize();
    }
    QImage img = w->grab().toImage().convertToFormat(QImage::Format_RGBA8888);
    qt6c_rgba out{nullptr, img.width(), img.height()};
    const int row = img.width() * 4;
    out.data = static_cast<uint8_t *>(std::malloc(size_t(row) * size_t(img.height()) + 1));
    for (int y = 0; y < img.height(); y++) {
        std::memcpy(out.data + size_t(y) * size_t(row), img.constScanLine(y), size_t(row));
    }
    return out;
}

void qt6c_rgba_free(qt6c_rgba img) {
    std::free(img.data);
}

} // extern "C"
