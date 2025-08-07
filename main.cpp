#include "mainwindow.h"

#include <QApplication>
#include <QIcon>
#include <QFile>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    //QString iconPath = "resources/app_icon.ico";
    //if (!QFile::exists(iconPath)) {
    //    QMessageBox::warning(nullptr, "文件缺失",
     //                        QString("图标文件不存在：%1").arg(iconPath));
   // }

    QIcon icon(":/app_icon/app_icon.ico");
    a.setWindowIcon(icon);
    // 设置应用程序样式
    a.setStyle("Fusion");

    MainWindow w;
    w.show();

    return a.exec();
}
