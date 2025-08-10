#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QFileSystemModel>
#include <QSplitter>
#include <QTreeView>
#include <QListWidget>
#include <QSettings>
#include <QFutureWatcher>
#include <QMap>
#include <QToolBar>
#include <QLineEdit>
#include <QStackedWidget>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QSlider>
#include <QButtonGroup>
#include <QRadioButton>
#include <QMimeData>
#include <QUrl>
#include <QDrag>
#include <QDragEnterEvent>
#include <QDragMoveEvent>
#include <QDropEvent>
#include <QStack>

#include "PhotoEditorView.h"
#include "ImageProcessor.h"

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class DraggableThumbnailList : public QListWidget {
    Q_OBJECT
public:
    explicit DraggableThumbnailList(QWidget *parent = nullptr) : QListWidget(parent) {
        setDragEnabled(true);
    }
protected:
    void startDrag(Qt::DropActions supportedActions) override {
        QList<QListWidgetItem*> items = selectedItems();
        if (items.isEmpty()) {
            return;
        }

        QMimeData *mimeData = new QMimeData();
        QList<QUrl> urls;
        QString filePath = items.first()->data(Qt::UserRole).toString();
        if (!filePath.isEmpty()) {
            urls.append(QUrl::fromLocalFile(filePath));
        }
        mimeData->setUrls(urls);

        QDrag *drag = new QDrag(this);
        drag->setMimeData(mimeData);
        drag->setPixmap(items.first()->icon().pixmap(iconSize()));
        drag->exec(supportedActions, Qt::CopyAction);
    }
};


class MergeListWidget : public QListWidget {
    Q_OBJECT
public:
    explicit MergeListWidget(QWidget *parent = nullptr) : QListWidget(parent) {
        setAcceptDrops(true);
        setIconSize(QSize(100, 100));
        setViewMode(QListWidget::IconMode);
        setFlow(QListWidget::LeftToRight);
        setWrapping(true);
        setWordWrap(false);
        setSpacing(10);
        setDragDropMode(QAbstractItemView::InternalMove);
        // Tùy chỉnh stylesheet để loại bỏ vùng chọn text
        setStyleSheet("QListWidget::item { padding: 5px; }");
    }
protected:
    void dragEnterEvent(QDragEnterEvent *event) override {
        if (event->mimeData()->hasUrls()) {
            event->acceptProposedAction();
        } else {
            QListWidget::dragEnterEvent(event);
        }
    }

    void dragMoveEvent(QDragMoveEvent *event) override {
        if (event->mimeData()->hasUrls()) {
            event->acceptProposedAction();
        } else {
            QListWidget::dragMoveEvent(event);
        }
    }

    void dropEvent(QDropEvent *event) override {
        if (event->mimeData()->hasUrls()) {
            emit imagesDropped(event->mimeData()->urls());
            event->acceptProposedAction();
        } else {
            QListWidget::dropEvent(event);
        }
    }
signals:
    void imagesDropped(const QList<QUrl>& urls);
};


class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

protected:
    void closeEvent(QCloseEvent *event) override;

private slots:
    // Slots cho UI
    void onDirectorySelected(const QModelIndex &index);
    void onThumbnailSelected(QListWidgetItem *item);
    void onThumbnailGenerationFinished();
    void onImageDropped(const QString& filePath);

    // Slots cho các Action chính
    void openDirectory();
    void saveAs();
    void undo();
    void redo();
    void flipHorizontal();
    void flipVertical();
    void rotateLeft();
    void rotateRight();
    
    // Slots cho panel chức năng
    void applyCropFromView();
    void applyResize();
    void onCropRatioSelected(int id);
    
    // Slots cho panel gộp ảnh
    void addImagesToMergeList();
    void addDroppedImagesToMergeList(const QList<QUrl>& urls);
    void removeSelectedMergeImage();
    void executeMerge();
    void previewMerge();
    void exitMergeMode();

    // Slots để hiển thị các panel chức năng
    void showCropPanel();
    void showResizePanel();
    void showFlipPanel();
    void showRotatePanel();
    void showMergePanel();
    void showFreeRotatePanel();
    void showStraightenPanel();

    // Slots cho các panel mới (xoay, làm thẳng)
    void performFreeRotation(int angle);
    void performStraighten(int angle);
    void applyRotation();
    void cancelRotation();


private:
    void createUI();
    void createActions();
    void createMainToolbar();
    void createContextualToolbars();
    QWidget* createCropPanel();
    QWidget* createResizePanel();
    QWidget* createFlipPanel();
    QWidget* createRotatePanel();
    QWidget* createMergePanel();
    QWidget* createFreeRotatePanel();
    QWidget* createStraightenPanel();
    void createConnections();

    void openImage(const QString& filePath);
    void toggleContextualToolbar(QToolBar* toolbar);
    void startRotation(QToolBar* toolbar);
    void pushToUndoStack();
    void updateUndoRedoActions();
    cv::Mat generateMergedImage();

    void loadSettings();
    void saveSettings();
    void loadThumbnails(const QString &path);
    
    QIcon createResizeIcon();
    QIcon createCropIcon();
    QIcon createRotateIcon(bool clockwise);
    QIcon createFreeRotateIcon();
    QIcon createStraightenIcon();
    QIcon createFlipIcon(bool vertical);

    // UI components
    QSplitter *m_mainSplitter;
    QSplitter *m_leftSplitter;
    QTreeView *m_directoryView;
    DraggableThumbnailList *m_thumbnailList;
    
    QStackedWidget* m_mainAreaStackedWidget;
    PhotoEditorView *m_photoView;
    QWidget* m_mergeWidget;
    
    // Contextual Toolbars
    QToolBar* m_cropToolBar;
    QToolBar* m_resizeToolBar;
    QToolBar* m_flipToolBar;
    QToolBar* m_rotateToolBar;
    QToolBar* m_freeRotateToolBar;
    QToolBar* m_straightenToolBar;

    // Widgets cho panel Cắt
    QButtonGroup* m_cropRatioGroup;
    QWidget* m_customCropInputsWidget;
    QLineEdit* m_customRatioWidthEdit;
    QLineEdit* m_customRatioHeightEdit;
    QLineEdit* m_customDimWidthEdit;
    QLineEdit* m_customDimHeightEdit;
    QRadioButton* m_customRatioRadio;
    QRadioButton* m_customDimRadio;

    // Widgets cho panel resize
    QLineEdit *m_widthEdit;
    QLineEdit *m_heightEdit;
    QLineEdit *m_percentEdit;
    QButtonGroup* m_resizeModeGroup;

    // Widgets cho panel xoay/làm thẳng
    QSlider* m_freeRotateSlider;
    QDoubleSpinBox* m_freeRotateSpinBox;
    QSlider* m_straightenSlider;
    QDoubleSpinBox* m_straightenSpinBox;

    // Widgets cho panel gộp ảnh
    MergeListWidget *m_mergeImageList;
    QSpinBox *m_separationSpinBox;
    QRadioButton* m_horizontalMergeRadio;
    QRadioButton* m_verticalMergeRadio;

    // Undo/Redo
    QStack<cv::Mat> m_undoStack;
    QStack<cv::Mat> m_redoStack;
    QAction *m_undoAct;
    QAction *m_redoAct;

    // Models and data
    QFileSystemModel *m_dirModel;
    QSettings *m_settings;
    QString m_currentImagePath;
    cv::Mat m_currentMat;
    cv::Mat m_matBeforeRotation;
    
    QFutureWatcher<void> m_thumbnailWatcher;
    QMap<QString, QPixmap> m_thumbnailCache;

    // Actions
    QAction *m_openDirAct;
    QAction *m_saveAsAct;
};
#endif // MAINWINDOW_H
