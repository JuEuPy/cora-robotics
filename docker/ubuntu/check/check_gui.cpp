#include <QApplication>
#include <QLabel>
#include <opencv2/core.hpp>

int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    const cv::Mat pixels(2, 2, CV_8UC1, cv::Scalar(1));
    const QLabel label(QString::number(cv::countNonZero(pixels)));
    return label.text() == QStringLiteral("4") ? 0 : 1;
}
