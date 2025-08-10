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
#include <QCheckBox>
#include <QActionGroup>
#include <QRadioButton>
#include <QMimeData>
#include <QUrl>
#include <QDragEnterEvent>
#include <QDragMoveEvent>
#include <QDropEvent>
#include <QStack>

#include "PhotoEditorView.h"
#include "ImageProcessor.h"

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MergeListWidget : public QListWidget {
    Q_OBJECT
public:
    explicit MergeListWidget(QWidget *parent = nullptr) : QListWidget(parent) {
        setAcceptDrops(true);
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
            const QList<QUrl> urls = event->mimeData()->urls();
            for (const QUrl &url : urls) {
                QString filePath = url.toLocalFile();
                if (!filePath.isEmpty()) {
                    QListWidgetItem* item = new QListWidgetItem(QIcon(filePath), QFileInfo(filePath).fileName());
                    item->setData(Qt::UserRole, filePath);
                    addItem(item);
                }
            }
            event->acceptProposedAction();
        } else {
            QListWidget::dropEvent(event);
        }
    }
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

    // Slots cho các Action chính
    void openDirectory();
    void saveAs();
    void undo();
    void redo();
    void flipHorizontal();
    void flipVertical();
    void rotateLeft();
    void rotateRight();
    void freeRotate();
    void straighten();
    
    // Slots cho panel chức năng
    void applyCropFromView();
    void applyPixelResize();
    void applyPercentResize();
    void startRatioCrop(QAction* action);
    void toggleCustomCropPanel(bool checked);
    
    // Slots cho panel gộp ảnh
    void addImagesToMergeList();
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
    void createConnections();

    void toggleContextualToolbar(QToolBar* toolbar);
    void pushToUndoStack();
    void updateUndoRedoActions();
    cv::Mat generateMergedImage();

    void loadSettings();
    void saveSettings();
    void loadThumbnails(const QString &path);
    void clearCanvasForMerge();
    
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
    QListWidget *m_thumbnailList;
    
    QStackedWidget* m_mainAreaStackedWidget;
    PhotoEditorView *m_photoView;
    QWidget* m_mergeWidget;
    
    // Contextual Toolbars
    QToolBar* m_cropToolBar;
    QToolBar* m_resizeToolBar;
    QToolBar* m_flipToolBar;
    QToolBar* m_rotateToolBar;

    // Widgets cho panel Cắt
    QActionGroup* m_cropRatioGroup;
    QWidget* m_customCropWidget;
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
    QActionGroup* m_resizeModeGroup;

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
    
    QFutureWatcher<void> m_thumbnailWatcher;
    QMap<QString, QPixmap> m_thumbnailCache;

    // Actions
    QAction *m_openDirAct;
    QAction *m_saveAsAct;
};
#endif // MAINWINDOW_H
