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

const int HANDLE_SIZE = 10;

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
        if (m_currentMode == Mode::Crop) {
            viewport()->update();
        }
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
    if (!m_photoItem) return QPixmap();
    // Nếu đang ở chế độ crop, chỉ trả về phần đã crop
    if (m_currentMode == Mode::Crop && !m_selectionRect.isEmpty()) {
        return m_photoItem->pixmap().copy(m_selectionRect.toRect());
    }
    return m_photoItem->pixmap();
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
    m_selectionRect = QRectF();
    viewport()->update();
}

QRectF PhotoEditorView::getSelectionInSceneCoords() const {
    if (!m_photoItem) return QRectF();
    // Giới hạn vùng chọn trong phạm vi của ảnh
    return m_selectionRect.normalized().intersected(m_photoItem->boundingRect());
}

void PhotoEditorView::mousePressEvent(QMouseEvent *event) {
    if (m_currentMode == Mode::Crop && event->button() == Qt::LeftButton) {
        m_dragStartPos = mapToScene(event->pos());
        m_activeHandle = getHandleAt(event->pos());
        
        if (m_activeHandle != NoHandle) {
            m_isDragging = true;
        } else {
            // Bắt đầu vẽ vùng chọn mới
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
            // Chỉ cập nhật cursor khi không kéo thả
            updateCursor(event->pos());
        }
    } else {
        QGraphicsView::mouseMoveEvent(event);
    }
}

void PhotoEditorView::mouseReleaseEvent(QMouseEvent *event) {
    if (m_currentMode == Mode::Crop && event->button() == Qt::LeftButton) {
        m_isDragging = false;
        // m_activeHandle = NoHandle; // Không reset ở đây để giữ cursor
        if (!m_selectionRect.isEmpty() && m_selectionRect.isValid()) {
            m_antsTimer->start(50); 
        }
    } else {
        QGraphicsView::mouseReleaseEvent(event);
    }
}

void PhotoEditorView::keyPressEvent(QKeyEvent *event) {
    // Di chuyển vùng chọn bằng phím mũi tên
    if (m_currentMode == Mode::Crop && !m_selectionRect.isEmpty()) {
        QPointF delta(0, 0);
        int step = (event->modifiers() & Qt::ShiftModifier) ? 10 : 1; // Giữ Shift để di chuyển nhanh hơn

        switch (event->key()) {
            case Qt::Key_Up:    delta.setY(-step); break;
            case Qt::Key_Down:  delta.setY(step);  break;
            case Qt::Key_Left:  delta.setX(-step); break;
            case Qt::Key_Right: delta.setX(step);  break;
            case Qt::Key_Return:
            case Qt::Key_Enter:
                emit cropConfirmed();
                return;
            case Qt::Key_Escape:
                setMode(Mode::None);
                return;
            default:
                QGraphicsView::keyPressEvent(event);
                return;
        }

        if (delta != QPointF(0, 0)) {
            moveSelection(delta);
            return;
        }
    }
    
    QGraphicsView::keyPressEvent(event);
}

void PhotoEditorView::drawBackground(QPainter *painter, const QRectF &rect) {
    QGraphicsView::drawBackground(painter, rect);

    // Làm tối vùng bên ngoài vùng chọn
    if (m_currentMode == Mode::Crop && !m_selectionRect.isEmpty() && m_photoItem) {
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, false); // Tắt khử răng cưa để vẽ nhanh hơn
        
        QPainterPath path;
        // Vùng bên ngoài là toàn bộ sceneRect, nhưng được chuyển đổi sang viewport coordinates
        path.addRect(mapFromScene(m_scene->sceneRect()).boundingRect());
        QPainterPath selectionPath;
        selectionPath.addRect(mapFromScene(m_selectionRect).boundingRect());
        
        // Vùng cần làm tối = Toàn bộ - Vùng chọn
        path = path.subtracted(selectionPath);
        
        painter->setBrush(QColor(0, 0, 0, 120)); // Màu đen, trong suốt 50%
        painter->setPen(Qt::NoPen);
        painter->drawPath(path);
        painter->restore();
    }
}

void PhotoEditorView::paintEvent(QPaintEvent *event) {
    QGraphicsView::paintEvent(event);

    // Vẽ đường kiến bò và các handle
    if (m_currentMode == Mode::Crop && !m_selectionRect.isNull() && m_selectionRect.isValid()) {
        QPainter painter(viewport());
        painter.setRenderHint(QPainter::Antialiasing);
        QRectF viewRect = mapFromScene(m_selectionRect).boundingRect();
        
        // Đường kiến bò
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
        painter.setPen(QPen(Qt::black, 1));
        for (int i = TopLeft; i <= Left; ++i) { // Không vẽ handle Center
            painter.drawRect(getHandleRect(static_cast<Handle>(i)));
        }
    }
}

void PhotoEditorView::dragEnterEvent(QDragEnterEvent *event) {
    if (event->mimeData()->hasUrls()) event->acceptProposedAction();
}

void PhotoEditorView::dropEvent(QDropEvent *event) {
    const QMimeData* mimeData = event->mimeData();
    if (mimeData->hasUrls()) {
        QList<QUrl> urls = mimeData->urls();
        if (!urls.isEmpty()) {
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
    if (handle == NoHandle) {
        setCursor(Qt::CrossCursor);
    } else if (handle == Center) {
        setCursor(Qt::SizeAllCursor);
    } else if (handle == TopLeft || handle == BottomRight) {
        setCursor(Qt::SizeFDiagCursor);
    } else if (handle == TopRight || handle == BottomLeft) {
        setCursor(Qt::SizeBDiagCursor);
    } else if (handle == Top || handle == Bottom) {
        setCursor(Qt::SizeVerCursor);
    } else { // Left or Right
        setCursor(Qt::SizeHorCursor);
    }
}

void PhotoEditorView::moveSelection(const QPointF& sceneDelta) {
    if (!m_photoItem) return;
    
    QRectF newRect = m_selectionRect.translated(sceneDelta);

    // Giới hạn không cho vùng chọn di chuyển ra ngoài ảnh
    QRectF photoBounds = m_photoItem->boundingRect();
    if (newRect.left() < photoBounds.left()) newRect.moveLeft(photoBounds.left());
    if (newRect.right() > photoBounds.right()) newRect.moveRight(photoBounds.right());
    if (newRect.top() < photoBounds.top()) newRect.moveTop(photoBounds.top());
    if (newRect.bottom() > photoBounds.bottom()) newRect.moveBottom(photoBounds.bottom());

    m_selectionRect = newRect;
    viewport()->update();
}


void PhotoEditorView::resizeSelection(const QPointF& scenePos) {
    if (!m_photoItem) return;
    QRectF newRect = m_selectionRect.normalized();
    
    // Giới hạn điểm kéo trong phạm vi ảnh
    QPointF constrainedPos = scenePos;
    QRectF photoBounds = m_photoItem->boundingRect();
    constrainedPos.setX(qBound(photoBounds.left(), constrainedPos.x(), photoBounds.right()));
    constrainedPos.setY(qBound(photoBounds.top(), constrainedPos.y(), photoBounds.bottom()));

    switch (m_activeHandle) {
        case Center:
            moveSelection(constrainedPos - m_dragStartPos);
            m_dragStartPos = constrainedPos; // Cập nhật lại điểm bắt đầu kéo
            return;
        case TopLeft: newRect.setTopLeft(constrainedPos); break;
        case Top: newRect.setTop(constrainedPos.y()); break;
        case TopRight: newRect.setTopRight(constrainedPos); break;
        case Right: newRect.setRight(constrainedPos.x()); break;
        case BottomRight: newRect.setBottomRight(constrainedPos); break;
        case Bottom: newRect.setBottom(constrainedPos.y()); break;
        case BottomLeft: newRect.setBottomLeft(constrainedPos); break;
        case Left: newRect.setLeft(constrainedPos.x()); break;
        default: return;
    }
    
    m_selectionRect = newRect.normalized();
    if (m_aspectRatio > 0) {
        adjustSelectionToAspectRatio(m_dragStartPos);
    }
    viewport()->update();
}

QRectF PhotoEditorView::getHandleRect(Handle handle) const {
    QRectF rect = mapFromScene(m_selectionRect).boundingRect();
    QPointF center; 
    switch (handle) {
        case TopLeft: center = rect.topLeft(); break;
        case Top: center = QPointF(rect.center().x(), rect.top()); break;
        case TopRight: center = rect.topRight(); break;
        case Right: center = QPointF(rect.right(), rect.center().y()); break;
        case BottomRight: center = rect.bottomRight(); break;
        case Bottom: center = QPointF(rect.center().x(), rect.bottom()); break;
        case BottomLeft: center = rect.bottomLeft(); break;
        case Left: center = QPointF(rect.left(), rect.center().y()); break;
        case Center: center = rect.center(); break;
        default: return QRectF();
    }
    return QRectF(center - QPointF(HANDLE_SIZE/2.0, HANDLE_SIZE/2.0), QSizeF(HANDLE_SIZE, HANDLE_SIZE));
}

PhotoEditorView::Handle PhotoEditorView::getHandleAt(const QPoint& pos) const {
    if (m_selectionRect.isEmpty()) return NoHandle;
    // Ưu tiên các handle ở góc và cạnh trước
    for (int i = TopLeft; i <= Left; ++i) {
        if (getHandleRect(static_cast<Handle>(i)).contains(pos)) {
            return static_cast<Handle>(i);
        }
    }
    // Nếu không trúng handle nào, kiểm tra xem có nằm trong vùng chọn không
    if (mapFromScene(m_selectionRect).boundingRect().contains(pos)) return Center;
    return NoHandle;
}

void PhotoEditorView::adjustSelectionToAspectRatio(const QPointF& /*anchor*/) {
    // Tạm thời chưa cần đến anchor phức tạp, chỉ cần điều chỉnh dựa trên handle
    if (m_aspectRatio <= 0) return;

    QRectF rect = m_selectionRect;
    qreal currentRatio = rect.width() / rect.height();

    // Điều chỉnh chiều rộng hoặc chiều cao để khớp với tỷ lệ
    if (currentRatio > m_aspectRatio) { // Rộng hơn so với tỷ lệ -> giảm chiều rộng
        qreal newWidth = rect.height() * m_aspectRatio;
        if (m_activeHandle == TopLeft || m_activeHandle == Left || m_activeHandle == BottomLeft) {
            rect.setLeft(rect.right() - newWidth);
        } else {
            rect.setRight(rect.left() + newWidth);
        }
    } else { // Cao hơn so với tỷ lệ -> giảm chiều cao
        qreal newHeight = rect.width() / m_aspectRatio;
        if (m_activeHandle == TopLeft || m_activeHandle == Top || m_activeHandle == TopRight) {
            rect.setTop(rect.bottom() - newHeight);
        } else {
            rect.setBottom(rect.top() + newHeight);
        }
    }
    m_selectionRect = rect;
}
