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
#include "MergePanel.h" // File mới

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

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

protected:
    void closeEvent(QCloseEvent *event) override;

private slots:
    // UI Slots
    void onDirectorySelected(const QModelIndex &index);
    void onThumbnailSelected(QListWidgetItem *item);
    void onThumbnailGenerationFinished();
    void onImageDropped(const QString& filePath);

    // Main Action Slots
    void openDirectory();
    void save();
    void saveAs();
    void copyToClipboard();
    void undo();
    void redo();
    void flipHorizontal();
    void flipVertical();
    void rotateLeft();
    void rotateRight();
    
    // Functional Panel Slots
    void applyCropFromView();
    void applyResize();
    void onCropRatioSelected(int id);
    
    // Merge Panel Integration
    void onImageMerged(const cv::Mat& mergedImage);
    void showMergePanel();
    void exitMergeMode();

    // Contextual Panel Display Slots
    void showCropPanel();
    void showResizePanel();
    void showFlipPanel();
    void showRotatePanel();
    void showFreeRotatePanel();
    void showStraightenPanel();

    // New Rotation Panel Slots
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
    QWidget* createFreeRotatePanel();
    QWidget* createStraightenPanel();
    void createConnections();

    void openImage(const QString& filePath);
    void toggleContextualToolbar(QToolBar* toolbar);
    void startRotation(QToolBar* toolbar);
    void pushToUndoStack();
    void updateUndoRedoActions();

    void loadSettings();
    void saveSettings();
    void loadThumbnails(const QString &path);
    
    // UI components
    QSplitter *m_mainSplitter;
    QSplitter *m_leftSplitter;
    QTreeView *m_directoryView;
    DraggableThumbnailList *m_thumbnailList;
    
    QStackedWidget* m_mainAreaStackedWidget;
    PhotoEditorView *m_photoView;
    MergePanel* m_mergePanel; // Panel gộp ảnh mới
    
    // Contextual Toolbars
    QToolBar* m_cropToolBar;
    QToolBar* m_resizeToolBar;
    QToolBar* m_flipToolBar;
    QToolBar* m_rotateToolBar;
    QToolBar* m_freeRotateToolBar;
    QToolBar* m_straightenToolBar;

    // Crop Panel Widgets
    QButtonGroup* m_cropRatioGroup;
    QWidget* m_customCropInputsWidget;
    QLineEdit* m_customRatioWidthEdit;
    QLineEdit* m_customRatioHeightEdit;
    QLineEdit* m_customDimWidthEdit;
    QLineEdit* m_customDimHeightEdit;
    QRadioButton* m_customRatioRadio;
    QRadioButton* m_customDimRadio;

    // Resize Panel Widgets
    QLineEdit *m_widthEdit;
    QLineEdit *m_heightEdit;
    QLineEdit *m_percentEdit;
    QButtonGroup* m_resizeModeGroup;

    // Rotation Panel Widgets
    QSlider* m_freeRotateSlider;
    QDoubleSpinBox* m_freeRotateSpinBox;
    QSlider* m_straightenSlider;
    QDoubleSpinBox* m_straightenSpinBox;

    // Undo/Redo
    QStack<cv::Mat> m_undoStack;
    QStack<cv::Mat> m_redoStack;

    // Data models
    QFileSystemModel *m_dirModel;
    QSettings *m_settings;
    QString m_currentImagePath;
    cv::Mat m_currentMat;
    cv::Mat m_matBeforeRotation;
    
    QFutureWatcher<void> m_thumbnailWatcher;
    QMap<QString, QPixmap> m_thumbnailCache;

    // Actions
    QAction *m_openDirAct;
    QAction *m_saveAct; // Mới
    QAction *m_saveAsAct;
    QAction *m_copyAct; // Mới
    QAction *m_undoAct;
    QAction *m_redoAct;
};
#endif // MAINWINDOW_H
