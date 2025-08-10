#include "ImageProcessor.h"
#include <QFile>
#include <QByteArray>
#include <vector>
#include <QPainter>
#include <QFont>

ImageProcessor::ImageProcessor() {}

cv::Mat ImageProcessor::loadImageFromPath(const QString &imagePath) {
    QFile file(imagePath);
    if (!file.open(QIODevice::ReadOnly)) {
        return cv::Mat();
    }
    QByteArray byteArray = file.readAll();
    file.close();
    std::vector<char> data(byteArray.data(), byteArray.data() + byteArray.size());
    cv::Mat img = cv::imdecode(cv::Mat(data), cv::IMREAD_UNCHANGED); // Đọc cả kênh alpha

    // Nếu ảnh không có kênh alpha, thêm vào để xử lý đồng nhất
    if (img.channels() == 3) {
        cv::cvtColor(img, img, cv::COLOR_BGR2BGRA);
    }
    return img;
}

QImage ImageProcessor::cvMatToQImage(const cv::Mat &inMat) {
    switch (inMat.type()) {
        case CV_8UC4: {
            QImage image(inMat.data, inMat.cols, inMat.rows, static_cast<int>(inMat.step), QImage::Format_ARGB32);
            return image.copy();
        }
        case CV_8UC3: {
            QImage image(inMat.data, inMat.cols, inMat.rows, static_cast<int>(inMat.step), QImage::Format_RGB888);
            return image.rgbSwapped();
        }
        case CV_8UC1: {
            QImage image(inMat.data, inMat.cols, inMat.rows, static_cast<int>(inMat.step), QImage::Format_Grayscale8);
            return image.copy();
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
    QImage::Format format = inImage.format();
    if (format == QImage::Format_ARGB32 || format == QImage::Format_ARGB32_Premultiplied) {
        mat = cv::Mat(inImage.height(), inImage.width(), CV_8UC4, const_cast<uchar*>(inImage.bits()), inImage.bytesPerLine()).clone();
    } else if (format == QImage::Format_RGB888) {
        mat = cv::Mat(inImage.height(), inImage.width(), CV_8UC3, const_cast<uchar*>(inImage.bits()), inImage.bytesPerLine());
        cv::cvtColor(mat, mat, cv::COLOR_RGB2BGR);
        mat = mat.clone();
    } else {
        QImage temp = inImage.convertToFormat(QImage::Format_ARGB32);
        mat = cv::Mat(temp.height(), temp.width(), CV_8UC4, const_cast<uchar*>(temp.bits()), temp.bytesPerLine()).clone();
    }
    return mat;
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
    cv::warpAffine(source, dst, rot, bbox.size(), cv::INTER_LINEAR, cv::BORDER_CONSTANT, cv::Scalar(0,0,0,0));
    return dst;
}


cv::Mat ImageProcessor::flip(const cv::Mat &source, int flipCode) {
    cv::Mat flipped_image;
    cv::flip(source, flipped_image, flipCode);
    return flipped_image;
}

void ImageProcessor::applyRoundedCorners(cv::Mat &image, int cornerRadius) {
    if (cornerRadius <= 0 || image.empty()) return;
    
    if (image.channels() == 3) {
        cv::cvtColor(image, image, cv::COLOR_BGR2BGRA);
    }

    int h = image.rows;
    int w = image.cols;

    cv::Mat mask = cv::Mat::zeros(image.size(), CV_8UC1);
    
    cv::circle(mask, cv::Point(cornerRadius, cornerRadius), cornerRadius, cv::Scalar(255), -1);
    cv::circle(mask, cv::Point(w - cornerRadius, cornerRadius), cornerRadius, cv::Scalar(255), -1);
    cv::circle(mask, cv::Point(cornerRadius, h - cornerRadius), cornerRadius, cv::Scalar(255), -1);
    cv::circle(mask, cv::Point(w - cornerRadius, h - cornerRadius), cornerRadius, cv::Scalar(255), -1);
    
    cv::rectangle(mask, cv::Point(cornerRadius, 0), cv::Point(w - cornerRadius, h), cv::Scalar(255), -1);
    cv::rectangle(mask, cv::Point(0, cornerRadius), cv::Point(w, h - cornerRadius), cv::Scalar(255), -1);

    std::vector<cv::Mat> channels;
    cv::split(image, channels);
    cv::bitwise_and(channels[3], mask, channels[3]);
    cv::merge(channels, image);
}

// SỬA LỖI: Dùng QPainter để vẽ text hỗ trợ Unicode
cv::Mat ImageProcessor::drawTextWithBackground(const cv::Mat &image, const QString& text) {
    if (image.empty() || text.isEmpty()) return image.clone();

    // Chuyển cv::Mat sang QImage để vẽ
    QImage qImage = cvMatToQImage(image);
    if(qImage.format() != QImage::Format_ARGB32) {
        qImage = qImage.convertToFormat(QImage::Format_ARGB32);
    }
    
    QPainter painter(&qImage);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setRenderHint(QPainter::TextAntialiasing);

    // Cài đặt font
    QFont font("Arial", 12);
    font.setBold(true);
    painter.setFont(font);

    // Lấy kích thước text
    QFontMetrics fm(font);
    QRect textRect = fm.boundingRect(text);
    int padding = 5;

    // Vị trí ở góc dưới bên trái
    int x = 10;
    int y = qImage.height() - textRect.height() - 10;

    // Vẽ background cho text
    QRect bgRect(x, y - padding, textRect.width() + 2 * padding, textRect.height() + 2 * padding);
    painter.setBrush(QColor(0, 0, 0, 150)); // Màu đen, bán trong suốt
    painter.setPen(Qt::NoPen);
    painter.drawRoundedRect(bgRect, 5, 5);

    // Vẽ text
    painter.setPen(Qt::white);
    painter.drawText(x + padding, y + fm.ascent(), text);
    
    painter.end();

    // Chuyển QImage đã vẽ trở lại cv::Mat
    return qImageToCvMat(qImage);
}
