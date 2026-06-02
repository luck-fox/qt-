#include "mainwindow.h"
#include <QApplication>
#include <QStyleFactory>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    // 设置应用程序属性
    QApplication::setApplicationName("多功能调试助手");
    QApplication::setApplicationVersion("1.0.0");
    QApplication::setOrganizationName("DebugTools");

    // 设置 Fusion 风格，保证跨平台一致性
    QApplication::setStyle(QStyleFactory::create("Fusion"));

    MainWindow w;
    w.show();

    return a.exec();
}
