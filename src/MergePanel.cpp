#include "MergePanel.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QScrollArea>
#include <QLabel>
#include <QPushButton>
#include <QRadioButton>
#include <QSpinBox>
#include <QSlider>
#include <QCheckBox>
#include <QButtonGroup>
#include <QFileDialog>
#include <QColorDialog>
#include <QMessageBox>
#include <QPainter>
#include <QFrame>

ThumbnailListWidget::ThumbnailListWidget(QWidget *parent) : QListWidget(parent) {
    setAcceptDrops(true);
    setIconSize(QSize(100, 100));
    setViewMode(QListWidget::IconMode);
    setFlow(QListWidget::LeftToRight);
    setWrapping(false);
    setWordWrap(false);
    setSpacing(10);
    setDragDropMode(QAbstractItemView::InternalMove);
    setSelectionMode(QAbstractItemView::ExtendedSelection);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    setMinimumHeight(120);
    
    // SỬA LỖI: Loại bỏ các thuộc tính gây ra lỗi kéo thả tự do.
    // Chỉ cần InternalMove là đủ để sắp xếp lại thứ tự.
    // setMovement(QListView::Snap);
    // setGridSize(QSize(iconSize().width() + spacing(), iconSize().height() + spacing()));
}

void ThumbnailListWidget::dragEnterEvent(QDragEnterEvent *event) {
    if (event->mimeData()->hasUrls()) event->acceptProposedAction();
    else QListWidget::dragEnterEvent(event);
}

void ThumbnailListWidget::dragMoveEvent(QDragMoveEvent *event) {
    if (event->mimeData()->hasUrls()) event->acceptProposedAction();
    else QListWidget::dragMoveEvent(event);
}

void ThumbnailListWidget::dropEvent(QDropEvent *event) {
    if (event->mimeData()->hasUrls()) {
        emit imagesDropped(event->mimeData()->urls());
        event->acceptProposedAction();
    } else {
        QListWidget::dropEvent(event);
    }
}

MergePanel::MergePanel(QWidget *parent)
    : QWidget(parent), m_backgroundColor(Qt::white)
{
    setupUI();
    createConnections();
    onOrientationChanged(0); // Cập nhật text ban đầu
    updatePreview();
}

void MergePanel::setupUI() {
    m_mainLayout = new QVBoxLayout(this);
    m_mainLayout->setContentsMargins(5, 5, 5, 5);
    m_mainLayout->setSpacing(5);

    QHBoxLayout *contentLayout = new QHBoxLayout();

    QFrame *optionsFrame = new QFrame();
    optionsFrame->setFixedWidth(300);
    optionsFrame->setFrameShape(QFrame::StyledPanel);
    QVBoxLayout *leftOptionsLayout = new QVBoxLayout(optionsFrame);
    createOptionsSection();
    leftOptionsLayout->addLayout(m_optionsLayout);
    leftOptionsLayout->addStretch();

    QVBoxLayout *rightLayout = new QVBoxLayout();
    createTopSection();
    
    m_previewArea = new QScrollArea();
    m_previewArea->setWidgetResizable(true);
    m_previewArea->setStyleSheet("background-color: #333;");
    m_previewLabel = new QLabel("Thêm ảnh để bắt đầu gộp...");
    m_previewLabel->setAlignment(Qt::AlignCenter);
    m_previewArea->setWidget(m_previewLabel);

    rightLayout->addLayout(m_topSectionLayout);
    rightLayout->addWidget(m_previewArea);

    contentLayout->addWidget(optionsFrame);
    contentLayout->addLayout(rightLayout);
    
    m_mainLayout->addLayout(contentLayout);
}

void MergePanel::createTopSection() {
    m_topSectionLayout = new QVBoxLayout();
    m_imageList = new ThumbnailListWidget(this);

    QHBoxLayout *buttonLayout = new QHBoxLayout();
    m_btnAdd = new QPushButton("Thêm ảnh...");
    m_btnRemove = new QPushButton("Xóa ảnh");
    m_btnClear = new QPushButton("Xóa hết");
    buttonLayout->addWidget(m_btnAdd);
    buttonLayout->addWidget(m_btnRemove);
    buttonLayout->addWidget(m_btnClear);
    buttonLayout->addStretch();

    m_topSectionLayout->addWidget(m_imageList);
    m_topSectionLayout->addLayout(buttonLayout);
}

void MergePanel::createOptionsSection() {
    m_optionsLayout = new QGridLayout();
    m_optionsLayout->setSpacing(10);
    int row = 0;

    m_orientationGroup = new QButtonGroup(this);
    m_radioVertical = new QRadioButton("Gộp dọc");
    m_radioHorizontal = new QRadioButton("Gộp ngang");
    m_radioHorizontal->setChecked(true);
    m_orientationGroup->addButton(m_radioVertical, 1);
    m_orientationGroup->addButton(m_radioHorizontal, 0);
    m_optionsLayout->addWidget(m_radioVertical, row, 0);
    m_optionsLayout->addWidget(m_radioHorizontal, row, 1);
    row++;

    m_optionsLayout->addWidget(new QLabel("Kích thước đầu ra:"), row, 0);
    m_resultingSizeLabel = new QLabel("N/A");
    m_optionsLayout->addWidget(m_resultingSizeLabel, row, 1);
    row++;

    m_optionsLayout->addWidget(new QFrame(), row++, 0, 1, 2);

    m_fitGroup = new QButtonGroup(this);
    m_radioFitWidth = new QRadioButton(); // Text sẽ được set động
    m_fitWidthSpinBox = new QSpinBox();
    m_fitWidthSpinBox->setRange(10, 8000);
    m_fitWidthSpinBox->setValue(500);
    m_radioOriginalSize = new QRadioButton("Kích thước gốc");
    m_radioFirstImageSize = new QRadioButton("Size ảnh đầu tiên");
    m_radioOriginalSize->setChecked(true);
    m_fitGroup->addButton(m_radioFitWidth, 0);
    m_fitGroup->addButton(m_radioOriginalSize, 1);
    m_fitGroup->addButton(m_radioFirstImageSize, 2);
    m_optionsLayout->addWidget(m_radioFitWidth, row, 0, 1, 1);
    m_optionsLayout->addWidget(m_fitWidthSpinBox, row, 1, 1, 1);
    row++;
    m_optionsLayout->addWidget(m_radioOriginalSize, row++, 0, 1, 2);
    m_optionsLayout->addWidget(m_radioFirstImageSize, row++, 0, 1, 2);
    
    m_optionsLayout->addWidget(new QFrame(), row++, 0, 1, 2);

    m_marginLabel = new QLabel("Lề (Margin):");
    m_marginSlider = new QSlider(Qt::Horizontal);
    m_marginSlider->setRange(0, 100);
    m_marginSpinBox = new QSpinBox();
    m_marginSpinBox->setRange(0, 100);
    m_optionsLayout->addWidget(m_marginLabel, row, 0);
    m_optionsLayout->addWidget(m_marginSpinBox, row, 1);
    row++;
    m_optionsLayout->addWidget(m_marginSlider, row++, 0, 1, 2);

    m_spacingLabel = new QLabel("Khoảng cách (Spacing):");
    m_spacingSlider = new QSlider(Qt::Horizontal);
    m_spacingSlider->setRange(0, 100);
    m_spacingSpinBox = new QSpinBox();
    m_spacingSpinBox->setRange(0, 100);
    m_optionsLayout->addWidget(m_spacingLabel, row, 0);
    m_optionsLayout->addWidget(m_spacingSpinBox, row, 1);
    row++;
    m_optionsLayout->addWidget(m_spacingSlider, row++, 0, 1, 2);

    m_roundnessLabel = new QLabel("Bo góc (%):");
    m_roundnessSlider = new QSlider(Qt::Horizontal);
    m_roundnessSlider->setRange(0, 50);
    m_roundnessSpinBox = new QSpinBox();
    m_roundnessSpinBox->setRange(0, 50);
    m_optionsLayout->addWidget(m_roundnessLabel, row, 0);
    m_optionsLayout->addWidget(m_roundnessSpinBox, row, 1);
    row++;
    m_optionsLayout->addWidget(m_roundnessSlider, row++, 0, 1, 2);
    
    m_optionsLayout->addWidget(new QFrame(), row++, 0, 1, 2);

    m_backgroundLabel = new QLabel("Màu nền:");
    m_bgColorButton = new QPushButton("Chọn màu");
    m_bgColorButton->setStyleSheet("background-color: white; color: black;");
    m_optionsLayout->addWidget(m_backgroundLabel, row, 0);
    m_optionsLayout->addWidget(m_bgColorButton, row, 1);
    row++;

    m_opacityLabel = new QLabel("Độ trong suốt nền:");
    m_opacitySlider = new QSlider(Qt::Horizontal);
    m_opacitySlider->setRange(0, 255);
    m_opacitySlider->setValue(255);
    m_opacitySpinBox = new QSpinBox();
    m_opacitySpinBox->setRange(0, 255);
    m_opacitySpinBox->setValue(255);
    m_optionsLayout->addWidget(m_opacityLabel, row, 0);
    m_optionsLayout->addWidget(m_opacitySpinBox, row, 1);
    row++;
    m_optionsLayout->addWidget(m_opacitySlider, row++, 0, 1, 2);

    m_optionsLayout->addWidget(new QFrame(), row++, 0, 1, 2);
    
    m_showFilenameCheckbox = new QCheckBox("Hiển thị tên file");
    m_optionsLayout->addWidget(m_showFilenameCheckbox, row++, 0, 1, 2);
    
    m_optionsLayout->setRowStretch(row, 1);
    row++;

    m_btnMerge = new QPushButton("Gộp và Lưu");
    m_btnMerge->setStyleSheet("background-color: #0078d4; color: white; padding: 8px;");
    m_btnClose = new QPushButton("Đóng");
    m_optionsLayout->addWidget(m_btnMerge, row, 0);
    m_optionsLayout->addWidget(m_btnClose, row, 1);
}

void MergePanel::createConnections() {
    connect(m_btnAdd, &QPushButton::clicked, this, &MergePanel::addImages);
    connect(m_btnRemove, &QPushButton::clicked, this, &MergePanel::removeSelectedImage);
    connect(m_btnClear, &QPushButton::clicked, this, &MergePanel::clearAllImages);
    connect(m_imageList, &ThumbnailListWidget::imagesDropped, this, &MergePanel::onImageDropped);
    connect(m_imageList->model(), &QAbstractItemModel::rowsMoved, this, &MergePanel::updatePreview);

    connect(m_orientationGroup, &QButtonGroup::idClicked, this, &MergePanel::onOrientationChanged);
    connect(m_fitGroup, &QButtonGroup::idClicked, this, &MergePanel::onFitToChanged);
    connect(m_fitWidthSpinBox, QOverload<int>::of(&QSpinBox::valueChanged), this, &MergePanel::updatePreview);
    
    connect(m_marginSlider, &QSlider::valueChanged, m_marginSpinBox, &QSpinBox::setValue);
    connect(m_marginSpinBox, QOverload<int>::of(&QSpinBox::valueChanged), m_marginSlider, &QSlider::setValue);
    connect(m_marginSpinBox, QOverload<int>::of(&QSpinBox::valueChanged), this, &MergePanel::updatePreview);

    connect(m_spacingSlider, &QSlider::valueChanged, m_spacingSpinBox, &QSpinBox::setValue);
    connect(m_spacingSpinBox, QOverload<int>::of(&QSpinBox::valueChanged), m_spacingSlider, &QSlider::setValue);
    connect(m_spacingSpinBox, QOverload<int>::of(&QSpinBox::valueChanged), this, &MergePanel::updatePreview);

    connect(m_roundnessSlider, &QSlider::valueChanged, m_roundnessSpinBox, &QSpinBox::setValue);
    connect(m_roundnessSpinBox, QOverload<int>::of(&QSpinBox::valueChanged), m_roundnessSlider, &QSlider::setValue);
    connect(m_roundnessSpinBox, QOverload<int>::of(&QSpinBox::valueChanged), this, &MergePanel::updatePreview);

    connect(m_bgColorButton, &QPushButton::clicked, this, &MergePanel::onBackgroundColorClicked);
    
    connect(m_opacitySlider, &QSlider::valueChanged, m_opacitySpinBox, &QSpinBox::setValue);
    connect(m_opacitySpinBox, QOverload<int>::of(&QSpinBox::valueChanged), m_opacitySlider, &QSlider::setValue);
    connect(m_opacitySpinBox, QOverload<int>::of(&QSpinBox::valueChanged), this, &MergePanel::updatePreview);

    connect(m_showFilenameCheckbox, &QCheckBox::stateChanged, this, &MergePanel::updatePreview);

    connect(m_btnMerge, &QPushButton::clicked, this, &MergePanel::onFinalMergeClicked);
    connect(m_btnClose, &QPushButton::clicked, this, &MergePanel::closePanel);
}

void MergePanel::onOrientationChanged(int id) {
    if (id == 0) { // Horizontal
        m_radioFitWidth->setText("Fit theo chiều cao:");
    } else { // Vertical
        m_radioFitWidth->setText("Fit theo chiều rộng:");
    }
    updatePreview();
}

void MergePanel::onFitToChanged(int id) {
    m_fitWidthSpinBox->setEnabled(id == 0);
    updatePreview();
}

void MergePanel::onBackgroundColorClicked() {
    QColor color = QColorDialog::getColor(m_backgroundColor, this, "Chọn màu nền");
    if (color.isValid()) {
        m_backgroundColor = color;
        m_bgColorButton->setStyleSheet(QString("background-color: %1; color: %2;").arg(m_backgroundColor.name()).arg(m_backgroundColor.lightness() > 127 ? "black" : "white"));
        updatePreview();
    }
}

void MergePanel::addImages() {
    QStringList filePaths = QFileDialog::getOpenFileNames(this, "Chọn ảnh để gộp", QDir::homePath(), "Image Files (*.png *.jpg *.jpeg *.bmp)");
    for (const QString& path : filePaths) {
        addImageToList(path);
    }
    updatePreview();
}

void MergePanel::onImageDropped(const QList<QUrl>& urls) {
    for (const QUrl& url : urls) {
        addImageToList(url.toLocalFile());
    }
    updatePreview();
}

void MergePanel::addImageToList(const QString& path) {
    QPixmap pixmap(path);
    if (pixmap.isNull()) return;

    QListWidgetItem* item = new QListWidgetItem();
    item->setIcon(QIcon(pixmap.scaled(m_imageList->iconSize(), Qt::KeepAspectRatio, Qt::SmoothTransformation)));
    item->setData(Qt::UserRole, path);
    item->setToolTip(QFileInfo(path).fileName());
    item->setFlags(item->flags() & ~Qt::ItemIsUserCheckable);
    m_imageList->addItem(item);
}


void MergePanel::removeSelectedImage() {
    qDeleteAll(m_imageList->selectedItems());
    updatePreview();
}

void MergePanel::clearAllImages() {
    m_imageList->clear();
    updatePreview();
}

void MergePanel::onFinalMergeClicked() {
    cv::Mat result = generateMergedImage();
    if (result.empty()) {
        QMessageBox::warning(this, "Lỗi", "Không có ảnh nào để gộp.");
        return;
    }
    emit imageMerged(result);
}

void MergePanel::updatePreview() {
    if (m_imageList->count() == 0) {
        m_previewLabel->setText("Thêm ảnh để bắt đầu gộp...");
        m_previewLabel->setPixmap(QPixmap());
        m_resultingSizeLabel->setText("N/A");
        return;
    }

    cv::Mat previewMat = generateMergedImage();
    if (previewMat.empty()) {
        m_previewLabel->setText("Lỗi khi tạo ảnh xem trước.");
        m_previewLabel->setPixmap(QPixmap());
        m_resultingSizeLabel->setText("Error");
        return;
    }

    m_resultingSizeLabel->setText(QString("%1 x %2 px").arg(previewMat.cols).arg(previewMat.rows));

    QPixmap pixmap = ImageProcessor::cvMatToQPixmap(previewMat);
    int w = m_previewArea->width() - 2;
    int h = m_previewArea->height() - 2;
    if (w > 20 && h > 20) {
        pixmap = pixmap.scaled(w, h, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    }
    m_previewLabel->setPixmap(pixmap);
}

cv::Mat MergePanel::generateMergedImage() {
    if (m_imageList->count() == 0) {
        return cv::Mat();
    }

    std::vector<cv::Mat> sourceImages;
    std::vector<QString> sourcePaths;
    for (int i = 0; i < m_imageList->count(); ++i) {
        QString path = m_imageList->item(i)->data(Qt::UserRole).toString();
        cv::Mat img = ImageProcessor::loadImageFromPath(path);
        if (!img.empty()) {
            sourceImages.push_back(img);
            sourcePaths.push_back(path);
        }
    }
    if (sourceImages.empty()) return cv::Mat();

    std::vector<cv::Mat> processedImages;
    int fitMode = m_fitGroup->checkedId();
    if (fitMode == 1) { // Original Size
        processedImages = sourceImages;
    } else if (fitMode == 2) { // First Image Size
        cv::Size firstSize = sourceImages[0].size();
        for(const auto& img : sourceImages) {
            cv::Mat temp;
            cv::resize(img, temp, firstSize, 0, 0, cv::INTER_AREA);
            processedImages.push_back(temp);
        }
    } else { // Fit Value
        int fitValue = m_fitWidthSpinBox->value();
        bool isHorizontal = m_radioHorizontal->isChecked();
        for(const auto& img : sourceImages) {
            double scale;
            if (isHorizontal) { // Fit Height
                scale = static_cast<double>(fitValue) / img.rows;
            } else { // Fit Width
                scale = static_cast<double>(fitValue) / img.cols;
            }
            cv::Mat temp;
            cv::resize(img, temp, cv::Size(), scale, scale, cv::INTER_AREA);
            processedImages.push_back(temp);
        }
    }

    int roundnessPercent = m_roundnessSpinBox->value();
    for(size_t i = 0; i < processedImages.size(); ++i) {
        if (roundnessPercent > 0) {
            int cornerRadius = static_cast<int>(std::min(processedImages[i].cols, processedImages[i].rows) * roundnessPercent / 100.0);
            ImageProcessor::applyRoundedCorners(processedImages[i], cornerRadius);
        }
        if (m_showFilenameCheckbox->isChecked()) {
            QString filename = QFileInfo(sourcePaths[i]).fileName();
            processedImages[i] = ImageProcessor::drawTextWithBackground(processedImages[i], filename);
        }
    }

    bool isHorizontal = m_radioHorizontal->isChecked();
    int spacing = m_spacingSpinBox->value();
    cv::Mat combined;
    if (isHorizontal) {
        int maxHeight = 0;
        for (const auto& img : processedImages) if (img.rows > maxHeight) maxHeight = img.rows;
        
        std::vector<cv::Mat> finalImages;
        for (const auto& img : processedImages) {
            cv::Mat temp;
            int top = (maxHeight - img.rows) / 2;
            int bottom = maxHeight - img.rows - top;
            cv::copyMakeBorder(img, temp, top, bottom, 0, 0, cv::BORDER_CONSTANT, cv::Scalar(0,0,0,0));
            finalImages.push_back(temp);
        }
        
        if (spacing > 0 && finalImages.size() > 1) {
            cv::Mat hSeparator(maxHeight, spacing, finalImages[0].type(), cv::Scalar(0,0,0,0));
            std::vector<cv::Mat> spacedImages;
            for(size_t i = 0; i < finalImages.size(); ++i) {
                spacedImages.push_back(finalImages[i]);
                if (i < finalImages.size() - 1) spacedImages.push_back(hSeparator);
            }
            cv::hconcat(spacedImages, combined);
        } else {
            cv::hconcat(finalImages, combined);
        }

    } else {
        int maxWidth = 0;
        for (const auto& img : processedImages) if (img.cols > maxWidth) maxWidth = img.cols;

        std::vector<cv::Mat> finalImages;
        for (const auto& img : processedImages) {
            cv::Mat temp;
            int left = (maxWidth - img.cols) / 2;
            int right = maxWidth - img.cols - left;
            cv::copyMakeBorder(img, temp, 0, 0, left, right, cv::BORDER_CONSTANT, cv::Scalar(0,0,0,0));
            finalImages.push_back(temp);
        }
        
        if (spacing > 0 && finalImages.size() > 1) {
            cv::Mat vSeparator(spacing, maxWidth, finalImages[0].type(), cv::Scalar(0,0,0,0));
            std::vector<cv::Mat> spacedImages;
            for(size_t i = 0; i < finalImages.size(); ++i) {
                spacedImages.push_back(finalImages[i]);
                if (i < finalImages.size() - 1) spacedImages.push_back(vSeparator);
            }
            cv::vconcat(spacedImages, combined);
        } else {
             cv::vconcat(finalImages, combined);
        }
    }

    int margin = m_marginSpinBox->value();
    cv::Mat result;
    QColor bgQColor = m_backgroundColor;
    bgQColor.setAlpha(m_opacitySlider->value());
    cv::Scalar bgColor(bgQColor.blue(), bgQColor.green(), bgQColor.red(), bgQColor.alpha());
    cv::copyMakeBorder(combined, result, margin, margin, margin, margin, cv::BORDER_CONSTANT, bgColor);

    if (bgQColor.alpha() == 255 && roundnessPercent == 0) {
        cv::cvtColor(result, result, cv::COLOR_BGRA2BGR);
    }

    return result;
}
