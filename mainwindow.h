#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QSerialPort>
#include <QSerialPortInfo>
#include <QTimer>
#include <QDateTime>
#include <QMessageBox>

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    // 刷新串口列表
    void refreshPortList();

    // 打开/关闭串口
    void toggleSerialPort();

    // 发送数据
    void sendDataManually();

    // 清除接收区
    void clearReceiveArea();

    // 清除发送区
    void clearSendArea();

    // 自动发送
    void on_autoSendCheckBox_checkStateChanged(Qt::CheckState state);
    // 接收数据
    void readData();

    // 自动发送定时器触发
    void autoSendData();

private:
    Ui::MainWindow *ui;
    QSerialPort *serial;
    QTimer *autoSendTimer;

    // 初始化UI
    void initUI();

    // 初始化串口
    void initSerial();

    // 更新串口状态
    void updateSerialStatus(bool isOpen);

    // 格式化接收时间
    QString getCurrentTime();
};
#endif // MAINWINDOW_H
