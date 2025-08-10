#include "PhotoEditorView.h"
#include "ImageProcessor.h"
#include <QGraphicsItem>
#include <QWheelEvent>
#include <QMessageBox>
#include <QUrl>
#include <QList>
#include <QPainter>
#include <QMouseEvent>
#include <QKeyEvent>
#include <QMimeData>
#include <QPainterPath>

const int HANDLE_SIZE = 8;

PhotoEditorView::PhotoEditorView(QWidget *parent)
    : QGraphicsView(parent), m_photoItem(nullptr) {
    m_scene = new QGraphicsScene(this);
    setScene(m_scene);
    setRenderHint(QPainter::Antialiasing);
    setRenderHint(QPainter::SmoothPixmapTransform);
    setTransformationAnchor(AnchorUnderMouse);
    setResizeAnchor(AnchorViewCenter);
    setDragMode(QGraphicsView::ScrollHandDrag);
    setAcceptDrops(true);
    setFocusPolicy(Qt::StrongFocus); 
    setMouseTracking(true); 

    m_antsTimer = new QTimer(this);
    connect(m_antsTimer, &QTimer::timeout, this, [this](){
        m_antsOffset = (m_antsOffset + 1) % 10;
        viewport()->update();
    });
}

void PhotoEditorView::setPhoto(const QPixmap &pixmap) {
    clearView();
    m_photoItem = new QGraphicsPixmapItem(pixmap);
    m_scene->addItem(m_photoItem);
    setSceneRect(m_photoItem->boundingRect());
    fitInView(m_scene->sceneRect(), Qt::KeepAspectRatio);
}

void PhotoEditorView::clearView() {
    setMode(Mode::None);
    m_scene->clear();
    m_photoItem = nullptr;
}

QPixmap PhotoEditorView::getSceneAsPixmap() {
    m_scene->clearSelection();
    m_scene->setSceneRect(m_scene->itemsBoundingRect());
    QImage image(m_scene->sceneRect().size().toSize(), QImage::Format_ARGB32);
    image.fill(Qt::transparent);
    QPainter painter(&image);
    m_scene->render(&painter);
    return QPixmap::fromImage(image);
}

void PhotoEditorView::setMode(Mode mode) {
    m_currentMode = mode;
    m_antsTimer->stop();
    m_selectionRect = QRectF();
    viewport()->update(); 

    if (m_currentMode == Mode::None) {
        setDragMode(QGraphicsView::ScrollHandDrag);
        setCursor(Qt::ArrowCursor);
    } else {
        setDragMode(QGraphicsView::NoDrag);
        setCursor(Qt::CrossCursor);
    }
}

void PhotoEditorView::setCropAspectRatio(double ratio) {
    m_aspectRatio = ratio;
    // Xóa vùng chọn cũ khi đổi tỉ lệ
    m_selectionRect = QRectF();
    viewport()->update();
}

QRectF PhotoEditorView::getSelectionInSceneCoords() const {
    return m_selectionRect.normalized();
}

void PhotoEditorView::mergeImage(const QPixmap& pixmap) {
    QGraphicsPixmapItem *newItem = m_scene->addPixmap(pixmap);
    newItem->setFlag(QGraphicsItem::ItemIsMovable);
    newItem->setFlag(QGraphicsItem::ItemIsSelectable);
    newItem->setPos(mapToScene(viewport()->rect().center()) - QPointF(pixmap.width()/2.0, pixmap.height()/2.0));
}

void PhotoEditorView::bringToFront() {
    if (m_scene->selectedItems().isEmpty()) return;
    qreal maxZ = 0;
    QGraphicsItem *selectedItem = m_scene->selectedItems().first();
    for (QGraphicsItem *item : m_scene->items()) {
        if (item != selectedItem && item->zValue() >= maxZ) {
            maxZ = item->zValue();
        }
    }
    selectedItem->setZValue(maxZ + 1);
}

void PhotoEditorView::sendToBack() {
    if (m_scene->selectedItems().isEmpty()) return;
    qreal minZ = 0;
    QGraphicsItem *selectedItem = m_scene->selectedItems().first();
    for (QGraphicsItem *item : m_scene->items()) {
        if (item != selectedItem && item->zValue() <= minZ) {
            minZ = item->zValue();
        }
    }
    selectedItem->setZValue(minZ - 1);
}

void PhotoEditorView::mousePressEvent(QMouseEvent *event) {
    if (m_currentMode == Mode::Crop && event->button() == Qt::LeftButton) {
        m_dragStartPos = mapToScene(event->pos());
        m_activeHandle = getHandleAt(event->pos());
        
        if (m_activeHandle != NoHandle) {
            m_isDragging = true;
        } else {
            m_antsTimer->stop();
            m_selectionRect = QRectF(m_dragStartPos, QSizeF());
            m_isDragging = true;
            m_activeHandle = BottomRight;
        }
    } else {
        QGraphicsView::mousePressEvent(event);
    }
}

void PhotoEditorView::mouseMoveEvent(QMouseEvent *event) {
    if (m_currentMode == Mode::Crop) {
        if (m_isDragging) {
            resizeSelection(mapToScene(event->pos()));
        } else {
            updateCursor(event->pos());
        }
    } else {
        QGraphicsView::mouseMoveEvent(event);
    }
}

void PhotoEditorView::mouseReleaseEvent(QMouseEvent *event) {
    if (m_currentMode == Mode::Crop && event->button() == Qt::LeftButton) {
        m_isDragging = false;
        m_activeHandle = NoHandle;
        if (!m_selectionRect.isEmpty() && m_selectionRect.isValid()) {
            m_antsTimer->start(50); 
        }
    } else {
        QGraphicsView::mouseReleaseEvent(event);
    }
}

void PhotoEditorView::keyPressEvent(QKeyEvent *event) {
    if ((event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) && m_currentMode == Mode::Crop && !m_selectionRect.isEmpty()) {
        emit cropConfirmed();
    } else if (event->key() == Qt::Key_Escape) {
        setMode(Mode::None); 
    }
    else {
        QGraphicsView::keyPressEvent(event);
    }
}

void PhotoEditorView::drawBackground(QPainter *painter, const QRectF &rect) {
    QGraphicsView::drawBackground(painter, rect);

    if (m_currentMode == Mode::Crop && !m_selectionRect.isEmpty()) {
        painter->save();
        QPainterPath path;
        path.addRect(m_scene->sceneRect()); // Toàn bộ scene
        QPainterPath selectionPath;
        selectionPath.addRect(m_selectionRect);
        path -= selectionPath; // Trừ đi vùng chọn
        
        painter->setBrush(QColor(0, 0, 0, 100));
        painter->setPen(Qt::NoPen);
        painter->drawPath(path);
        painter->restore();
    }
}

void PhotoEditorView::paintEvent(QPaintEvent *event) {
    QGraphicsView::paintEvent(event);

    if (m_currentMode == Mode::Crop && !m_selectionRect.isNull() && m_selectionRect.isValid()) {
        QPainter painter(viewport());
        painter.setRenderHint(QPainter::Antialiasing);
        QRectF viewRect = mapFromScene(m_selectionRect).boundingRect();
        
        QPen whitePen(Qt::white, 1, Qt::CustomDashLine);
        whitePen.setDashPattern({5, 5});
        whitePen.setDashOffset(m_antsOffset);
        painter.setPen(whitePen);
        painter.drawRect(viewRect);
        
        QPen blackPen(Qt::black, 1, Qt::CustomDashLine);
        blackPen.setDashPattern({5, 5});
        blackPen.setDashOffset(m_antsOffset + 5);
        painter.setPen(blackPen);
        painter.drawRect(viewRect);

        // Vẽ các handle
        painter.setBrush(Qt::white);
        painter.setPen(Qt::black);
        for (int i = TopLeft; i <= Center; ++i) {
            painter.drawRect(getHandleRect(static_cast<Handle>(i)));
        }
    }
}

void PhotoEditorView::dragEnterEvent(QDragEnterEvent *event) {
    if (event->mimeData()->hasUrls()) event->acceptProposedAction();
}

// *** ĐÃ CẬP NHẬT ***
void PhotoEditorView::dropEvent(QDropEvent *event) {
    const QMimeData* mimeData = event->mimeData();
    if (mimeData->hasUrls()) {
        QList<QUrl> urls = mimeData->urls();
        if (!urls.isEmpty()) {
            // Phát tín hiệu để MainWindow xử lý việc mở ảnh
            emit imageDropped(urls.first().toLocalFile());
        }
        event->acceptProposedAction();
    }
}

void PhotoEditorView::wheelEvent(QWheelEvent *event) {
    int angle = event->angleDelta().y();
    double scaleFactor = 1.15;
    if (angle > 0) {
        scale(scaleFactor, scaleFactor);
    } else {
        scale(1.0 / scaleFactor, 1.0 / scaleFactor);
    }
}

void PhotoEditorView::updateCursor(const QPoint& pos) {
    Handle handle = getHandleAt(pos);
    switch (handle) {
        case TopLeft:
        case BottomRight:
            setCursor(Qt::SizeFDiagCursor);
            break;
        case TopRight:
        case BottomLeft:
            setCursor(Qt::SizeBDiagCursor);
            break;
        case Top:
        case Bottom:
            setCursor(Qt::SizeVerCursor);
            break;
        case Left:
        case Right:
            setCursor(Qt::SizeHorCursor);
            break;
        case Center:
            setCursor(Qt::SizeAllCursor);
            break;
        default:
            setCursor(Qt::CrossCursor);
            break;
    }
}

void PhotoEditorView::moveSelection(const QPointF& delta) {
    m_selectionRect.translate(delta);
    viewport()->update();
}

void PhotoEditorView::resizeSelection(const QPointF& scenePos) {
    QRectF newRect = m_selectionRect.normalized();
    QPointF anchor;

    switch (m_activeHandle) {
        case Center:
            moveSelection(scenePos - m_dragStartPos);
            m_dragStartPos = scenePos;
            return;
        case TopLeft: newRect.setTopLeft(scenePos); anchor = newRect.bottomRight(); break;
        case Top: newRect.setTop(scenePos.y()); anchor = newRect.bottomLeft(); break;
        case TopRight: newRect.setTopRight(scenePos); anchor = newRect.bottomLeft(); break;
        case Right: newRect.setRight(scenePos.x()); anchor = newRect.topLeft(); break;
        case BottomRight: newRect.setBottomRight(scenePos); anchor = newRect.topLeft(); break;
        case Bottom: newRect.setBottom(scenePos.y()); anchor = newRect.topLeft(); break;
        case BottomLeft: newRect.setBottomLeft(scenePos); anchor = newRect.topRight(); break;
        case Left: newRect.setLeft(scenePos.x()); anchor = newRect.topRight(); break;
        default: return;
    }
    
    m_selectionRect = newRect.normalized();
    if (m_aspectRatio > 0) {
        adjustSelectionToAspectRatio(anchor);
    }
    viewport()->update();
}

QRectF PhotoEditorView::getHandleRect(Handle handle) const {
    QRectF rect = mapFromScene(m_selectionRect).boundingRect();
    QPointF center; 
    switch (handle) {
        case TopLeft: center = rect.topLeft(); break;
        case Top: center = QPointF(rect.left() + rect.width()/2.0, rect.top()); break;
        case TopRight: center = rect.topRight(); break;
        case Right: center = QPointF(rect.right(), rect.top() + rect.height()/2.0); break;
        case BottomRight: center = rect.bottomRight(); break;
        case Bottom: center = QPointF(rect.left() + rect.width()/2.0, rect.bottom()); break;
        case BottomLeft: center = rect.bottomLeft(); break;
        case Left: center = QPointF(rect.left(), rect.top() + rect.height()/2.0); break;
        case Center: center = rect.center(); break;
        default: return QRectF();
    }
    return QRectF(center.x() - HANDLE_SIZE/2.0, center.y() - HANDLE_SIZE/2.0, HANDLE_SIZE, HANDLE_SIZE);
}

PhotoEditorView::Handle PhotoEditorView::getHandleAt(const QPoint& pos) const {
    if (m_selectionRect.isEmpty()) return NoHandle;
    for (int i = TopLeft; i <= Center; ++i) {
        if (getHandleRect(static_cast<Handle>(i)).contains(pos)) {
            return static_cast<Handle>(i);
        }
    }
    if (mapFromScene(m_selectionRect).boundingRect().contains(pos)) return Center;
    return NoHandle;
}

void PhotoEditorView::adjustSelectionToAspectRatio(const QPointF& anchor) {
    qreal width = m_selectionRect.width();
    qreal height = m_selectionRect.height();

    // Xác định chiều nào sẽ được điều chỉnh dựa trên chiều di chuyển của chuột
    if (m_activeHandle == Top || m_activeHandle == Bottom) {
         width = height * m_aspectRatio;
    } else {
         height = width / m_aspectRatio;
    }

    QPointF newTopLeft = m_selectionRect.topLeft();

    // Điều chỉnh vị trí của hình chữ nhật dựa trên điểm neo (anchor)
    switch(m_activeHandle) {
        case TopLeft:       newTopLeft = QPointF(anchor.x() - width, anchor.y() - height); break;
        case Top:           newTopLeft = QPointF(anchor.x() - width / 2, anchor.y() - height); break;
        case TopRight:      newTopLeft = QPointF(anchor.x(), anchor.y() - height); break;
        case Left:          newTopLeft = QPointF(anchor.x() - width, anchor.y() - height / 2); break;
        case Right:         newTopLeft = QPointF(anchor.x(), anchor.y() - height / 2); break;
        case BottomLeft:    newTopLeft = QPointF(anchor.x() - width, anchor.y()); break;
        case Bottom:        newTopLeft = QPointF(anchor.x() - width / 2, anchor.y()); break;
        case BottomRight:   newTopLeft = QPointF(anchor.x(), anchor.y()); break;
        default: break;
    }

    m_selectionRect = QRectF(newTopLeft, QSizeF(width, height));
}
