#ifndef ICONFACTORY_H
#define ICONFACTORY_H

#include <QIcon>
#include <QPainter>
#include <QPixmap>
#include <QColor>
#include <QPainterPath>

namespace IconFactory {

// Một hàm helper để thiết lập painter chung
inline void setupPainter(QPainter &painter, const QColor &color) {
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(QPen(color, 2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter.setBrush(Qt::NoBrush);
}

// Icon Lưu (Save) - Biểu tượng đĩa mềm
inline QIcon createSaveIcon(const QColor &color) {
    QPixmap pixmap(32, 32);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    setupPainter(painter, color);

    QPainterPath path;
    path.moveTo(6, 6);
    path.lineTo(26, 6);
    path.lineTo(26, 26);
    path.lineTo(6, 26);
    path.closeSubpath();
    path.moveTo(22, 6);
    path.lineTo(22, 14);
    path.lineTo(10, 14);
    path.lineTo(10, 6);
    painter.drawPath(path);
    painter.setBrush(color);
    painter.drawRect(12, 20, 8, 6);
    return QIcon(pixmap);
}

// Icon Lưu như (Save As)
inline QIcon createSaveAsIcon(const QColor &color) {
    QPixmap pixmap(32, 32);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    setupPainter(painter, color);

    // Đĩa mềm
    QPainterPath path;
    path.moveTo(4, 8);
    path.lineTo(22, 8);
    path.lineTo(22, 26);
    path.lineTo(4, 26);
    path.closeSubpath();
    path.moveTo(19, 8);
    path.lineTo(19, 15);
    path.lineTo(7, 15);
    path.lineTo(7, 8);
    painter.drawPath(path);
    painter.setBrush(color);
    painter.drawRect(9, 20, 6, 6);
    
    // Cây bút chì
    painter.setBrush(Qt::NoBrush);
    painter.translate(12, 2);
    QPainterPath pencil;
    pencil.moveTo(12, 4);
    pencil.lineTo(18, 10);
    pencil.lineTo(15, 13);
    pencil.lineTo(9, 7);
    pencil.closeSubpath();
    painter.drawPath(pencil);
    painter.drawLine(15, 13, 16.5, 11.5);
    return QIcon(pixmap);
}


// Icon Sao chép (Copy) - Hai tờ giấy
inline QIcon createCopyIcon(const QColor &color) {
    QPixmap pixmap(32, 32);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    setupPainter(painter, color);

    // Tờ giấy sau
    painter.drawRect(6, 10, 16, 16);

    // Tờ giấy trước
    QPainterPath path;
    path.moveTo(10, 6);
    path.lineTo(26, 6);
    path.lineTo(26, 22);
    path.lineTo(22, 22);
    path.moveTo(22, 22);
    path.lineTo(22, 10);
    path.lineTo(10, 10);
    path.lineTo(10, 6);
    painter.drawPath(path);

    return QIcon(pixmap);
}

// Icon Cắt (Crop) - Giống Photoshop
inline QIcon createCropIcon(const QColor &color) {
    QPixmap pixmap(32, 32);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    setupPainter(painter, color);

    QPainterPath path;
    path.moveTo(6, 2);
    path.lineTo(6, 26);
    path.lineTo(30, 26);

    path.moveTo(2, 6);
    path.lineTo(26, 6);
    path.lineTo(26, 30);
    
    painter.drawPath(path);
    return QIcon(pixmap);
}

// SỬA LỖI: Thiết kế lại icon Resize
inline QIcon createResizeIcon(const QColor &color) {
    QPixmap pixmap(32, 32);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    setupPainter(painter, color);

    // Hộp ban đầu
    painter.drawRect(4, 14, 14, 14);
    
    // Hộp đích (nét đứt)
    painter.setPen(QPen(color, 2, Qt::DashLine, Qt::RoundCap, Qt::RoundJoin));
    painter.drawRect(14, 4, 14, 14);

    return QIcon(pixmap);
}

inline QIcon createFlipHorizontalIcon(const QColor &color) {
    QPixmap pixmap(32, 32);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    setupPainter(painter, color);
    QPainterPath path;
    path.moveTo(6, 6);
    path.lineTo(6, 26);
    path.lineTo(14, 16);
    path.closeSubpath();
    painter.drawPath(path);
    path = QPainterPath(); // Reset path
    path.moveTo(26, 6);
    path.lineTo(26, 26);
    path.lineTo(18, 16);
    path.closeSubpath();
    painter.fillPath(path, color); // Fill the second triangle
    painter.setPen(QPen(color, 1, Qt::DashLine));
    painter.drawLine(16, 4, 16, 28);
    return QIcon(pixmap);
}

inline QIcon createFlipVerticalIcon(const QColor &color) {
    QPixmap pixmap(32, 32);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    setupPainter(painter, color);
    QPainterPath path;
    path.moveTo(6, 6);
    path.lineTo(26, 6);
    path.lineTo(16, 14);
    path.closeSubpath();
    painter.drawPath(path);
    path = QPainterPath(); // Reset path
    path.moveTo(6, 26);
    path.lineTo(26, 26);
    path.lineTo(16, 18);
    path.closeSubpath();
    painter.fillPath(path, color); // Fill the second triangle
    painter.setPen(QPen(color, 1, Qt::DashLine));
    painter.drawLine(4, 16, 28, 16);
    return QIcon(pixmap);
}

inline QIcon createRotateLeftIcon(const QColor &color) {
    QPixmap pixmap(32, 32);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    setupPainter(painter, color);
    QPainterPath path;
    path.arcMoveTo(6, 6, 20, 20, 90);
    path.arcTo(6, 6, 20, 20, 90, -270);
    painter.drawPath(path);
    painter.setBrush(color);
    QPainterPath arrow;
    arrow.moveTo(10, 6);
    arrow.lineTo(2, 6);
    arrow.lineTo(6, 2);
    arrow.closeSubpath();
    painter.drawPath(arrow);
    return QIcon(pixmap);
}

inline QIcon createRotateRightIcon(const QColor &color) {
    QPixmap pixmap(32, 32);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    setupPainter(painter, color);
    QPainterPath path;
    path.arcMoveTo(6, 6, 20, 20, 90);
    path.arcTo(6, 6, 20, 20, 90, 270);
    painter.drawPath(path);
    painter.setBrush(color);
    QPainterPath arrow;
    arrow.moveTo(22, 6);
    arrow.lineTo(30, 6);
    arrow.lineTo(26, 2);
    arrow.closeSubpath();
    painter.drawPath(arrow);
    return QIcon(pixmap);
}

inline QIcon createFreeRotateIcon(const QColor &color) {
    QPixmap pixmap(32, 32);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    setupPainter(painter, color);
    painter.drawEllipse(6,6,20,20);
    painter.setBrush(color);
    painter.drawPie(6,6,20,20, 45*16, 90*16);
    return QIcon(pixmap);
}

inline QIcon createStraightenIcon(const QColor &color) {
    QPixmap pixmap(32, 32);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    setupPainter(painter, color);
    painter.translate(16, 16);
    painter.rotate(-10);
    painter.drawRect(-12, -8, 24, 16);
    painter.resetTransform();
    painter.setPen(QPen(color, 1, Qt::DashLine));
    painter.drawLine(2, 16, 30, 16);
    return QIcon(pixmap);
}

// Icon Gộp ảnh (Merge/Combine)
inline QIcon createMergeIcon(const QColor &color) {
    QPixmap pixmap(32, 32);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    setupPainter(painter, color);

    // Ảnh 1
    painter.drawRect(4, 8, 12, 10);
    // Ảnh 2
    painter.drawRect(18, 14, 10, 12);

    // Dấu cộng
    painter.setBrush(color);
    painter.drawRect(14, 15, 6, 2);
    painter.drawRect(16, 13, 2, 6);
    return QIcon(pixmap);
}

}

#endif // ICONFACTORY_H
