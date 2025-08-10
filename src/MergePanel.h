#ifndef MERGEPANEL_H
#define MERGEPANEL_H

#include <QWidget>
#include <QListWidget>
#include <QDropEvent>
#include <QMimeData>
#include <QDragEnterEvent>
#include <QUrl>
#include <opencv2/opencv.hpp>
#include "ImageProcessor.h"

// Forward declarations
class QVBoxLayout;
class QHBoxLayout;
class QGridLayout;
class QScrollArea;
class QLabel;
class QPushButton;
class QRadioButton;
class QSpinBox;
class QSlider;
class QCheckBox;
class QButtonGroup;
class QColorDialog;

class ThumbnailListWidget : public QListWidget {
    Q_OBJECT
public:
    explicit ThumbnailListWidget(QWidget *parent = nullptr);
protected:
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dragMoveEvent(QDragMoveEvent *event) override;
    void dropEvent(QDropEvent *event) override;
signals:
    void imagesDropped(const QList<QUrl>& urls);
};

class MergePanel : public QWidget
{
    Q_OBJECT

public:
    explicit MergePanel(QWidget *parent = nullptr);

signals:
    void imageMerged(const cv::Mat& mergedImage);
    void closePanel();

private slots:
    void addImages();
    void removeSelectedImage();
    void clearAllImages();
    void onImageDropped(const QList<QUrl>& urls);
    void updatePreview();
    void onFinalMergeClicked();
    void onFitToChanged(int id);
    void onOrientationChanged(int id);
    void onBackgroundColorClicked();

private:
    void setupUI();
    void createTopSection();
    void createOptionsSection();
    void createConnections();
    void addImageToList(const QString& path);
    cv::Mat generateMergedImage();

    QVBoxLayout *m_mainLayout;
    QVBoxLayout *m_topSectionLayout;
    QGridLayout *m_optionsLayout;

    ThumbnailListWidget *m_imageList;
    QPushButton *m_btnAdd;
    QPushButton *m_btnRemove;
    QPushButton *m_btnClear;

    QScrollArea *m_previewArea;
    QLabel *m_previewLabel;
    
    QLabel *m_resultingSizeLabel;

    QButtonGroup *m_orientationGroup;
    QRadioButton *m_radioVertical;
    QRadioButton *m_radioHorizontal;

    QButtonGroup *m_fitGroup;
    // SỬA LỖI: Trả lại tên biến cũ để khớp với file .cpp
    QRadioButton *m_radioFitWidth; 
    QSpinBox *m_fitWidthSpinBox;
    QRadioButton *m_radioOriginalSize;
    QRadioButton *m_radioFirstImageSize;

    QLabel *m_marginLabel;
    QSlider *m_marginSlider;
    QSpinBox *m_marginSpinBox;

    QLabel *m_spacingLabel;
    QSlider *m_spacingSlider;
    QSpinBox *m_spacingSpinBox;

    QLabel *m_roundnessLabel;
    QSlider *m_roundnessSlider;
    QSpinBox *m_roundnessSpinBox;

    QLabel *m_backgroundLabel;
    QPushButton *m_bgColorButton;
    QColor m_backgroundColor;

    QLabel *m_opacityLabel;
    QSlider *m_opacitySlider;
    QSpinBox *m_opacitySpinBox;

    QCheckBox *m_showFilenameCheckbox;

    QPushButton *m_btnMerge;
    QPushButton *m_btnClose;

    QList<cv::Mat> m_sourceImages;
};

#endif // MERGEPANEL_H
