#include "MainWindow.h"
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
    m_thumbnailList->setWordWrap(false); // *** SỬA LỖI 3: Không cho wrap text ***
    m_thumbnailList->setSpacing(10);
    m_thumbnailList->setSelectionMode(QAbstractItemView::SingleSelection);

    m_leftSplitter = new QSplitter(Qt::Vertical, this);
    m_leftSplitter->addWidget(m_directoryView);
    m_leftSplitter->addWidget(m_thumbnailList);
    m_leftSplitter->setSizes({200, 500});

    m_photoView = new PhotoEditorView(this);
    m_mergeWidget = createMergePanel();

    m_mainAreaStackedWidget = new QStackedWidget;
    m_mainAreaStackedWidget->addWidget(m_photoView);
    m_mainAreaStackedWidget->addWidget(m_mergeWidget);

    m_mainSplitter = new QSplitter(Qt::Horizontal, this);
    m_mainSplitter->addWidget(m_leftSplitter);
    m_mainSplitter->addWidget(m_mainAreaStackedWidget);
    m_mainSplitter->setSizes({300, 900});

    setCentralWidget(m_mainSplitter);
}

QIcon MainWindow::createCropIcon() {
    QPixmap pixmap(32, 32);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(QPen(palette().color(QPalette::WindowText), 2));
    painter.drawRect(4,4,24,24);
    painter.drawLine(10,4,10,28);
    painter.drawLine(4,18,28,18);
    return QIcon(pixmap);
}

QIcon MainWindow::createResizeIcon() {
    QPixmap pixmap(32, 32);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setBrush(Qt::NoBrush);
    painter.setPen(QPen(palette().color(QPalette::WindowText), 2));
    painter.drawRect(4, 4, 24, 24);
    painter.setBrush(palette().color(QPalette::Base));
    painter.drawRect(12, 12, 16, 16);
    return QIcon(pixmap);
}

QIcon MainWindow::createRotateIcon(bool clockwise) {
    QPixmap pixmap(32, 32);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(QPen(palette().color(QPalette::WindowText), 2));
    
    painter.drawArc(6, 6, 20, 20, 45 * 16, 270 * 16);
    if (clockwise) {
        painter.drawLine(26, 16, 26, 10);
        painter.drawLine(26, 16, 20, 16);
    } else {
        painter.drawLine(6, 16, 6, 10);
        painter.drawLine(6, 16, 12, 16);
    }
    return QIcon(pixmap);
}

QIcon MainWindow::createFreeRotateIcon() {
    QPixmap pixmap(32, 32);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(QPen(palette().color(QPalette::WindowText), 2));
    painter.drawArc(6, 6, 20, 20, 0, 360 * 16);
    painter.setBrush(palette().color(QPalette::WindowText));
    painter.drawEllipse(14, 14, 4, 4);
    return QIcon(pixmap);
}

QIcon MainWindow::createStraightenIcon() {
    QPixmap pixmap(32, 32);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.translate(16, 16);
    painter.rotate(15);
    painter.setPen(QPen(palette().color(QPalette::WindowText), 2));
    painter.drawRect(-12, -8, 24, 16);
    painter.setPen(QPen(palette().color(QPalette::WindowText), 1, Qt::DashLine));
    painter.drawLine(-16, 0, 16, 0);
    return QIcon(pixmap);
}

QIcon MainWindow::createFlipIcon(bool vertical) {
    QPixmap pixmap(32, 32);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(QPen(palette().color(QPalette::WindowText), 1, Qt::DashLine));
    
    if (vertical) {
        painter.drawLine(4, 16, 28, 16);
        QPolygonF original;
        original << QPointF(12, 6) << QPointF(20, 6) << QPointF(16, 14);
        QPolygonF flipped;
        flipped << QPointF(12, 26) << QPointF(20, 26) << QPointF(16, 18);
        painter.setPen(Qt::NoPen);
        painter.setBrush(palette().color(QPalette::WindowText));
        painter.drawPolygon(original);
        painter.drawPolygon(flipped);
    } else { // Horizontal
        painter.drawLine(16, 4, 16, 28);
        QPolygonF original;
        original << QPointF(6, 12) << QPointF(6, 20) << QPointF(14, 16);
        QPolygonF flipped;
        flipped << QPointF(26, 12) << QPointF(26, 20) << QPointF(18, 16);
        painter.setPen(Qt::NoPen);
        painter.setBrush(palette().color(QPalette::WindowText));
        painter.drawPolygon(original);
        painter.drawPolygon(flipped);
    }
    return QIcon(pixmap);
}


void MainWindow::createActions()
{
    m_openDirAct = new QAction(style()->standardIcon(QStyle::SP_DirOpenIcon), "Mở", this);
    m_saveAsAct = new QAction(style()->standardIcon(QStyle::SP_DialogSaveButton), "Lưu như...", this);
    m_undoAct = new QAction(style()->standardIcon(QStyle::SP_ArrowBack), "Undo", this);
    m_redoAct = new QAction(style()->standardIcon(QStyle::SP_ArrowForward), "Redo", this);
}

void MainWindow::createMainToolbar()
{
    QToolBar *mainToolBar = addToolBar("Main");
    mainToolBar->setIconSize(QSize(24, 24));
    mainToolBar->setMovable(false);
    mainToolBar->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);

    mainToolBar->addAction(m_openDirAct);
    mainToolBar->addAction(m_saveAsAct);
    mainToolBar->addSeparator();
    mainToolBar->addAction(m_undoAct);
    mainToolBar->addAction(m_redoAct);
    mainToolBar->addSeparator();

    QAction *cropAct = new QAction(createCropIcon(), "Cắt", this);
    connect(cropAct, &QAction::triggered, this, &MainWindow::showCropPanel);
    mainToolBar->addAction(cropAct);

    QAction *resizeAct = new QAction(createResizeIcon(), "Resize", this);
    connect(resizeAct, &QAction::triggered, this, &MainWindow::showResizePanel);
    mainToolBar->addAction(resizeAct);

    QAction *flipAct = new QAction(createFlipIcon(false), "Lật & Thẳng", this);
    connect(flipAct, &QAction::triggered, this, &MainWindow::showFlipPanel);
    mainToolBar->addAction(flipAct);

    QAction *rotateAct = new QAction(createRotateIcon(true), "Xoay", this);
    connect(rotateAct, &QAction::triggered, this, &MainWindow::showRotatePanel);
    mainToolBar->addAction(rotateAct);
    
    mainToolBar->addSeparator();

    QAction *mergeAct = new QAction(style()->standardIcon(QStyle::SP_FileDialogNewFolder), "Gộp ảnh", this);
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

    // *** SỬA LỖI 4: Tạo toolbar mới cho xoay tự do và làm thẳng ***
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

// *** SỬA LỖI 2: Điều chỉnh layout cho gọn hơn ***
QWidget* MainWindow::createResizePanel() {
    QWidget *panel = new QWidget();
    QHBoxLayout *layout = new QHBoxLayout(panel);
    layout->setSpacing(10);
    layout->setContentsMargins(10, 2, 10, 2);

    m_resizeModeGroup = new QButtonGroup(this);

    // --- Pixel Group ---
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

    // --- Percent Group ---
    QRadioButton* percentRadio = new QRadioButton("Theo %:");
    m_percentEdit = new QLineEdit();
    m_percentEdit->setPlaceholderText("%");
    m_percentEdit->setValidator(new QIntValidator(1, 1000, this));
    m_percentEdit->setMaximumWidth(50);

    m_resizeModeGroup->addButton(percentRadio, 1);

    // --- Main Layout ---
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
    
    QToolButton *flipVBtn = new QToolButton();
    flipVBtn->setIcon(createFlipIcon(true));
    flipVBtn->setToolTip("Lật dọc");
    connect(flipVBtn, &QToolButton::clicked, this, &MainWindow::flipVertical);

    QToolButton *flipHBtn = new QToolButton();
    flipHBtn->setIcon(createFlipIcon(false));
    flipHBtn->setToolTip("Lật ngang");
    connect(flipHBtn, &QToolButton::clicked, this, &MainWindow::flipHorizontal);

    QFrame* separator = new QFrame();
    separator->setFrameShape(QFrame::VLine);
    separator->setFrameShadow(QFrame::Sunken);

    // *** SỬA LỖI 4: Nút làm thẳng sẽ mở panel riêng ***
    QToolButton *straightenBtn = new QToolButton();
    straightenBtn->setIcon(createStraightenIcon());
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
    
    QToolButton *rotLeftBtn = new QToolButton();
    rotLeftBtn->setIcon(createRotateIcon(false));
    rotLeftBtn->setToolTip("Xoay trái 90°");
    connect(rotLeftBtn, &QToolButton::clicked, this, &MainWindow::rotateLeft);

    QToolButton *rotRightBtn = new QToolButton();
    rotRightBtn->setIcon(createRotateIcon(true));
    rotRightBtn->setToolTip("Xoay phải 90°");
    connect(rotRightBtn, &QToolButton::clicked, this, &MainWindow::rotateRight);

    // *** SỬA LỖI 4: Nút xoay tự do sẽ mở panel riêng ***
    QToolButton *freeRotateBtn = new QToolButton();
    freeRotateBtn->setIcon(createFreeRotateIcon());
    freeRotateBtn->setToolTip("Xoay tự do...");
    connect(freeRotateBtn, &QToolButton::clicked, this, &MainWindow::showFreeRotatePanel);

    layout->addWidget(rotLeftBtn);
    layout->addWidget(rotRightBtn);
    layout->addWidget(freeRotateBtn);
    layout->addStretch();

    return panel;
}

// *** SỬA LỖI 4: Panel mới cho xoay tự do ***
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

// *** SỬA LỖI 4: Panel mới cho làm thẳng ***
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


QWidget* MainWindow::createMergePanel() {
    QWidget *panel = new QWidget();
    QVBoxLayout *mainLayout = new QVBoxLayout(panel);

    m_mergeImageList = new MergeListWidget(this);

    QHBoxLayout *buttonLayout = new QHBoxLayout();
    QPushButton *addBtn = new QPushButton("Thêm ảnh...");
    connect(addBtn, &QPushButton::clicked, this, &MainWindow::addImagesToMergeList);
    QPushButton *removeBtn = new QPushButton("Xóa");
    connect(removeBtn, &QPushButton::clicked, this, &MainWindow::removeSelectedMergeImage);
    buttonLayout->addWidget(addBtn);
    buttonLayout->addWidget(removeBtn);
    buttonLayout->addStretch();

    QHBoxLayout *optionsLayout = new QHBoxLayout();
    m_horizontalMergeRadio = new QRadioButton("Gộp ngang");
    m_verticalMergeRadio = new QRadioButton("Gộp dọc");
    m_horizontalMergeRadio->setChecked(true);
    optionsLayout->addWidget(m_horizontalMergeRadio);
    optionsLayout->addWidget(m_verticalMergeRadio);
    optionsLayout->addWidget(new QLabel("Khoảng cách:"));
    m_separationSpinBox = new QSpinBox();
    m_separationSpinBox->setRange(0, 500);
    m_separationSpinBox->setValue(10);
    m_separationSpinBox->setSuffix(" px");
    optionsLayout->addWidget(m_separationSpinBox);
    optionsLayout->addStretch();

    QHBoxLayout* finalButtonsLayout = new QHBoxLayout();
    QPushButton *previewBtn = new QPushButton("Xem trước");
    connect(previewBtn, &QPushButton::clicked, this, &MainWindow::previewMerge);
    QPushButton *combineBtn = new QPushButton("Gộp lại");
    connect(combineBtn, &QPushButton::clicked, this, &MainWindow::executeMerge);
    QPushButton *closeBtn = new QPushButton("Đóng");
    connect(closeBtn, &QPushButton::clicked, this, &MainWindow::exitMergeMode);
    finalButtonsLayout->addStretch();
    finalButtonsLayout->addWidget(previewBtn);
    finalButtonsLayout->addWidget(combineBtn);
    finalButtonsLayout->addWidget(closeBtn);

    mainLayout->addWidget(m_mergeImageList);
    mainLayout->addLayout(buttonLayout);
    mainLayout->addLayout(optionsLayout);
    mainLayout->addLayout(finalButtonsLayout);

    return panel;
}

void MainWindow::createConnections()
{
    connect(m_directoryView->selectionModel(), &QItemSelectionModel::currentChanged, this, &MainWindow::onDirectorySelected);
    connect(m_thumbnailList, &QListWidget::itemClicked, this, &MainWindow::onThumbnailSelected);
    connect(&m_thumbnailWatcher, &QFutureWatcher<void>::finished, this, &MainWindow::onThumbnailGenerationFinished);
    connect(m_openDirAct, &QAction::triggered, this, &MainWindow::openDirectory);
    connect(m_saveAsAct, &QAction::triggered, this, &MainWindow::saveAs);
    connect(m_undoAct, &QAction::triggered, this, &MainWindow::undo);
    connect(m_redoAct, &QAction::triggered, this, &MainWindow::redo);
    connect(m_photoView, &PhotoEditorView::cropConfirmed, this, &MainWindow::applyCropFromView);
    connect(m_photoView, &PhotoEditorView::imageDropped, this, &MainWindow::onImageDropped);
    connect(m_mergeImageList, &MergeListWidget::imagesDropped, this, &MainWindow::addDroppedImagesToMergeList);
}

void MainWindow::toggleContextualToolbar(QToolBar* toolbar) {
    // Hủy thao tác xoay/làm thẳng nếu đang thực hiện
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

// *** SỬA LỖI 4: Slots mới để hiển thị panel ***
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
        // Reset slider/spinbox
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
            
            // *** SỬA LỖI 3: Cắt text cho vừa thumbnail ***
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

void MainWindow::openImage(const QString& filePath) {
    if (filePath.isEmpty()) return;

    exitMergeMode();
    toggleContextualToolbar(nullptr); // Tắt mọi toolbar chức năng

    m_currentImagePath = filePath;
    m_currentMat = ImageProcessor::loadImageFromPath(m_currentImagePath);
    
    m_undoStack.clear();
    m_redoStack.clear();
    updateUndoRedoActions();

    if (!m_currentMat.empty()) {
        m_photoView->setPhoto(ImageProcessor::cvMatToQPixmap(m_currentMat));
    } else {
        QMessageBox::warning(this, "Lỗi", "Không thể mở ảnh: " + m_currentImagePath);
    }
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

void MainWindow::saveAs()
{
    if (m_photoView->scene()->items().isEmpty()) {
        QMessageBox::information(this, "Thông báo", "Không có gì để lưu.");
        return;
    }

    QString filePath = QFileDialog::getSaveFileName(this, "Lưu ảnh", QDir::homePath(), "PNG (*.png);;JPEG (*.jpg *.jpeg)");
    if (filePath.isEmpty()) return;

    QPixmap pixmap = m_photoView->getSceneAsPixmap();
    if (!pixmap.save(filePath)) {
        QMessageBox::warning(this, "Lỗi", "Không thể lưu ảnh.");
    } else {
        QMessageBox::information(this, "Thành công", "Đã lưu ảnh tại: " + filePath);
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
    
    QGraphicsPixmapItem* pixmapItem = m_photoView->getPhotoItem();
    if (!pixmapItem) return;

    QRectF itemRect = pixmapItem->mapFromScene(selectionRect).boundingRect();

    cv::Rect roi(itemRect.x(), itemRect.y(), itemRect.width(), itemRect.height());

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

// *** SỬA LỖI 1: Luôn kích hoạt chế độ cắt khi panel hiện ***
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

// *** SỬA LỖI 1 (Gộp ảnh): Chỉnh sửa cách tạo item ***
void MainWindow::addImagesToMergeList() {
    QStringList filePaths = QFileDialog::getOpenFileNames(this, "Chọn ảnh để gộp", QDir::homePath(), "Image Files (*.png *.jpg *.jpeg *.bmp)");
    for (const QString& path : filePaths) {
        QPixmap pixmap(path);
        if (pixmap.isNull()) continue;
        
        QListWidgetItem* item = new QListWidgetItem();
        item->setIcon(QIcon(pixmap.scaled(m_mergeImageList->iconSize(), Qt::KeepAspectRatio, Qt::SmoothTransformation)));
        item->setSizeHint(m_mergeImageList->iconSize() + QSize(10,10));
        item->setData(Qt::UserRole, path);
        // Đảm bảo không có text và không có vùng chọn text
        item->setFlags(item->flags() & ~Qt::ItemIsUserCheckable);
        m_mergeImageList->addItem(item);
    }
}

void MainWindow::addDroppedImagesToMergeList(const QList<QUrl>& urls) {
    for (const QUrl& url : urls) {
        QString path = url.toLocalFile();
        QPixmap pixmap(path);
        if (pixmap.isNull()) continue;

        QListWidgetItem* item = new QListWidgetItem();
        item->setIcon(QIcon(pixmap.scaled(m_mergeImageList->iconSize(), Qt::KeepAspectRatio, Qt::SmoothTransformation)));
        item->setSizeHint(m_mergeImageList->iconSize() + QSize(10,10));
        item->setData(Qt::UserRole, path);
        item->setFlags(item->flags() & ~Qt::ItemIsUserCheckable);
        m_mergeImageList->addItem(item);
    }
}


void MainWindow::removeSelectedMergeImage() {
    qDeleteAll(m_mergeImageList->selectedItems());
}

cv::Mat MainWindow::generateMergedImage() {
    if (m_mergeImageList->count() < 1) {
        return cv::Mat();
    }

    std::vector<cv::Mat> images;
    for (int i = 0; i < m_mergeImageList->count(); ++i) {
        QString path = m_mergeImageList->item(i)->data(Qt::UserRole).toString();
        cv::Mat img = ImageProcessor::loadImageFromPath(path);
        if (!img.empty()) {
            images.push_back(img);
        }
    }

    if (images.empty()) {
        return cv::Mat();
    }
    if (images.size() == 1) {
        return images[0];
    }

    int separation = m_separationSpinBox->value();
    bool isHorizontal = m_horizontalMergeRadio->isChecked();
    cv::Mat result;

    if (isHorizontal) {
        int maxHeight = 0;
        for (const auto& img : images) if (img.rows > maxHeight) maxHeight = img.rows;
        
        std::vector<cv::Mat> resizedImages;
        for (const auto& img : images) {
            cv::Mat temp;
            double scale = (double)maxHeight / img.rows;
            cv::resize(img, temp, cv::Size(), scale, scale);
            resizedImages.push_back(temp);
        }

        cv::Mat separator(maxHeight, separation, resizedImages[0].type(), cv::Scalar(255, 255, 255));
        result = resizedImages[0];
        for (size_t i = 1; i < resizedImages.size(); ++i) {
            cv::hconcat(result, separator, result);
            cv::hconcat(result, resizedImages[i], result);
        }
    } else {
        int maxWidth = 0;
        for (const auto& img : images) if (img.cols > maxWidth) maxWidth = img.cols;

        std::vector<cv::Mat> resizedImages;
        for (const auto& img : images) {
            cv::Mat temp;
            double scale = (double)maxWidth / img.cols;
            cv::resize(img, temp, cv::Size(), scale, scale);
            resizedImages.push_back(temp);
        }

        cv::Mat separator(separation, maxWidth, resizedImages[0].type(), cv::Scalar(255, 255, 255));
        result = resizedImages[0];
        for (size_t i = 1; i < resizedImages.size(); ++i) {
            cv::vconcat(result, separator, result);
            cv::vconcat(result, resizedImages[i], result);
        }
    }
    return result;
}


void MainWindow::executeMerge() {
    cv::Mat result = generateMergedImage();
    if (result.empty()) {
        QMessageBox::warning(this, "Lỗi", "Không thể tạo ảnh gộp. Vui lòng kiểm tra lại danh sách ảnh.");
        return;
    }
    pushToUndoStack();
    m_currentMat = result.clone();
    m_photoView->setPhoto(ImageProcessor::cvMatToQPixmap(m_currentMat));
    exitMergeMode();
    updateUndoRedoActions();
}

void MainWindow::previewMerge() {
    cv::Mat result = generateMergedImage();
    if (result.empty()) {
        QMessageBox::warning(this, "Lỗi", "Không thể tạo ảnh xem trước. Vui lòng kiểm tra lại danh sách ảnh.");
        return;
    }
    
    QDialog previewDialog(this);
    previewDialog.setWindowTitle("Xem trước ảnh gộp");
    QLabel *imageLabel = new QLabel;
    QPixmap pixmap = ImageProcessor::cvMatToQPixmap(result);
    
    QScreen *screen = QGuiApplication::primaryScreen();
    QRect screenGeometry = screen->geometry();
    if (pixmap.width() > screenGeometry.width() * 0.8 || pixmap.height() > screenGeometry.height() * 0.8) {
        pixmap = pixmap.scaled(screenGeometry.size() * 0.8, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    }
    imageLabel->setPixmap(pixmap);
    QVBoxLayout *layout = new QVBoxLayout;
    layout->addWidget(imageLabel);
    previewDialog.setLayout(layout);
    previewDialog.exec();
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

// *** SỬA LỖI 4: Slots mới cho panel xoay/làm thẳng ***
void MainWindow::performFreeRotation(int angle) {
    if (m_matBeforeRotation.empty()) return;
    
    // Cập nhật spinbox tương ứng
    if (m_freeRotateSpinBox->value() != angle) {
        m_freeRotateSpinBox->setValue(angle);
    }
    
    m_currentMat = ImageProcessor::rotateArbitrary(m_matBeforeRotation, angle);
    m_photoView->setPhoto(ImageProcessor::cvMatToQPixmap(m_currentMat));
}

void MainWindow::performStraighten(int angle) {
    if (m_matBeforeRotation.empty()) return;

    // Cập nhật spinbox tương ứng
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
    m_matBeforeRotation = cv::Mat(); // Xóa ảnh tạm
    toggleContextualToolbar(nullptr); // Ẩn panel
}

void MainWindow::cancelRotation() {
    if (m_matBeforeRotation.empty()) return;
    m_currentMat = m_matBeforeRotation.clone();
    m_photoView->setPhoto(ImageProcessor::cvMatToQPixmap(m_currentMat));
    m_matBeforeRotation = cv::Mat(); // Xóa ảnh tạm
    toggleContextualToolbar(nullptr); // Ẩn panel
}


void MainWindow::showMergePanel() {
    toggleContextualToolbar(nullptr);
    m_mainAreaStackedWidget->setCurrentIndex(1);
}

void MainWindow::exitMergeMode() {
    m_mainAreaStackedWidget->setCurrentIndex(0);
}
