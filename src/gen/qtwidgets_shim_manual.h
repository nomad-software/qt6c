// Hand-written helpers referenced by spec/overlays/qtwidgets.yaml.
#ifndef QT6C_QTWIDGETS_SHIM_MANUAL_H
#define QT6C_QTWIDGETS_SHIM_MANUAL_H

#include <QDialogButtonBox>
#include <QMessageBox>
#include <QPointer>
#include <QPushButton>

inline QMessageBox::StandardButton qt6c_message_box(QMessageBox::Icon icon, QWidget *parent, const QString &title,
                                                    const QString &text, QMessageBox::StandardButtons buttons,
                                                    QMessageBox::StandardButton defaultButton) {
    QPointer<QMessageBox> box = new QMessageBox(icon, title, text, QMessageBox::NoButton, parent);
    QDialogButtonBox *bb = box->findChild<QDialogButtonBox *>();
    for (uint mask = QMessageBox::FirstButton; mask <= QMessageBox::LastButton; mask <<= 1) {
        uint sb = uint(buttons.toInt()) & mask;
        if (!sb) continue;
        QPushButton *b = box->addButton(QMessageBox::StandardButton(sb));
        if (box->defaultButton()) continue;
        if ((defaultButton == QMessageBox::NoButton && bb && bb->buttonRole(b) == QDialogButtonBox::AcceptRole) ||
            (defaultButton != QMessageBox::NoButton && sb == uint(defaultButton))) {
            box->setDefaultButton(b);
        }
    }
    int r = box->exec();
    if (box.isNull()) return QMessageBox::NoButton;
    QMessageBox::StandardButton res = r == -1 ? QMessageBox::Cancel : box->standardButton(box->clickedButton());
    delete box.data();
    return res;
}

inline QMessageBox::StandardButton qt6c_message_box(QMessageBox::Icon icon, QWidget *parent, const QString &title,
                                                    const QString &text) {
    QMessageBox::StandardButtons b = icon == QMessageBox::Question
                                         ? QMessageBox::StandardButtons(QMessageBox::Yes | QMessageBox::No)
                                         : QMessageBox::StandardButtons(QMessageBox::Ok);
    return qt6c_message_box(icon, parent, title, text, b, QMessageBox::NoButton);
}

#endif
