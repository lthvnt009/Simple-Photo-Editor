#include "ImageProcessor.h"
#include <QFile>
#include <QByteArray>
#include <vector>

ImageProcessor::ImageProcessor() {}

cv::Mat ImageProcessor::loadImageFromPath(const QString &imagePath) {
    QFile file(imagePath);
    if (!file.open(QIODevice::ReadOnly)) {
        return cv::Mat();
    }
    QByteArray byteArray = file.readAll();
    file.close();
    std::vector<char> data(byteArray.data(), byteArray.data() + byteArray.size());
    return cv::imdecode(cv::Mat(data), cv::IMREAD_COLOR);
}

QImage ImageProcessor::cvMatToQImage(const cv::Mat &inMat) {
    switch (inMat.type()) {
        case CV_8UC4: {
            QImage image(inMat.data, inMat.cols, inMat.rows, static_cast<int>(inMat.step), QImage::Format_ARGB32);
            return image;
        }
        case CV_8UC3: {
            QImage image(inMat.data, inMat.cols, inMat.rows, static_cast<int>(inMat.step), QImage::Format_RGB888);
            return image.rgbSwapped();
        }
        case CV_8UC1: {
            QImage image(inMat.data, inMat.cols, inMat.rows, static_cast<int>(inMat.step), QImage::Format_Grayscale8);
            return image;
        }
        default: break;
    }
    return QImage();
}

QPixmap ImageProcessor::cvMatToQPixmap(const cv::Mat &inMat) {
    return QPixmap::fromImage(cvMatToQImage(inMat));
}

cv::Mat ImageProcessor::qImageToCvMat(const QImage &inImage) {
    cv::Mat mat;
    switch (inImage.format()) {
        case QImage::Format_ARGB32:
        case QImage::Format_ARGB32_Premultiplied:
            mat = cv::Mat(inImage.height(), inImage.width(), CV_8UC4, const_cast<uchar*>(inImage.bits()), inImage.bytesPerLine());
            break;
        case QImage::Format_RGB888:
            mat = cv::Mat(inImage.height(), inImage.width(), CV_8UC3, const_cast<uchar*>(inImage.bits()), inImage.bytesPerLine());
            cv::cvtColor(mat, mat, cv::COLOR_RGB2BGR);
            break;
        case QImage::Format_Grayscale8:
            mat = cv::Mat(inImage.height(), inImage.width(), CV_8UC1, const_cast<uchar*>(inImage.bits()), inImage.bytesPerLine());
            break;
        default:
            QImage temp = inImage.convertToFormat(QImage::Format_RGB888);
            mat = cv::Mat(temp.height(), temp.width(), CV_8UC3, const_cast<uchar*>(temp.bits()), temp.bytesPerLine());
            cv::cvtColor(mat, mat, cv::COLOR_RGB2BGR);
            break;
    }
    return mat.clone();
}


cv::Mat ImageProcessor::resize(const cv::Mat &source, int width, int height, bool keepAspectRatio) {
    cv::Mat resized_image;
    if (keepAspectRatio) {
        double r = std::min(static_cast<double>(width) / source.cols, static_cast<double>(height) / source.rows);
        int new_width = static_cast<int>(source.cols * r);
        int new_height = static_cast<int>(source.rows * r);
        cv::resize(source, resized_image, cv::Size(new_width, new_height), 0, 0, cv::INTER_AREA);
    } else {
        cv::resize(source, resized_image, cv::Size(width, height), 0, 0, cv::INTER_AREA);
    }
    return resized_image;
}

cv::Mat ImageProcessor::resize(const cv::Mat &source, double percentage) {
    if (percentage <= 0) return source.clone();
    int new_width = static_cast<int>(source.cols * percentage / 100.0);
    int new_height = static_cast<int>(source.rows * percentage / 100.0);
    return resize(source, new_width, new_height, false);
}

// SỬA LỖI: Đổi thứ tự tham số để khớp với file .h
cv::Mat ImageProcessor::crop(const cv::Mat &source, const cv::Rect &roi) {
    cv::Rect valid_roi = roi & cv::Rect(0, 0, source.cols, source.rows);
    if (valid_roi.width > 0 && valid_roi.height > 0) {
        return source(valid_roi);
    }
    return cv::Mat();
}

cv::Mat ImageProcessor::rotate(const cv::Mat &source, double angle) {
    cv::Mat rotated_image;
    if (angle == 90) {
        cv::rotate(source, rotated_image, cv::ROTATE_90_CLOCKWISE);
    } else if (angle == 180) {
        cv::rotate(source, rotated_image, cv::ROTATE_180);
    } else if (angle == 270) {
        cv::rotate(source, rotated_image, cv::ROTATE_90_COUNTERCLOCKWISE);
    } else {
        return source.clone();
    }
    return rotated_image;
}

cv::Mat ImageProcessor::rotateArbitrary(const cv::Mat &source, double angle) {
    if (source.empty()) return cv::Mat();

    cv::Point2f center(static_cast<float>(source.cols) / 2.f, static_cast<float>(source.rows) / 2.f);
    cv::Mat rot = cv::getRotationMatrix2D(center, angle, 1.0);
    
    cv::Rect2f bbox = cv::RotatedRect(cv::Point2f(), source.size(), static_cast<float>(angle)).boundingRect2f();
    
    rot.at<double>(0, 2) += bbox.width / 2.0 - center.x;
    rot.at<double>(1, 2) += bbox.height / 2.0 - center.y;

    cv::Mat dst;
    cv::warpAffine(source, dst, rot, bbox.size());
    return dst;
}


cv::Mat ImageProcessor::flip(const cv::Mat &source, int flipCode) {
    cv::Mat flipped_image;
    cv::flip(source, flipped_image, flipCode);
    return flipped_image;
}
