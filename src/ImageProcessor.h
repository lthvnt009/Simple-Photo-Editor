#ifndef IMAGEPROCESSOR_H
#define IMAGEPROCESSOR_H

#include <opencv2/opencv.hpp>
#include <QImage>
#include <QPixmap>
#include <QString>

class ImageProcessor {
public:
    ImageProcessor();

    static cv::Mat loadImageFromPath(const QString &imagePath);

    static QImage cvMatToQImage(const cv::Mat &inMat);
    static QPixmap cvMatToQPixmap(const cv::Mat &inMat);
    static cv::Mat qImageToCvMat(const QImage &inImage);

    static cv::Mat resize(const cv::Mat &source, int width, int height, bool keepAspectRatio = true);
    static cv::Mat resize(const cv::Mat &source, double percentage);
    static cv::Mat crop(const cv::Mat &source, const cv::Rect &roi);
    static cv::Mat rotate(const cv::Mat &source, double angle); // 90, 180, 270
    static cv::Mat rotateArbitrary(const cv::Mat &source, double angle); // Góc tùy ý
    static cv::Mat flip(const cv::Mat &source, int flipCode);

    // Chức năng mới
    static void applyRoundedCorners(cv::Mat &image, int cornerRadius);
    // SỬA LỖI: Thay đổi tham số để hỗ trợ Unicode
    static cv::Mat drawTextWithBackground(const cv::Mat &image, const QString& text);
};

#endif // IMAGEPROCESSOR_H
