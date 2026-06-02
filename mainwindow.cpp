#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QMessageBox>
#include <QDateTime>
#include <QSerialPortInfo>
#include <QRegularExpression>

// ============================================================
// 构造函数：初始化所有组件和信号槽连接
// ============================================================
MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , m_tcpClientSocket(nullptr)
    , m_tcpClientConnected(false)
    , m_tcpServer(nullptr)
    , m_selectedClientSocket(nullptr)
    , m_udpSocket(nullptr)
    , m_udpBound(false)
    , m_serialPort(nullptr)
    , m_autoSendTimer(nullptr)
    , m_receiveBytesCount(0)
{
    ui->setupUi(this);

    // 初始化 TCP 客户端
    m_tcpClientSocket = new QTcpSocket(this);
    connect(m_tcpClientSocket, &QTcpSocket::connected,
            this, &MainWindow::on_tcpClientConnected);
    connect(m_tcpClientSocket, &QTcpSocket::disconnected,
            this, &MainWindow::on_tcpClientDisconnected);
    connect(m_tcpClientSocket, &QTcpSocket::readyRead,
            this, &MainWindow::on_tcpClientReadyRead);
    connect(m_tcpClientSocket, &QTcpSocket::errorOccurred,
            this, &MainWindow::on_tcpClientError);

    // 初始化 TCP 服务端
    m_tcpServer = new QTcpServer(this);
    connect(m_tcpServer, &QTcpServer::newConnection,
            this, &MainWindow::on_tcpServerNewConnection);

    // 初始化 UDP
    m_udpSocket = new QUdpSocket(this);
    connect(m_udpSocket, &QUdpSocket::readyRead,
            this, &MainWindow::on_udpReadyRead);

    // 初始化串口
    m_serialPort = new QSerialPort(this);
    connect(m_serialPort, &QSerialPort::readyRead,
            this, &MainWindow::on_serialReadyRead);
    connect(m_serialPort, &QSerialPort::errorOccurred,
            this, &MainWindow::on_serialError);

    // 初始化定时发送定时器
    m_autoSendTimer = new QTimer(this);
    connect(m_autoSendTimer, &QTimer::timeout,
            this, &MainWindow::on_timerTick);

    // 连接 UI 信号槽
    connect(ui->tabWidget, &QTabWidget::currentChanged,
            this, &MainWindow::onTabChanged);

    // TCP 客户端按钮
    connect(ui->pushButton_tcpConnect, &QPushButton::clicked,
            this, &MainWindow::on_tcpClientConnectClicked);
    connect(ui->pushButton_tcpDisconnect, &QPushButton::clicked,
            this, &MainWindow::on_tcpClientDisconnectClicked);
    connect(ui->pushButton_send, &QPushButton::clicked,
            this, &MainWindow::on_tcpClientSendClicked);

    // TCP 服务端按钮
    connect(ui->pushButton_startServer, &QPushButton::clicked,
            this, &MainWindow::on_tcpServerStartClicked);
    connect(ui->pushButton_stopServer, &QPushButton::clicked,
            this, &MainWindow::on_tcpServerStopClicked);
    connect(ui->pushButton_send, &QPushButton::clicked,
            this, &MainWindow::on_tcpServerSendClicked);
    connect(ui->listWidget_clients, &QListWidget::itemSelectionChanged,
            this, &MainWindow::on_tcpClientListSelectionChanged);

    // UDP 按钮
    connect(ui->pushButton_udpBind, &QPushButton::clicked,
            this, &MainWindow::on_udpBindClicked);
    connect(ui->pushButton_udpUnbind, &QPushButton::clicked,
            this, &MainWindow::on_udpUnbindClicked);
    connect(ui->pushButton_send, &QPushButton::clicked,
            this, &MainWindow::on_udpSendClicked);

    // 串口按钮
    connect(ui->pushButton_refreshPorts, &QPushButton::clicked,
            this, &MainWindow::on_serialRefreshPorts);
    connect(ui->pushButton_serialOpen, &QPushButton::clicked,
            this, &MainWindow::on_serialOpenClicked);
    connect(ui->pushButton_serialClose, &QPushButton::clicked,
            this, &MainWindow::on_serialCloseClicked);
    connect(ui->pushButton_send, &QPushButton::clicked,
            this, &MainWindow::on_serialSendClicked);

    // 通用功能
    connect(ui->pushButton_clearReceive, &QPushButton::clicked,
            this, &MainWindow::on_clearReceive);
    connect(ui->pushButton_clearSend, &QPushButton::clicked,
            this, &MainWindow::on_clearSend);
    connect(ui->checkBox_autoSend, &QCheckBox::toggled,
            this, &MainWindow::on_autoSendToggled);

    // 刷新串口列表
    refreshSerialPorts();

    // 设置状态栏信息
    ui->statusbar->showMessage("就绪");
}

// ============================================================
// 析构函数：清理资源
// ============================================================
MainWindow::~MainWindow()
{
    // 停止定时器
    if (m_autoSendTimer->isActive()) {
        m_autoSendTimer->stop();
    }

    // 关闭 TCP 客户端
    if (m_tcpClientSocket->state() != QAbstractSocket::UnconnectedState) {
        m_tcpClientSocket->disconnectFromHost();
        m_tcpClientSocket->waitForDisconnected(1000);
    }

    // 关闭 TCP 服务端
    if (m_tcpServer->isListening()) {
        m_tcpServer->close();
    }

    // 关闭所有 TCP 客户端连接
    for (QTcpSocket *client : m_tcpClientList) {
        client->disconnectFromHost();
        client->deleteLater();
    }
    m_tcpClientList.clear();

    // 关闭 UDP
    if (m_udpBound) {
        m_udpSocket->close();
    }

    // 关闭串口
    if (m_serialPort->isOpen()) {
        m_serialPort->close();
    }

    delete ui;
}

// ============================================================
// 辅助函数：获取当前时间字符串
// ============================================================
QString MainWindow::getCurrentTimeString()
{
    return QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss.zzz");
}

// ============================================================
// 辅助函数：获取发送数据（根据当前模式转换）
// ============================================================
QByteArray MainWindow::getSendData()
{
    QString text = ui->textEdit_send->toPlainText();
    int mode = ui->comboBox_sendMode->currentIndex();

    if (mode == 0) {
        // ASCII 模式：直接转换为字节
        return text.toUtf8();
    } else {
        // HEX 模式：解析十六进制字符串
        return hexToByteArray(text);
    }
}

// ============================================================
// 辅助函数：追加接收数据到显示区
// ============================================================
void MainWindow::appendReceiveData(const QByteArray &data)
{
    int mode = ui->comboBox_receiveMode->currentIndex();
    QString displayText;

    if (ui->checkBox_timestamp->isChecked()) {
        displayText = "[" + getCurrentTimeString() + "] ";
    }

    if (mode == 0) {
        // ASCII 模式
        displayText += QString::fromUtf8(data);
    } else {
        // HEX 模式
        displayText += byteArrayToHex(data);
    }

    // 添加换行
    displayText += "\n";

    ui->textEdit_receive->append(displayText);

    // 更新统计
    updateReceiveStats(data.size());
}

// ============================================================
// 辅助函数：更新接收字节统计
// ============================================================
void MainWindow::updateReceiveStats(int bytes)
{
    m_receiveBytesCount += bytes;
    ui->label_receiveStats->setText(QString("接收: %1 字节").arg(m_receiveBytesCount));
}

// ============================================================
// 辅助函数：刷新串口列表
// ============================================================
void MainWindow::refreshSerialPorts()
{
    ui->comboBox_serialPort->clear();
    m_availablePorts.clear();

    const auto ports = QSerialPortInfo::availablePorts();
    for (const QSerialPortInfo &info : ports) {
        QString portName = info.portName();
        ui->comboBox_serialPort->addItem(portName);
        m_availablePorts.append(portName);
    }

    if (m_availablePorts.isEmpty()) {
        ui->comboBox_serialPort->addItem("无可用串口");
    }
}

// ============================================================
// 辅助函数：字节数组转十六进制字符串
// ============================================================
QString MainWindow::byteArrayToHex(const QByteArray &data)
{
    QString hexStr;
    for (int i = 0; i < data.size(); ++i) {
        hexStr += QString("%1 ").arg(static_cast<unsigned char>(data[i]), 2, 16, QChar('0'));
    }
    return hexStr.trimmed();
}

// ============================================================
// 辅助函数：十六进制字符串转字节数组
// ============================================================
QByteArray MainWindow::hexToByteArray(const QString &hex)
{
    QByteArray ba;
    // 移除所有空格和分隔符
    QString cleanHex = hex;
    cleanHex.remove(QRegularExpression("[\\s,;:-]"));

    // 确保长度为偶数
    if (cleanHex.length() % 2 != 0) {
        cleanHex.prepend('0');
    }

    for (int i = 0; i < cleanHex.length(); i += 2) {
        QString byteStr = cleanHex.mid(i, 2);
        bool ok;
        unsigned char byte = byteStr.toUInt(&ok, 16);
        if (ok) {
            ba.append(static_cast<char>(byte));
        }
    }
    return ba;
}

// ============================================================
// Tab 切换：根据当前选中的 Tab 调整发送按钮行为
// ============================================================
void MainWindow::onTabChanged(int index)
{
    QString tabText = ui->tabWidget->tabText(index);
    ui->statusbar->showMessage("当前模块: " + tabText);
}

// ============================================================
// TCP 客户端：连接服务器
// ============================================================
void MainWindow::on_tcpClientConnectClicked()
{
    QString ip = ui->lineEdit_tcpIp->text().trimmed();
    quint16 port = ui->spinBox_tcpPort->value();

    if (ip.isEmpty()) {
        QMessageBox::warning(this, "警告", "请输入服务器IP地址");
        return;
    }

    m_tcpClientSocket->connectToHost(ip, port);
    ui->statusbar->showMessage("正在连接到 " + ip + ":" + QString::number(port) + "...");
}

// ============================================================
// TCP 客户端：断开连接
// ============================================================
void MainWindow::on_tcpClientDisconnectClicked()
{
    if (m_tcpClientSocket->state() != QAbstractSocket::UnconnectedState) {
        m_tcpClientSocket->disconnectFromHost();
    }
}

// ============================================================
// TCP 客户端：发送数据
// ============================================================
void MainWindow::on_tcpClientSendClicked()
{
    if (!m_tcpClientConnected) {
        QMessageBox::warning(this, "警告", "TCP 客户端未连接");
        return;
    }

    QByteArray data = getSendData();
    if (data.isEmpty()) {
        QMessageBox::warning(this, "警告", "发送数据为空");
        return;
    }

    qint64 bytesWritten = m_tcpClientSocket->write(data);
    if (bytesWritten > 0) {
        ui->statusbar->showMessage("已发送 " + QString::number(bytesWritten) + " 字节");
    }
}

// ============================================================
// TCP 客户端：连接成功
// ============================================================
void MainWindow::on_tcpClientConnected()
{
    m_tcpClientConnected = true;
    ui->pushButton_tcpConnect->setEnabled(false);
    ui->pushButton_tcpDisconnect->setEnabled(true);
    ui->label_tcpStatus->setText("状态: 已连接");
    ui->label_tcpStatus->setStyleSheet("color: green;");
    ui->statusbar->showMessage("TCP 客户端已连接");
}

// ============================================================
// TCP 客户端：断开连接
// ============================================================
void MainWindow::on_tcpClientDisconnected()
{
    m_tcpClientConnected = false;
    ui->pushButton_tcpConnect->setEnabled(true);
    ui->pushButton_tcpDisconnect->setEnabled(false);
    ui->label_tcpStatus->setText("状态: 未连接");
    ui->label_tcpStatus->setStyleSheet("color: red;");
    ui->statusbar->showMessage("TCP 客户端已断开");
}

// ============================================================
// TCP 客户端：接收数据
// ============================================================
void MainWindow::on_tcpClientReadyRead()
{
    QByteArray data = m_tcpClientSocket->readAll();
    appendReceiveData(data);
}

// ============================================================
// TCP 客户端：错误处理
// ============================================================
void MainWindow::on_tcpClientError(QAbstractSocket::SocketError socketError)
{
    Q_UNUSED(socketError);
    QString errorMsg = m_tcpClientSocket->errorString();
    ui->statusbar->showMessage("TCP 客户端错误: " + errorMsg);
    QMessageBox::critical(this, "错误", "TCP 客户端错误:\n" + errorMsg);
}

// ============================================================
// TCP 服务端：启动服务
// ============================================================
void MainWindow::on_tcpServerStartClicked()
{
    quint16 port = ui->spinBox_listenPort->value();

    if (!m_tcpServer->listen(QHostAddress::Any, port)) {
        QMessageBox::critical(this, "错误", "无法启动 TCP 服务端:\n" + m_tcpServer->errorString());
        return;
    }

    ui->pushButton_startServer->setEnabled(false);
    ui->pushButton_stopServer->setEnabled(true);
    ui->label_serverStatus->setText("状态: 监听中 (端口 " + QString::number(port) + ")");
    ui->label_serverStatus->setStyleSheet("color: green;");
    ui->statusbar->showMessage("TCP 服务端已启动，监听端口 " + QString::number(port));
}

// ============================================================
// TCP 服务端：停止服务
// ============================================================
void MainWindow::on_tcpServerStopClicked()
{
    // 关闭所有客户端连接
    for (QTcpSocket *client : m_tcpClientList) {
        client->disconnectFromHost();
        client->deleteLater();
    }
    m_tcpClientList.clear();
    ui->listWidget_clients->clear();
    m_selectedClientSocket = nullptr;

    m_tcpServer->close();

    ui->pushButton_startServer->setEnabled(true);
    ui->pushButton_stopServer->setEnabled(false);
    ui->label_serverStatus->setText("状态: 未启动");
    ui->label_serverStatus->setStyleSheet("color: red;");
    ui->statusbar->showMessage("TCP 服务端已停止");
}

// ============================================================
// TCP 服务端：发送数据（单发/群发）
// ============================================================
void MainWindow::on_tcpServerSendClicked()
{
    if (m_tcpClientList.isEmpty()) {
        QMessageBox::warning(this, "警告", "没有已连接的客户端");
        return;
    }

    QByteArray data = getSendData();
    if (data.isEmpty()) {
        QMessageBox::warning(this, "警告", "发送数据为空");
        return;
    }

    if (m_selectedClientSocket) {
        // 单发给选中的客户端
        qint64 bytesWritten = m_selectedClientSocket->write(data);
        if (bytesWritten > 0) {
            ui->statusbar->showMessage("已发送 " + QString::number(bytesWritten) + " 字节到选中客户端");
        }
    } else {
        // 群发给所有客户端
        int sentCount = 0;
        for (QTcpSocket *client : m_tcpClientList) {
            if (client->state() == QAbstractSocket::ConnectedState) {
                client->write(data);
                sentCount++;
            }
        }
        ui->statusbar->showMessage("已群发 " + QString::number(sentCount) + " 个客户端");
    }
}

// ============================================================
// TCP 服务端：新客户端连接
// ============================================================
void MainWindow::on_tcpServerNewConnection()
{
    while (m_tcpServer->hasPendingConnections()) {
        QTcpSocket *clientSocket = m_tcpServer->nextPendingConnection();
        m_tcpClientList.append(clientSocket);

        // 添加到列表显示
        QString clientInfo = clientSocket->peerAddress().toString() + ":" +
                           QString::number(clientSocket->peerPort());
        QListWidgetItem *item = new QListWidgetItem(clientInfo);
        item->setData(Qt::UserRole, QVariant::fromValue(clientSocket));
        ui->listWidget_clients->addItem(item);

        // 连接信号槽
        connect(clientSocket, &QTcpSocket::disconnected,
                this, &MainWindow::on_tcpServerClientDisconnected);
        connect(clientSocket, &QTcpSocket::readyRead,
                this, &MainWindow::on_tcpServerClientReadyRead);

        ui->statusbar->showMessage("新客户端连接: " + clientInfo);
    }
}

// ============================================================
// TCP 服务端：客户端断开
// ============================================================
void MainWindow::on_tcpServerClientDisconnected()
{
    QTcpSocket *clientSocket = qobject_cast<QTcpSocket*>(sender());
    if (!clientSocket) return;

    // 从列表中移除
    int index = m_tcpClientList.indexOf(clientSocket);
    if (index != -1) {
        m_tcpClientList.removeAt(index);
    }

    // 从 UI 列表中移除
    for (int i = 0; i < ui->listWidget_clients->count(); ++i) {
        QListWidgetItem *item = ui->listWidget_clients->item(i);
        QTcpSocket *socket = item->data(Qt::UserRole).value<QTcpSocket*>();
        if (socket == clientSocket) {
            delete ui->listWidget_clients->takeItem(i);
            break;
        }
    }

    // 如果断开的是选中的客户端，清空选中
    if (m_selectedClientSocket == clientSocket) {
        m_selectedClientSocket = nullptr;
    }

    clientSocket->deleteLater();
    ui->statusbar->showMessage("客户端已断开");
}

// ============================================================
// TCP 服务端：客户端数据到达
// ============================================================
void MainWindow::on_tcpServerClientReadyRead()
{
    QTcpSocket *clientSocket = qobject_cast<QTcpSocket*>(sender());
    if (!clientSocket) return;

    QString clientInfo = clientSocket->peerAddress().toString() + ":" +
                       QString::number(clientSocket->peerPort());

    QByteArray data = clientSocket->readAll();
    appendReceiveData(data);
}

// ============================================================
// TCP 服务端：客户端列表选中变化
// ============================================================
void MainWindow::on_tcpClientListSelectionChanged()
{
    QList<QListWidgetItem*> selectedItems = ui->listWidget_clients->selectedItems();
    if (!selectedItems.isEmpty()) {
        m_selectedClientSocket = selectedItems.first()->data(Qt::UserRole).value<QTcpSocket*>();
    } else {
        m_selectedClientSocket = nullptr;
    }
}

// ============================================================
// UDP：绑定端口
// ============================================================
void MainWindow::on_udpBindClicked()
{
    quint16 localPort = ui->spinBox_udpLocalPort->value();

    if (!m_udpSocket->bind(QHostAddress::Any, localPort)) {
        QMessageBox::critical(this, "错误", "无法绑定 UDP 端口:\n" + m_udpSocket->errorString());
        return;
    }

    m_udpBound = true;
    ui->pushButton_udpBind->setEnabled(false);
    ui->pushButton_udpUnbind->setEnabled(true);
    ui->label_udpStatus->setText("状态: 已绑定 (端口 " + QString::number(localPort) + ")");
    ui->label_udpStatus->setStyleSheet("color: green;");
    ui->statusbar->showMessage("UDP 已绑定端口 " + QString::number(localPort));
}

// ============================================================
// UDP：解绑端口
// ============================================================
void MainWindow::on_udpUnbindClicked()
{
    m_udpSocket->close();
    m_udpBound = false;

    ui->pushButton_udpBind->setEnabled(true);
    ui->pushButton_udpUnbind->setEnabled(false);
    ui->label_udpStatus->setText("状态: 未绑定");
    ui->label_udpStatus->setStyleSheet("color: red;");
    ui->statusbar->showMessage("UDP 已解绑");
}

// ============================================================
// UDP：发送数据
// ============================================================
void MainWindow::on_udpSendClicked()
{
    if (!m_udpBound) {
        QMessageBox::warning(this, "警告", "UDP 未绑定端口");
        return;
    }

    QByteArray data = getSendData();
    if (data.isEmpty()) {
        QMessageBox::warning(this, "警告", "发送数据为空");
        return;
    }

    bool broadcastMode = ui->checkBox_udpBroadcast->isChecked();

    if (broadcastMode) {
        // 广播模式：发送到广播地址
        quint16 remotePort = ui->spinBox_udpRemotePort->value();
        qint64 bytesWritten = m_udpSocket->writeDatagram(data, QHostAddress::Broadcast, remotePort);
        if (bytesWritten > 0) {
            ui->statusbar->showMessage("UDP 广播已发送 " + QString::number(bytesWritten) + " 字节");
        }
    } else {
        // 单播模式
        QString remoteIp = ui->lineEdit_udpRemoteIp->text().trimmed();
        quint16 remotePort = ui->spinBox_udpRemotePort->value();

        if (remoteIp.isEmpty()) {
            QMessageBox::warning(this, "警告", "请输入远端IP地址");
            return;
        }

        qint64 bytesWritten = m_udpSocket->writeDatagram(data, QHostAddress(remoteIp), remotePort);
        if (bytesWritten > 0) {
            ui->statusbar->showMessage("UDP 已发送 " + QString::number(bytesWritten) + " 字节到 " + remoteIp);
        }
    }
}

// ============================================================
// UDP：接收数据
// ============================================================
void MainWindow::on_udpReadyRead()
{
    while (m_udpSocket->hasPendingDatagrams()) {
        QByteArray datagram;
        datagram.resize(m_udpSocket->pendingDatagramSize());
        QHostAddress senderAddr;
        quint16 senderPort;

        m_udpSocket->readDatagram(datagram.data(), datagram.size(), &senderAddr, &senderPort);

        // 显示发送者信息
        QString header = "[UDP " + senderAddr.toString() + ":" + QString::number(senderPort) + "] ";
        appendReceiveData(header.toUtf8() + datagram);
    }
}

// ============================================================
// 串口：刷新端口列表
// ============================================================
void MainWindow::on_serialRefreshPorts()
{
    refreshSerialPorts();
    ui->statusbar->showMessage("串口列表已刷新");
}

// ============================================================
// 串口：打开串口
// ============================================================
void MainWindow::on_serialOpenClicked()
{
    if (ui->comboBox_serialPort->currentText() == "无可用串口") {
        QMessageBox::warning(this, "警告", "没有可用的串口");
        return;
    }

    QString portName = ui->comboBox_serialPort->currentText();
    m_serialPort->setPortName(portName);

    // 设置波特率
    int baudIndex = ui->comboBox_baudRate->currentIndex();
    QSerialPort::BaudRate baudRates[] = {
        QSerialPort::Baud1200, QSerialPort::Baud2400, QSerialPort::Baud4800,
        QSerialPort::Baud9600, QSerialPort::Baud19200, QSerialPort::Baud38400,
        QSerialPort::Baud57600, QSerialPort::Baud115200
    };
    m_serialPort->setBaudRate(baudRates[baudIndex]);

    // 设置数据位
    int dataBitsIndex = ui->comboBox_dataBits->currentIndex();
    QSerialPort::DataBits dataBits[] = {
        QSerialPort::Data5, QSerialPort::Data6, QSerialPort::Data7, QSerialPort::Data8
    };
    m_serialPort->setDataBits(dataBits[dataBitsIndex]);

    // 设置校验位
    int parityIndex = ui->comboBox_parity->currentIndex();
    QSerialPort::Parity parities[] = {
        QSerialPort::NoParity, QSerialPort::OddParity, QSerialPort::EvenParity
    };
    m_serialPort->setParity(parities[parityIndex]);

    // 设置停止位
    int stopBitsIndex = ui->comboBox_stopBits->currentIndex();
    QSerialPort::StopBits stopBits[] = {
        QSerialPort::OneStop, QSerialPort::TwoStop
    };
    m_serialPort->setStopBits(stopBits[stopBitsIndex]);

    // 打开串口
    if (!m_serialPort->open(QIODevice::ReadWrite)) {
        QMessageBox::critical(this, "错误", "无法打开串口:\n" + m_serialPort->errorString());
        return;
    }

    ui->pushButton_serialOpen->setEnabled(false);
    ui->pushButton_serialClose->setEnabled(true);
    ui->label_serialStatus->setText("状态: 已打开 (" + portName + ")");
    ui->label_serialStatus->setStyleSheet("color: green;");
    ui->statusbar->showMessage("串口 " + portName + " 已打开");
}

// ============================================================
// 串口：关闭串口
// ============================================================
void MainWindow::on_serialCloseClicked()
{
    m_serialPort->close();

    ui->pushButton_serialOpen->setEnabled(true);
    ui->pushButton_serialClose->setEnabled(false);
    ui->label_serialStatus->setText("状态: 未打开");
    ui->label_serialStatus->setStyleSheet("color: red;");
    ui->statusbar->showMessage("串口已关闭");
}

// ============================================================
// 串口：发送数据
// ============================================================
void MainWindow::on_serialSendClicked()
{
    if (!m_serialPort->isOpen()) {
        QMessageBox::warning(this, "警告", "串口未打开");
        return;
    }

    QByteArray data = getSendData();
    if (data.isEmpty()) {
        QMessageBox::warning(this, "警告", "发送数据为空");
        return;
    }

    qint64 bytesWritten = m_serialPort->write(data);
    if (bytesWritten > 0) {
        ui->statusbar->showMessage("串口已发送 " + QString::number(bytesWritten) + " 字节");
    }
}

// ============================================================
// 串口：接收数据
// ============================================================
void MainWindow::on_serialReadyRead()
{
    QByteArray data = m_serialPort->readAll();
    appendReceiveData(data);
}

// ============================================================
// 串口：错误处理
// ============================================================
void MainWindow::on_serialError(QSerialPort::SerialPortError error)
{
    if (error != QSerialPort::NoError) {
        QString errorMsg = m_serialPort->errorString();
        ui->statusbar->showMessage("串口错误: " + errorMsg);
        QMessageBox::critical(this, "错误", "串口错误:\n" + errorMsg);
    }
}

// ============================================================
// 通用功能：清空接收区
// ============================================================
void MainWindow::on_clearReceive()
{
    ui->textEdit_receive->clear();
    m_receiveBytesCount = 0;
    ui->label_receiveStats->setText("接收: 0 字节");
    ui->statusbar->showMessage("接收区已清空");
}

// ============================================================
// 通用功能：清空发送区
// ============================================================
void MainWindow::on_clearSend()
{
    ui->textEdit_send->clear();
    ui->statusbar->showMessage("发送区已清空");
}

// ============================================================
// 通用功能：定时发送触发
// ============================================================
void MainWindow::on_timerTick()
{
    int currentTab = ui->tabWidget->currentIndex();
    QByteArray data = getSendData();

    if (data.isEmpty()) {
        return;
    }

    switch (currentTab) {
    case 0: // TCP 客户端
        if (m_tcpClientConnected) {
            m_tcpClientSocket->write(data);
        }
        break;
    case 1: // TCP 服务端
        if (!m_tcpClientList.isEmpty()) {
            if (m_selectedClientSocket) {
                m_selectedClientSocket->write(data);
            } else {
                for (QTcpSocket *client : m_tcpClientList) {
                    if (client->state() == QAbstractSocket::ConnectedState) {
                        client->write(data);
                    }
                }
            }
        }
        break;
    case 2: // UDP
        if (m_udpBound) {
            bool broadcastMode = ui->checkBox_udpBroadcast->isChecked();
            if (broadcastMode) {
                quint16 remotePort = ui->spinBox_udpRemotePort->value();
                m_udpSocket->writeDatagram(data, QHostAddress::Broadcast, remotePort);
            } else {
                QString remoteIp = ui->lineEdit_udpRemoteIp->text().trimmed();
                quint16 remotePort = ui->spinBox_udpRemotePort->value();
                m_udpSocket->writeDatagram(data, QHostAddress(remoteIp), remotePort);
            }
        }
        break;
    case 3: // 串口
        if (m_serialPort->isOpen()) {
            m_serialPort->write(data);
        }
        break;
    }
}

// ============================================================
// 通用功能：定时发送开关
// ============================================================
void MainWindow::on_autoSendToggled(bool checked)
{
    if (checked) {
        int interval = ui->spinBox_interval->value();
        m_autoSendTimer->start(interval);
        ui->statusbar->showMessage("定时发送已启用，周期: " + QString::number(interval) + " ms");
    } else {
        m_autoSendTimer->stop();
        ui->statusbar->showMessage("定时发送已停止");
    }
}
