#include "mainwindow.h"
#include "ui_mainwindow.h"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    // 初始化UI和串口
    initUI();
    initSerial();

    // 初始化自动动发送定时器
    autoSendTimer = new QTimer(this);
    connect(autoSendTimer, &QTimer::timeout, this, &MainWindow::autoSendData);

    connect(ui->refreshButton, &QPushButton::clicked, this, &MainWindow::refreshPortList);
    connect(ui->openButton, &QPushButton::clicked, this, &MainWindow::toggleSerialPort);
    connect(ui->sendButton, &QPushButton::clicked, this, &MainWindow::sendDataManually);
    connect(ui->clearRecvButton, &QPushButton::clicked, this, &MainWindow::clearReceiveArea);
    connect(ui->clearSendButton, &QPushButton::clicked, this, &MainWindow::clearSendArea);
    connect(ui->autoSendCheckBox, &QCheckBox::checkStateChanged, this, &MainWindow::on_autoSendCheckBox_checkStateChanged);

}

MainWindow::~MainWindow()
{
    // 关闭串口
    if (serial->isOpen()) {
        serial->close();
    }
    delete autoSendTimer;
    delete serial;
    delete ui;
}

void MainWindow::initUI()
{
    // 设置窗口标题
    setWindowTitle(tr("串口助手"));

    // 初始化波特率选项
    ui->baudRateBox->addItem("9600", QSerialPort::Baud9600);
    ui->baudRateBox->addItem("19200", QSerialPort::Baud19200);
    ui->baudRateBox->addItem("38400", QSerialPort::Baud38400);
    ui->baudRateBox->addItem("57600", QSerialPort::Baud57600);
    ui->baudRateBox->addItem("115200", QSerialPort::Baud115200);
    ui->baudRateBox->setCurrentIndex(4); // 默认115200

    // 初始化数据位选项
    ui->dataBitsBox->addItem("8", QSerialPort::Data8);
    ui->dataBitsBox->addItem("7", QSerialPort::Data7);
    ui->dataBitsBox->addItem("6", QSerialPort::Data6);
    ui->dataBitsBox->addItem("5", QSerialPort::Data5);
    ui->dataBitsBox->setCurrentIndex(0); // 默认8位

    // 初始化校验位选项
    ui->parityBox->addItem(tr("无"), QSerialPort::NoParity);
    ui->parityBox->addItem(tr("奇校验"), QSerialPort::OddParity);
    ui->parityBox->addItem(tr("偶校验"), QSerialPort::EvenParity);
    ui->parityBox->addItem(tr("标记校验"), QSerialPort::MarkParity);
    ui->parityBox->addItem(tr("空格校验"), QSerialPort::SpaceParity);
    ui->parityBox->setCurrentIndex(0); // 默认无校验

    // 初始化停止位选项
    ui->stopBitsBox->addItem("1", QSerialPort::OneStop);
    ui->stopBitsBox->addItem("1.5", QSerialPort::OneAndHalfStop);
    ui->stopBitsBox->addItem("2", QSerialPort::TwoStop);
    ui->stopBitsBox->setCurrentIndex(0); // 默认1位

    // 初始化流控制选项
    ui->flowControlBox->addItem(tr("无"), QSerialPort::NoFlowControl);
    ui->flowControlBox->addItem(tr("硬件"), QSerialPort::HardwareControl);
    ui->flowControlBox->addItem(tr("软件"), QSerialPort::SoftwareControl);
    ui->flowControlBox->setCurrentIndex(0); // 默认无流控制

    // 设置自动发送间隔默认值
    ui->intervalSpinBox->setValue(1000); // 1秒

    // 初始化接收区
    ui->recvTextEdit->setReadOnly(true);
}

void MainWindow::initSerial()
{
    serial = new QSerialPort(this);

    // 连接接收数据信号
    connect(serial, &QSerialPort::readyRead, this, &MainWindow::readData);

    // 连接错误信号
    connect(serial, &QSerialPort::errorOccurred,this, [this](QSerialPort::SerialPortError error) {
        if (error != QSerialPort::NoError) {
            QMessageBox::warning(this, tr("串口错误"), serial->errorString());
        }
    });

    // 初始刷新一次串口列表
    refreshPortList();
}

void MainWindow::refreshPortList()
{
    // 保存当前选择的串口名
    QString currentPortName = ui->portNameBox->currentText();

    // 清除现有列表
    ui->portNameBox->clear();

    // 获取所有可用串口
    foreach (const QSerialPortInfo &info, QSerialPortInfo::availablePorts()) {
        ui->portNameBox->addItem(info.portName() + " (" + info.description() + ")", info.portName());
    }

    // 尝试恢复之前选择的串口
    if (!currentPortName.isEmpty()) {
        for (int i = 0; i < ui->portNameBox->count(); i++) {
            if (ui->portNameBox->itemText(i).contains(currentPortName)) {
                ui->portNameBox->setCurrentIndex(i);
                break;
            }
        }
    }
}

void MainWindow::toggleSerialPort()
{
    if (serial->isOpen()) {
        // 关闭串口
        serial->close();
        updateSerialStatus(false);
        ui->openButton->setText(tr("打开串口"));
        ui->statusbar->showMessage(tr("串口已关闭"), 2000);
    } else {
        // 检查是否选择了串口
        if (ui->portNameBox->count() == 0) {
            QMessageBox::warning(this, tr("警告"), tr("请先刷新并选择串口"));
            return;
        }

        // 设置串口参数
        serial->setPortName(ui->portNameBox->currentData().toString());
        serial->setBaudRate(ui->baudRateBox->currentData().toInt());
        serial->setDataBits(static_cast<QSerialPort::DataBits>(ui->dataBitsBox->currentData().toInt()));
        serial->setParity(static_cast<QSerialPort::Parity>(ui->parityBox->currentData().toInt()));
        serial->setStopBits(static_cast<QSerialPort::StopBits>(ui->stopBitsBox->currentData().toInt()));
        serial->setFlowControl(static_cast<QSerialPort::FlowControl>(ui->flowControlBox->currentData().toInt()));

        // 尝试打开串口
        if (serial->open(QIODevice::ReadWrite)) {
            updateSerialStatus(true);
            ui->openButton->setText(tr("关闭串口"));
            ui->statusbar->showMessage(tr("串口已打开: %1").arg(serial->portName()), 2000);
        } else {
            QMessageBox::critical(this, tr("错误"), tr("无法打开串口: %1").arg(serial->errorString()));
        }
    }
}

void MainWindow::sendDataManually()
{
    if (!serial->isOpen()) {
        QMessageBox::warning(this, tr("警告"), tr("请先打开串口"));
        return;
    }

    QString sendData = ui->sendTextEdit->toPlainText();
    if (sendData.isEmpty()) {
        return;
    }

    // 处理十六进制发送
    if (ui->hexSendCheckBox->isChecked()) {
        // 移除所有空格
        sendData.remove(' ');

        // 检查是否为偶数个字符
        if (sendData.length() % 2 != 0) {
            sendData += '0';
        }

        // 转换为字节数组
        QByteArray byteArray;
        bool ok;
        for (int i = 0; i < sendData.length(); i += 2) {
            QString hex = sendData.mid(i, 2);
            char c = hex.toInt(&ok, 16) & 0xFF;
            if (ok) {
                byteArray.append(c);
            } else {
                QMessageBox::warning(this, tr("警告"), tr("无效的十六进制字符: %1").arg(hex));
                return;
            }
        }
        serial->write(byteArray);
    } else {
        // 文本发送，处理换行符
        if (ui->newLineCheckBox->isChecked()) {
            sendData += "\r\n";
        }
        serial->write(sendData.toUtf8());
    }

    // 等待数据发送完成
    if (serial->waitForBytesWritten(1000)) {
        ui->statusbar->showMessage(tr("发送成功，共 %1 字节").arg(sendData.length()), 2000);
    }
}

void MainWindow::clearReceiveArea()
{
    ui->recvTextEdit->clear();
}

void MainWindow::clearSendArea()
{
    ui->sendTextEdit->clear();
}


void MainWindow::on_autoSendCheckBox_checkStateChanged(Qt::CheckState state)
{

    if (state == Qt::Checked) {
        if (!serial->isOpen()) {
            QMessageBox::warning(this, tr("警告"), tr("请先打开串口"));
            return;
        }
        // 开始自动发送
        int interval = ui->intervalSpinBox->value();
        autoSendTimer->start(interval);
        ui->sendButton->setEnabled(false);
        ui->intervalSpinBox->setEnabled(false);
    } else {
        // 停止自动发送
        autoSendTimer->stop();
        ui->sendButton->setEnabled(true);
        ui->intervalSpinBox->setEnabled(true);
    }
}

void MainWindow::readData()
{
    if (!serial->isOpen()) {
        return;
    }

    // 读取数据
    QByteArray data = serial->readAll();
    if (data.isEmpty()) {
        return;
    }

    // 显示数据
    QString recvData;
    if (ui->hexRecvCheckBox->isChecked()) {
        // 十六进制显示
        recvData = data.toHex().toUpper();
        // 每两个字符加一个空格
        for (int i = 2; i < recvData.length(); i += 3) {
            recvData.insert(i, ' ');
        }
    } else {
        // 文本显示
        recvData = QString::fromUtf8(data);
    }

    // 添加时间戳
    if (ui->timestampCheckBox->isChecked()) {
        recvData = QString("[%1] ").arg(getCurrentTime()) + recvData;
    }

    // 显示到接收区
    ui->recvTextEdit->insertPlainText(recvData);

    // 自动滚动到底部
    ui->recvTextEdit->moveCursor(QTextCursor::End);

    // 更新状态
    ui->statusbar->showMessage(tr("接收 %1 字节").arg(data.length()), 2000);
}

void MainWindow::autoSendData()
{
    sendDataManually();
}

void MainWindow::updateSerialStatus(bool isOpen)
{
    // 更新控件状态
    ui->portNameBox->setEnabled(!isOpen);
    ui->baudRateBox->setEnabled(!isOpen);
    ui->dataBitsBox->setEnabled(!isOpen);
    ui->parityBox->setEnabled(!isOpen);
    ui->stopBitsBox->setEnabled(!isOpen);
    ui->flowControlBox->setEnabled(!isOpen);
    ui->refreshButton->setEnabled(!isOpen);
}

QString MainWindow::getCurrentTime()
{
    return QDateTime::currentDateTime().toString("HH:mm:ss.zzz");
}
