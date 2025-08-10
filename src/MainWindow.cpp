#include "MainWindow.h"
#include "IconFactory.h" // File icon mới
#include <QApplication> // SỬA LỖI: Thêm header cho QApplication
#include <QToolBar>
#include <QToolButton>
#include <QLabel>
#include <QPushButton>
#include <QFileDialog>
#include <QMessageBox>
#include <QCloseEvent>
#include <QtConcurrent/QtConcurrent>
#include <QInputDialog>
#include <QImageReader>
#include <QStyle>
#include <QFontMetrics>
#include <QPainter>
#include <QIcon>
#include <QIntValidator>
#include <QVBoxLayout>
#include <QDialog>
#include <QFrame>
#include <QScreen>
#include <QClipboard> // Thêm vào để sao chép

const int THUMBNAIL_SIZE = 80;

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle("Photo Editor - C++ & Qt & OpenCV");
    setMinimumSize(1280, 768);

    createUI();
    createActions();
    createMainToolbar(); 
    createContextualToolbars();
    createConnections();

    loadSettings();
    updateUndoRedoActions();
}

MainWindow::~MainWindow()
{
    delete m_settings;
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    saveSettings();
    QMainWindow::closeEvent(event);
}

void MainWindow::createUI()
{
    m_directoryView = new QTreeView(this);
    m_dirModel = new QFileSystemModel(this);
    m_dirModel->setRootPath(QDir::rootPath());
    m_dirModel->setFilter(QDir::Dirs | QDir::NoDotAndDotDot);
    m_directoryView->setModel(m_dirModel);
    m_directoryView->setHeaderHidden(true);
    for (int i = 1; i < m_dirModel->columnCount(); ++i) {
        m_directoryView->hideColumn(i);
    }

    m_thumbnailList = new DraggableThumbnailList(this);
    m_thumbnailList->setViewMode(QListWidget::IconMode);
    m_thumbnailList->setIconSize(QSize(THUMBNAIL_SIZE, THUMBNAIL_SIZE));
    m_thumbnailList->setResizeMode(QListWidget::Adjust);
    m_thumbnailList->setWordWrap(false);
    m_thumbnailList->setSpacing(10);
    m_thumbnailList->setSelectionMode(QAbstractItemView::SingleSelection);

    m_leftSplitter = new QSplitter(Qt::Vertical, this);
    m_leftSplitter->addWidget(m_directoryView);
    m_leftSplitter->addWidget(m_thumbnailList);
    m_leftSplitter->setSizes({200, 500});

    m_photoView = new PhotoEditorView(this);
    m_mergePanel = new MergePanel(this); // Sử dụng panel mới

    m_mainAreaStackedWidget = new QStackedWidget;
    m_mainAreaStackedWidget->addWidget(m_photoView);
    m_mainAreaStackedWidget->addWidget(m_mergePanel);

    m_mainSplitter = new QSplitter(Qt::Horizontal, this);
    m_mainSplitter->addWidget(m_leftSplitter);
    m_mainAreaStackedWidget->setMinimumWidth(600); // Đảm bảo vùng trung tâm đủ rộng
    m_mainSplitter->addWidget(m_mainAreaStackedWidget);
    m_mainSplitter->setSizes({250, 950});

    setCentralWidget(m_mainSplitter);
}

void MainWindow::createActions()
{
    QColor iconColor = palette().color(QPalette::WindowText);

    m_openDirAct = new QAction(style()->standardIcon(QStyle::SP_DirOpenIcon), "Mở Thư mục", this);
    m_openDirAct->setShortcut(QKeySequence::Open);
    m_openDirAct->setToolTip("Mở một thư mục chứa ảnh (Ctrl+O)");

    m_saveAct = new QAction(IconFactory::createSaveIcon(iconColor), "Lưu", this);
    m_saveAct->setShortcut(QKeySequence::Save);
    m_saveAct->setToolTip("Lưu lại thay đổi vào file hiện tại (Ctrl+S)");

    m_saveAsAct = new QAction(IconFactory::createSaveAsIcon(iconColor), "Lưu như...", this);
    m_saveAsAct->setShortcut(QKeySequence::SaveAs);
    m_saveAsAct->setToolTip("Lưu ảnh thành một file mới (Ctrl+Shift+S)");

    m_copyAct = new QAction(IconFactory::createCopyIcon(iconColor), "Sao chép", this);
    m_copyAct->setShortcut(QKeySequence::Copy);
    m_copyAct->setToolTip("Sao chép ảnh hiện tại vào clipboard (Ctrl+C)");

    m_undoAct = new QAction(style()->standardIcon(QStyle::SP_ArrowBack), "Undo", this);
    m_undoAct->setShortcut(QKeySequence::Undo);
    m_undoAct->setToolTip("Hoàn tác hành động cuối (Ctrl+Z)");

    m_redoAct = new QAction(style()->standardIcon(QStyle::SP_ArrowForward), "Redo", this);
    m_redoAct->setShortcut(QKeySequence::Redo);
    m_redoAct->setToolTip("Làm lại hành động đã hoàn tác (Ctrl+Y)");
}

void MainWindow::createMainToolbar()
{
    QToolBar *mainToolBar = addToolBar("Main");
    mainToolBar->setIconSize(QSize(24, 24));
    mainToolBar->setMovable(false);
    mainToolBar->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
    
    QColor iconColor = palette().color(QPalette::WindowText);

    mainToolBar->addAction(m_openDirAct);
    mainToolBar->addAction(m_saveAct);
    mainToolBar->addAction(m_saveAsAct);
    mainToolBar->addAction(m_copyAct);
    mainToolBar->addSeparator();
    mainToolBar->addAction(m_undoAct);
    mainToolBar->addAction(m_redoAct);
    mainToolBar->addSeparator();

    QAction *cropAct = new QAction(IconFactory::createCropIcon(iconColor), "Cắt", this);
    cropAct->setShortcut(QKeySequence(Qt::Key_C));
    cropAct->setToolTip("Cắt ảnh (C)");
    connect(cropAct, &QAction::triggered, this, &MainWindow::showCropPanel);
    mainToolBar->addAction(cropAct);

    QAction *resizeAct = new QAction(IconFactory::createResizeIcon(iconColor), "Resize", this);
    resizeAct->setShortcut(QKeySequence(Qt::CTRL | Qt::ALT | Qt::Key_I));
    resizeAct->setToolTip("Thay đổi kích thước ảnh (Ctrl+Alt+I)");
    connect(resizeAct, &QAction::triggered, this, &MainWindow::showResizePanel);
    mainToolBar->addAction(resizeAct);

    // SỬA LỖI: Đổi tên nút và dùng icon phù hợp
    QAction *flipAct = new QAction(IconFactory::createFlipHorizontalIcon(iconColor), "Lật", this);
    flipAct->setToolTip("Lật hoặc làm thẳng ảnh");
    connect(flipAct, &QAction::triggered, this, &MainWindow::showFlipPanel);
    mainToolBar->addAction(flipAct);

    QAction *rotateAct = new QAction(IconFactory::createRotateRightIcon(iconColor), "Xoay", this);
    rotateAct->setShortcut(QKeySequence(Qt::Key_R));
    rotateAct->setToolTip("Xoay ảnh (R)");
    connect(rotateAct, &QAction::triggered, this, &MainWindow::showRotatePanel);
    mainToolBar->addAction(rotateAct);
    
    mainToolBar->addSeparator();

    QAction *mergeAct = new QAction(IconFactory::createMergeIcon(iconColor), "Gộp ảnh", this);
    mergeAct->setToolTip("Gộp nhiều ảnh thành một");
    connect(mergeAct, &QAction::triggered, this, &MainWindow::showMergePanel);
    mainToolBar->addAction(mergeAct);
}

void MainWindow::createContextualToolbars() {
    addToolBarBreak(); 

    m_cropToolBar = new QToolBar("Cắt", this);
    m_cropToolBar->addWidget(createCropPanel());
    addToolBar(m_cropToolBar);
    m_cropToolBar->hide();

    m_resizeToolBar = new QToolBar("Resize", this);
    m_resizeToolBar->addWidget(createResizePanel());
    addToolBar(m_resizeToolBar);
    m_resizeToolBar->hide();

    m_flipToolBar = new QToolBar("Lật & Thẳng", this);
    m_flipToolBar->addWidget(createFlipPanel());
    addToolBar(m_flipToolBar);
    m_flipToolBar->hide();

    m_rotateToolBar = new QToolBar("Xoay", this);
    m_rotateToolBar->addWidget(createRotatePanel());
    addToolBar(m_rotateToolBar);
    m_rotateToolBar->hide();

    m_freeRotateToolBar = new QToolBar("Xoay tự do", this);
    m_freeRotateToolBar->addWidget(createFreeRotatePanel());
    addToolBar(m_freeRotateToolBar);
    m_freeRotateToolBar->hide();

    m_straightenToolBar = new QToolBar("Làm thẳng", this);
    m_straightenToolBar->addWidget(createStraightenPanel());
    addToolBar(m_straightenToolBar);
    m_straightenToolBar->hide();
}
QWidget* MainWindow::createCropPanel() {
    QWidget *panel = new QWidget();
    QHBoxLayout *layout = new QHBoxLayout(panel);
    layout->setContentsMargins(10, 2, 10, 2);
    m_cropRatioGroup = new QButtonGroup(this);

    QRadioButton* freeRatio = new QRadioButton("Tự do");
    QRadioButton* ratio11 = new QRadioButton("1:1");
    QRadioButton* ratio43 = new QRadioButton("4:3");
    QRadioButton* ratio169 = new QRadioButton("16:9");
    QRadioButton* customRatio = new QRadioButton("Tùy chỉnh");

    m_cropRatioGroup->addButton(freeRatio, 0);
    m_cropRatioGroup->addButton(ratio11, 1);
    m_cropRatioGroup->addButton(ratio43, 2);
    m_cropRatioGroup->addButton(ratio169, 3);
    m_cropRatioGroup->addButton(customRatio, 4);

    ratio169->setChecked(true);

    layout->addWidget(freeRatio);
    layout->addWidget(ratio11);
    layout->addWidget(ratio43);
    layout->addWidget(ratio169);
    layout->addWidget(customRatio);

    m_customCropInputsWidget = new QWidget();
    QHBoxLayout* customLayout = new QHBoxLayout(m_customCropInputsWidget);
    customLayout->setContentsMargins(0,0,0,0);

    m_customRatioRadio = new QRadioButton("Tỉ lệ:");
    m_customRatioWidthEdit = new QLineEdit("16");
    m_customRatioWidthEdit->setValidator(new QIntValidator(1, 9999, this));
    m_customRatioWidthEdit->setMaximumWidth(40);
    m_customRatioHeightEdit = new QLineEdit("9");
    m_customRatioHeightEdit->setValidator(new QIntValidator(1, 9999, this));
    m_customRatioHeightEdit->setMaximumWidth(40);

    m_customDimRadio = new QRadioButton("Kích thước:");
    m_customDimWidthEdit = new QLineEdit("1920");
    m_customDimWidthEdit->setValidator(new QIntValidator(1, 99999, this));
    m_customDimWidthEdit->setMaximumWidth(50);
    m_customDimHeightEdit = new QLineEdit("1080");
    m_customDimHeightEdit->setValidator(new QIntValidator(1, 99999, this));
    m_customDimHeightEdit->setMaximumWidth(50);

    m_customRatioRadio->setChecked(true);

    customLayout->addWidget(m_customRatioRadio);
    customLayout->addWidget(m_customRatioWidthEdit);
    customLayout->addWidget(new QLabel(":"));
    customLayout->addWidget(m_customRatioHeightEdit);
    customLayout->addSpacing(20);
    customLayout->addWidget(m_customDimRadio);
    customLayout->addWidget(m_customDimWidthEdit);
    customLayout->addWidget(new QLabel("x"));
    customLayout->addWidget(m_customDimHeightEdit);

    m_customCropInputsWidget->setVisible(false);
    layout->addWidget(m_customCropInputsWidget);

    layout->addStretch();
    QPushButton *applyBtn = new QPushButton("Áp dụng Cắt");
    layout->addWidget(applyBtn);

    connect(m_cropRatioGroup, QOverload<int>::of(&QButtonGroup::idClicked), this, &MainWindow::onCropRatioSelected);
    connect(applyBtn, &QPushButton::clicked, this, &MainWindow::applyCropFromView);

    return panel;
}
QWidget* MainWindow::createResizePanel() {
    QWidget *panel = new QWidget();
    QHBoxLayout *layout = new QHBoxLayout(panel);
    layout->setSpacing(10);
    layout->setContentsMargins(10, 2, 10, 2);

    m_resizeModeGroup = new QButtonGroup(this);

    QRadioButton* pixelRadio = new QRadioButton("Theo Pixel:");
    m_widthEdit = new QLineEdit();
    m_widthEdit->setPlaceholderText("Rộng");
    m_widthEdit->setValidator(new QIntValidator(1, 99999, this));
    m_widthEdit->setMaximumWidth(60);
    m_heightEdit = new QLineEdit();
    m_heightEdit->setPlaceholderText("Cao");
    m_heightEdit->setValidator(new QIntValidator(1, 99999, this));
    m_heightEdit->setMaximumWidth(60);
    m_resizeModeGroup->addButton(pixelRadio, 0);

    QRadioButton* percentRadio = new QRadioButton("Theo %:");
    m_percentEdit = new QLineEdit();
    m_percentEdit->setPlaceholderText("%");
    m_percentEdit->setValidator(new QIntValidator(1, 1000, this));
    m_percentEdit->setMaximumWidth(50);
    m_resizeModeGroup->addButton(percentRadio, 1);

    layout->addWidget(pixelRadio);
    layout->addWidget(m_widthEdit);
    layout->addWidget(new QLabel("x"));
    layout->addWidget(m_heightEdit);
    layout->addSpacing(20);
    layout->addWidget(percentRadio);
    layout->addWidget(m_percentEdit);
    layout->addStretch();
    QPushButton *applyBtn = new QPushButton("Áp dụng");
    layout->addWidget(applyBtn);

    pixelRadio->setChecked(true);
    m_percentEdit->setEnabled(false);

    connect(m_resizeModeGroup, QOverload<int>::of(&QButtonGroup::idClicked), this, [=](int id){
        m_widthEdit->setEnabled(id == 0);
        m_heightEdit->setEnabled(id == 0);
        m_percentEdit->setEnabled(id == 1);
    });
    connect(applyBtn, &QPushButton::clicked, this, &MainWindow::applyResize);

    return panel;
}
QWidget* MainWindow::createFlipPanel() {
    QWidget *panel = new QWidget();
    QHBoxLayout* layout = new QHBoxLayout(panel);
    QColor iconColor = palette().color(QPalette::WindowText);
    
    QToolButton *flipVBtn = new QToolButton();
    flipVBtn->setIconSize(QSize(32, 32)); // SỬA LỖI: Tăng kích thước icon
    flipVBtn->setIcon(IconFactory::createFlipVerticalIcon(iconColor));
    flipVBtn->setToolTip("Lật dọc (V)");
    flipVBtn->setShortcut(QKeySequence(Qt::Key_V));
    connect(flipVBtn, &QToolButton::clicked, this, &MainWindow::flipVertical);

    QToolButton *flipHBtn = new QToolButton();
    flipHBtn->setIconSize(QSize(32, 32)); // SỬA LỖI: Tăng kích thước icon
    flipHBtn->setIcon(IconFactory::createFlipHorizontalIcon(iconColor));
    flipHBtn->setToolTip("Lật ngang (H)");
    flipHBtn->setShortcut(QKeySequence(Qt::Key_H));
    connect(flipHBtn, &QToolButton::clicked, this, &MainWindow::flipHorizontal);

    QFrame* separator = new QFrame();
    separator->setFrameShape(QFrame::VLine);
    separator->setFrameShadow(QFrame::Sunken);

    QToolButton *straightenBtn = new QToolButton();
    straightenBtn->setIconSize(QSize(32, 32)); // SỬA LỖI: Tăng kích thước icon
    straightenBtn->setIcon(IconFactory::createStraightenIcon(iconColor));
    straightenBtn->setToolTip("Làm thẳng ảnh...");
    connect(straightenBtn, &QToolButton::clicked, this, &MainWindow::showStraightenPanel);

    layout->addWidget(flipVBtn);
    layout->addWidget(flipHBtn);
    layout->addWidget(separator);
    layout->addWidget(straightenBtn);
    layout->addStretch();

    return panel;
}
QWidget* MainWindow::createRotatePanel() {
    QWidget *panel = new QWidget();
    QHBoxLayout* layout = new QHBoxLayout(panel);
    QColor iconColor = palette().color(QPalette::WindowText);
    
    QToolButton *rotLeftBtn = new QToolButton();
    rotLeftBtn->setIconSize(QSize(32, 32)); // SỬA LỖI: Tăng kích thước icon
    rotLeftBtn->setIcon(IconFactory::createRotateLeftIcon(iconColor));
    rotLeftBtn->setToolTip("Xoay trái 90° (Ctrl+[)");
    rotLeftBtn->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_BracketLeft));
    connect(rotLeftBtn, &QToolButton::clicked, this, &MainWindow::rotateLeft);

    QToolButton *rotRightBtn = new QToolButton();
    rotRightBtn->setIconSize(QSize(32, 32)); // SỬA LỖI: Tăng kích thước icon
    rotRightBtn->setIcon(IconFactory::createRotateRightIcon(iconColor));
    rotRightBtn->setToolTip("Xoay phải 90° (Ctrl+])");
    rotRightBtn->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_BracketRight));
    connect(rotRightBtn, &QToolButton::clicked, this, &MainWindow::rotateRight);

    QToolButton *freeRotateBtn = new QToolButton();
    freeRotateBtn->setIconSize(QSize(32, 32)); // SỬA LỖI: Tăng kích thước icon
    freeRotateBtn->setIcon(IconFactory::createFreeRotateIcon(iconColor));
    freeRotateBtn->setToolTip("Xoay tự do...");
    connect(freeRotateBtn, &QToolButton::clicked, this, &MainWindow::showFreeRotatePanel);

    layout->addWidget(rotLeftBtn);
    layout->addWidget(rotRightBtn);
    layout->addWidget(freeRotateBtn);
    layout->addStretch();

    return panel;
}
QWidget* MainWindow::createFreeRotatePanel() {
    QWidget* panel = new QWidget();
    QHBoxLayout* layout = new QHBoxLayout(panel);
    layout->setContentsMargins(10, 2, 10, 2);
    layout->setSpacing(10);

    m_freeRotateSlider = new QSlider(Qt::Horizontal);
    m_freeRotateSlider->setRange(-180, 180);
    m_freeRotateSlider->setValue(0);
    m_freeRotateSlider->setTickPosition(QSlider::TicksBelow);

    m_freeRotateSpinBox = new QDoubleSpinBox();
    m_freeRotateSpinBox->setRange(-180.0, 180.0);
    m_freeRotateSpinBox->setSingleStep(0.1);
    m_freeRotateSpinBox->setSuffix("°");

    QPushButton* applyBtn = new QPushButton("Áp dụng");
    QPushButton* cancelBtn = new QPushButton("Hủy");

    layout->addWidget(new QLabel("Góc:"));
    layout->addWidget(m_freeRotateSlider);
    layout->addWidget(m_freeRotateSpinBox);
    layout->addStretch();
    layout->addWidget(applyBtn);
    layout->addWidget(cancelBtn);

    connect(m_freeRotateSlider, &QSlider::valueChanged, this, &MainWindow::performFreeRotation);
    connect(m_freeRotateSpinBox, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, [this](double val){
        performFreeRotation(static_cast<int>(val));
    });
    connect(applyBtn, &QPushButton::clicked, this, &MainWindow::applyRotation);
    connect(cancelBtn, &QPushButton::clicked, this, &MainWindow::cancelRotation);

    return panel;
}
QWidget* MainWindow::createStraightenPanel() {
    QWidget* panel = new QWidget();
    QHBoxLayout* layout = new QHBoxLayout(panel);
    layout->setContentsMargins(10, 2, 10, 2);
    layout->setSpacing(10);

    m_straightenSlider = new QSlider(Qt::Horizontal);
    m_straightenSlider->setRange(-45, 45);
    m_straightenSlider->setValue(0);
    m_straightenSlider->setTickPosition(QSlider::TicksBelow);

    m_straightenSpinBox = new QDoubleSpinBox();
    m_straightenSpinBox->setRange(-45.0, 45.0);
    m_straightenSpinBox->setSingleStep(0.1);
    m_straightenSpinBox->setSuffix("°");

    QPushButton* applyBtn = new QPushButton("Áp dụng");
    QPushButton* cancelBtn = new QPushButton("Hủy");

    layout->addWidget(new QLabel("Nghiêng:"));
    layout->addWidget(m_straightenSlider);
    layout->addWidget(m_straightenSpinBox);
    layout->addStretch();
    layout->addWidget(applyBtn);
    layout->addWidget(cancelBtn);
    
    connect(m_straightenSlider, &QSlider::valueChanged, this, &MainWindow::performStraighten);
    connect(m_straightenSpinBox, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, [this](double val){
        performStraighten(static_cast<int>(val));
    });
    connect(applyBtn, &QPushButton::clicked, this, &MainWindow::applyRotation);
    connect(cancelBtn, &QPushButton::clicked, this, &MainWindow::cancelRotation);

    return panel;
}

void MainWindow::createConnections()
{
    connect(m_directoryView->selectionModel(), &QItemSelectionModel::currentChanged, this, &MainWindow::onDirectorySelected);
    connect(m_thumbnailList, &QListWidget::itemClicked, this, &MainWindow::onThumbnailSelected);
    connect(&m_thumbnailWatcher, &QFutureWatcher<void>::finished, this, &MainWindow::onThumbnailGenerationFinished);
    
    connect(m_openDirAct, &QAction::triggered, this, &MainWindow::openDirectory);
    connect(m_saveAct, &QAction::triggered, this, &MainWindow::save);
    connect(m_saveAsAct, &QAction::triggered, this, &MainWindow::saveAs);
    connect(m_copyAct, &QAction::triggered, this, &MainWindow::copyToClipboard);
    connect(m_undoAct, &QAction::triggered, this, &MainWindow::undo);
    connect(m_redoAct, &QAction::triggered, this, &MainWindow::redo);
    
    connect(m_photoView, &PhotoEditorView::cropConfirmed, this, &MainWindow::applyCropFromView);
    connect(m_photoView, &PhotoEditorView::imageDropped, this, &MainWindow::onImageDropped);
    
    connect(m_mergePanel, &MergePanel::imageMerged, this, &MainWindow::onImageMerged);
    connect(m_mergePanel, &MergePanel::closePanel, this, &MainWindow::exitMergeMode);
}

void MainWindow::openImage(const QString& filePath) {
    if (filePath.isEmpty() || !QFile::exists(filePath)) return;

    exitMergeMode();
    toggleContextualToolbar(nullptr);

    m_currentImagePath = filePath;
    m_currentMat = ImageProcessor::loadImageFromPath(m_currentImagePath);
    
    m_undoStack.clear();
    m_redoStack.clear();
    
    if (!m_currentMat.empty()) {
        m_photoView->setPhoto(ImageProcessor::cvMatToQPixmap(m_currentMat));
    } else {
        QMessageBox::warning(this, "Lỗi", "Không thể mở ảnh: " + m_currentImagePath);
        m_currentImagePath.clear();
    }
    updateUndoRedoActions();
}

void MainWindow::save() {
    if (m_currentMat.empty() || m_currentImagePath.isEmpty()) {
        QMessageBox::information(this, "Thông báo", "Không có gì để lưu.");
        return;
    }

    QMessageBox::StandardButton reply;
    reply = QMessageBox::question(this, "Xác nhận Lưu", 
                                  "Bạn có chắc chắn muốn ghi đè lên file gốc?\n" + m_currentImagePath,
                                  QMessageBox::Yes|QMessageBox::No);
    if (reply == QMessageBox::Yes) {
        bool result = cv::imwrite(m_currentImagePath.toStdString(), m_currentMat);
        if (!result) {
            QMessageBox::warning(this, "Lỗi", "Không thể lưu ảnh.");
        }
    }
}

void MainWindow::saveAs()
{
    if (m_currentMat.empty()) {
        QMessageBox::information(this, "Thông báo", "Không có gì để lưu.");
        return;
    }

    QString filePath = QFileDialog::getSaveFileName(this, "Lưu ảnh", QDir::homePath(), "PNG (*.png);;JPEG (*.jpg *.jpeg)");
    if (filePath.isEmpty()) return;

    bool result = cv::imwrite(filePath.toStdString(), m_currentMat);

    if (!result) {
        QMessageBox::warning(this, "Lỗi", "Không thể lưu ảnh.");
    } else {
        QMessageBox::information(this, "Thành công", "Đã lưu ảnh tại: " + filePath);
        m_currentImagePath = filePath;
    }
}

void MainWindow::copyToClipboard() {
    if (m_currentMat.empty()) return;

    QClipboard *clipboard = QApplication::clipboard();
    clipboard->setImage(ImageProcessor::cvMatToQImage(m_currentMat));
}

void MainWindow::onImageMerged(const cv::Mat& mergedImage) {
    pushToUndoStack();
    m_currentMat = mergedImage.clone();
    m_photoView->setPhoto(ImageProcessor::cvMatToQPixmap(m_currentMat));
    m_currentImagePath.clear();
    exitMergeMode();
    updateUndoRedoActions();
}

void MainWindow::showMergePanel() {
    toggleContextualToolbar(nullptr);
    m_mainAreaStackedWidget->setCurrentWidget(m_mergePanel);
}

void MainWindow::exitMergeMode() {
    m_mainAreaStackedWidget->setCurrentWidget(m_photoView);
}

void MainWindow::toggleContextualToolbar(QToolBar* toolbar) {
    if (!m_matBeforeRotation.empty()) {
        cancelRotation();
    }

    bool isVisible = toolbar ? toolbar->isVisible() : false;

    m_cropToolBar->hide();
    m_resizeToolBar->hide();
    m_flipToolBar->hide();
    m_rotateToolBar->hide();
    m_freeRotateToolBar->hide();
    m_straightenToolBar->hide();
    
    if (toolbar && !isVisible) {
        toolbar->show();
    }

    if (!m_cropToolBar->isVisible()) {
         m_photoView->setMode(PhotoEditorView::Mode::None);
    }
}
void MainWindow::showCropPanel() {
    exitMergeMode();
    toggleContextualToolbar(m_cropToolBar);
    if (m_cropToolBar->isVisible()) {
        onCropRatioSelected(m_cropRatioGroup->checkedId());
    }
}
void MainWindow::showResizePanel() {
    exitMergeMode();
    toggleContextualToolbar(m_resizeToolBar);
}
void MainWindow::showFlipPanel() {
    exitMergeMode();
    toggleContextualToolbar(m_flipToolBar);
}
void MainWindow::showRotatePanel() {
    exitMergeMode();
    toggleContextualToolbar(m_rotateToolBar);
}
void MainWindow::showFreeRotatePanel() {
    exitMergeMode();
    startRotation(m_freeRotateToolBar);
}
void MainWindow::showStraightenPanel() {
    exitMergeMode();
    startRotation(m_straightenToolBar);
}
void MainWindow::startRotation(QToolBar* toolbar) {
    if (m_currentMat.empty()) return;
    toggleContextualToolbar(toolbar);
    if (toolbar->isVisible()) {
        m_matBeforeRotation = m_currentMat.clone();
        if (toolbar == m_freeRotateToolBar) {
            m_freeRotateSlider->setValue(0);
            m_freeRotateSpinBox->setValue(0.0);
        } else if (toolbar == m_straightenToolBar) {
            m_straightenSlider->setValue(0);
            m_straightenSpinBox->setValue(0.0);
        }
    }
}
void MainWindow::loadSettings()
{
    m_settings = new QSettings("MyCompany", "PhotoEditor", this);
    restoreGeometry(m_settings->value("geometry").toByteArray());
    restoreState(m_settings->value("windowState").toByteArray());
    m_mainSplitter->restoreState(m_settings->value("mainSplitter").toByteArray());
    m_leftSplitter->restoreState(m_settings->value("leftSplitter").toByteArray());
    QString lastDir = m_settings->value("lastDirectory", QDir::homePath()).toString();
    QModelIndex index = m_dirModel->index(lastDir);
    if (index.isValid()) {
        m_directoryView->scrollTo(index);
        m_directoryView->setCurrentIndex(index);
        onDirectorySelected(index);
    }
}
void MainWindow::saveSettings()
{
    m_settings->setValue("geometry", saveGeometry());
    m_settings->setValue("windowState", saveState());
    m_settings->setValue("mainSplitter", m_mainSplitter->saveState());
    m_settings->setValue("leftSplitter", m_leftSplitter->saveState());
    QModelIndex currentIndex = m_directoryView->currentIndex();
    if (currentIndex.isValid()) {
        m_settings->setValue("lastDirectory", m_dirModel->filePath(currentIndex));
    }
}
void MainWindow::loadThumbnails(const QString &path)
{
    if (m_thumbnailWatcher.isRunning()) {
        m_thumbnailWatcher.cancel();
        m_thumbnailWatcher.waitForFinished();
    }

    m_thumbnailList->clear();
    QDir directory(path);
    QStringList filters;
    filters << "*.jpg" << "*.jpeg" << "*.png" << "*.bmp";
    QStringList imageFiles = directory.entryList(filters, QDir::Files);

    if (imageFiles.isEmpty()) return;

    QFuture<void> future = QtConcurrent::run([this, path, imageFiles]() {
        QFontMetrics fm(m_thumbnailList->font());
        for (const QString &fileName : imageFiles) {
            if (m_thumbnailWatcher.isCanceled()) break;
            
            QString filePath = path + "/" + fileName;
            QPixmap thumbnail;

            if (m_thumbnailCache.contains(filePath)) {
                thumbnail = m_thumbnailCache.value(filePath);
            } else {
                QImage img(filePath);
                if (!img.isNull()) {
                    QImage scaledImg = img.scaled(THUMBNAIL_SIZE, THUMBNAIL_SIZE, Qt::KeepAspectRatio, Qt::SmoothTransformation);
                    thumbnail = QPixmap::fromImage(scaledImg);
                    m_thumbnailCache[filePath] = thumbnail;
                }
            }

            if (thumbnail.isNull()) continue;
            
            QString elidedText = fm.elidedText(fileName, Qt::ElideRight, THUMBNAIL_SIZE);

            QMetaObject::invokeMethod(this, [this, elidedText, filePath, thumbnail]() {
                QListWidgetItem *item = new QListWidgetItem(QIcon(thumbnail), elidedText);
                item->setData(Qt::UserRole, filePath);
                m_thumbnailList->addItem(item);
            }, Qt::QueuedConnection);
        }
    });

    m_thumbnailWatcher.setFuture(future);
}
void MainWindow::onDirectorySelected(const QModelIndex &index)
{
    QString path = m_dirModel->filePath(index);
    loadThumbnails(path);
}
void MainWindow::onThumbnailSelected(QListWidgetItem *item)
{
    openImage(item->data(Qt::UserRole).toString());
}
void MainWindow::onImageDropped(const QString& filePath)
{
    openImage(filePath);
}
void MainWindow::onThumbnailGenerationFinished()
{
}
void MainWindow::openDirectory()
{
    QString dir = QFileDialog::getExistingDirectory(this, "Chọn thư mục", QDir::homePath());
    if (!dir.isEmpty()) {
        QModelIndex index = m_dirModel->index(dir);
        if (index.isValid()) {
            m_directoryView->scrollTo(index);
            m_directoryView->setCurrentIndex(index);
            onDirectorySelected(index);
        }
    }
}
void MainWindow::pushToUndoStack() {
    if (!m_currentMat.empty()) {
        m_undoStack.push(m_currentMat.clone());
        m_redoStack.clear();
        updateUndoRedoActions();
    }
}
void MainWindow::updateUndoRedoActions() {
    m_undoAct->setEnabled(!m_undoStack.isEmpty());
    m_redoAct->setEnabled(!m_redoStack.isEmpty());
    m_saveAct->setEnabled(!m_currentMat.empty() && !m_currentImagePath.isEmpty());
    m_saveAsAct->setEnabled(!m_currentMat.empty());
    m_copyAct->setEnabled(!m_currentMat.empty());
}
void MainWindow::undo() {
    if (m_undoStack.isEmpty()) return;
    m_redoStack.push(m_currentMat.clone());
    m_currentMat = m_undoStack.pop();
    m_photoView->setPhoto(ImageProcessor::cvMatToQPixmap(m_currentMat));
    updateUndoRedoActions();
}
void MainWindow::redo() {
    if (m_redoStack.isEmpty()) return;
    m_undoStack.push(m_currentMat.clone());
    m_currentMat = m_redoStack.pop();
    m_photoView->setPhoto(ImageProcessor::cvMatToQPixmap(m_currentMat));
    updateUndoRedoActions();
}
void MainWindow::applyCropFromView()
{
    if (m_currentMat.empty()) return;

    QRectF selectionRect = m_photoView->getSelectionInSceneCoords();
    if (selectionRect.isEmpty() || !selectionRect.isValid()) {
        QMessageBox::information(this, "Thông báo", "Vui lòng chọn một vùng để cắt.");
        return;
    }
    
    pushToUndoStack();
    
    cv::Rect roi(selectionRect.x(), selectionRect.y(), selectionRect.width(), selectionRect.height());

    cv::Mat croppedMat = ImageProcessor::crop(m_currentMat, roi);

    if (!croppedMat.empty()) {
        m_currentMat = croppedMat.clone();
        m_photoView->setPhoto(ImageProcessor::cvMatToQPixmap(m_currentMat));
    } else {
        QMessageBox::warning(this, "Lỗi", "Không thể cắt ảnh. Vùng chọn có thể nằm ngoài ảnh.");
        m_undoStack.pop();
    }
    
    m_photoView->setMode(PhotoEditorView::Mode::None);
    updateUndoRedoActions();
}
void MainWindow::applyResize() {
    if (m_currentMat.empty()) return;
    
    int mode = m_resizeModeGroup->checkedId();
    cv::Mat resizedMat;

    if (mode == 0) { // Theo Pixel
        if (m_widthEdit->text().isEmpty() || m_heightEdit->text().isEmpty()) return;
        int w = m_widthEdit->text().toInt();
        int h = m_heightEdit->text().toInt();
        resizedMat = ImageProcessor::resize(m_currentMat, w, h, true);
    } else { // Theo Phần trăm
        if (m_percentEdit->text().isEmpty()) return;
        double percentage = m_percentEdit->text().toDouble();
        resizedMat = ImageProcessor::resize(m_currentMat, percentage);
    }

    if (!resizedMat.empty()) {
        pushToUndoStack();
        m_currentMat = resizedMat.clone();
        m_photoView->setPhoto(ImageProcessor::cvMatToQPixmap(m_currentMat));
        updateUndoRedoActions();
    }
}
void MainWindow::onCropRatioSelected(int id) {
    if (m_currentMat.empty()) {
        return;
    }

    m_customCropInputsWidget->setVisible(id == 4);

    double ratio = 0.0;
    switch(id) {
        case 0: ratio = 0.0; break;
        case 1: ratio = 1.0; break;
        case 2: ratio = 4.0 / 3.0; break;
        case 3: ratio = 16.0 / 9.0; break;
        case 4: {
            if (m_customRatioRadio->isChecked()) {
                double w = m_customRatioWidthEdit->text().toDouble();
                double h = m_customRatioHeightEdit->text().toDouble();
                if (h > 0) ratio = w / h;
            } else {
                double w = m_customDimWidthEdit->text().toDouble();
                double h = m_customDimHeightEdit->text().toDouble();
                 if (h > 0) ratio = w / h;
            }
            break;
        }
    }
    
    m_photoView->setMode(PhotoEditorView::Mode::Crop);
    m_photoView->setCropAspectRatio(ratio);
    m_photoView->setFocus();
}
void MainWindow::flipHorizontal() {
    if (m_currentMat.empty()) return;
    pushToUndoStack();
    m_currentMat = ImageProcessor::flip(m_currentMat, 1);
    m_photoView->setPhoto(ImageProcessor::cvMatToQPixmap(m_currentMat));
    updateUndoRedoActions();
}
void MainWindow::flipVertical() {
    if (m_currentMat.empty()) return;
    pushToUndoStack();
    m_currentMat = ImageProcessor::flip(m_currentMat, 0);
    m_photoView->setPhoto(ImageProcessor::cvMatToQPixmap(m_currentMat));
    updateUndoRedoActions();
}
void MainWindow::rotateLeft() {
    if (m_currentMat.empty()) return;
    pushToUndoStack();
    m_currentMat = ImageProcessor::rotate(m_currentMat, 270);
    m_photoView->setPhoto(ImageProcessor::cvMatToQPixmap(m_currentMat));
    updateUndoRedoActions();
}
void MainWindow::rotateRight() {
    if (m_currentMat.empty()) return;
    pushToUndoStack();
    m_currentMat = ImageProcessor::rotate(m_currentMat, 90);
    m_photoView->setPhoto(ImageProcessor::cvMatToQPixmap(m_currentMat));
    updateUndoRedoActions();
}
void MainWindow::performFreeRotation(int angle) {
    if (m_matBeforeRotation.empty()) return;
    if (m_freeRotateSpinBox->value() != angle) {
        m_freeRotateSpinBox->setValue(angle);
    }
    m_currentMat = ImageProcessor::rotateArbitrary(m_matBeforeRotation, angle);
    m_photoView->setPhoto(ImageProcessor::cvMatToQPixmap(m_currentMat));
}
void MainWindow::performStraighten(int angle) {
    if (m_matBeforeRotation.empty()) return;
    if (m_straightenSpinBox->value() != angle) {
        m_straightenSpinBox->setValue(angle);
    }
    m_currentMat = ImageProcessor::rotateArbitrary(m_matBeforeRotation, angle);
    m_photoView->setPhoto(ImageProcessor::cvMatToQPixmap(m_currentMat));
}
void MainWindow::applyRotation() {
    if (m_matBeforeRotation.empty()) return;
    m_undoStack.push(m_matBeforeRotation);
    m_redoStack.clear();
    updateUndoRedoActions();
    m_matBeforeRotation = cv::Mat();
    toggleContextualToolbar(nullptr);
}
void MainWindow::cancelRotation() {
    if (m_matBeforeRotation.empty()) return;
    m_currentMat = m_matBeforeRotation.clone();
    m_photoView->setPhoto(ImageProcessor::cvMatToQPixmap(m_currentMat));
    m_matBeforeRotation = cv::Mat();
    toggleContextualToolbar(nullptr);
}
