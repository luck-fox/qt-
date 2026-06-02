#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTcpSocket>
#include <QTcpServer>
#include <QUdpSocket>
#include <QSerialPort>
#include <QAbstractSocket>
#include <QTimer>
#include <QListWidgetItem>
#include <QList>
#include <QStringList>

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
    // Tab 切换槽函数
    void onTabChanged(int index);

    // TCP 客户端相关槽函数
    void on_tcpClientConnectClicked();
    void on_tcpClientDisconnectClicked();
    void on_tcpClientSendClicked();
    void on_tcpClientConnected();
    void on_tcpClientDisconnected();
    void on_tcpClientReadyRead();
    void on_tcpClientError(QAbstractSocket::SocketError socketError);

    // TCP 服务端相关槽函数
    void on_tcpServerStartClicked();
    void on_tcpServerStopClicked();
    void on_tcpServerSendClicked();
    void on_tcpServerNewConnection();
    void on_tcpServerClientDisconnected();
    void on_tcpServerClientReadyRead();
    void on_tcpClientListSelectionChanged();

    // UDP 相关槽函数
    void on_udpBindClicked();
    void on_udpUnbindClicked();
    void on_udpSendClicked();
    void on_udpReadyRead();

    // 串口相关槽函数
    void on_serialRefreshPorts();
    void on_serialOpenClicked();
    void on_serialCloseClicked();
    void on_serialSendClicked();
    void on_serialReadyRead();
    void on_serialError(QSerialPort::SerialPortError error);

    // 通用功能槽函数
    void on_timerTick();
    void on_clearReceive();
    void on_clearSend();
    void on_autoSendToggled(bool checked);

private:
    // 辅助函数
    QString getCurrentTimeString();
    QByteArray getSendData();
    void appendReceiveData(const QByteArray &data);
    void updateReceiveStats(int bytes);
    void refreshSerialPorts();
    QString byteArrayToHex(const QByteArray &data);
    QByteArray hexToByteArray(const QString &hex);

    Ui::MainWindow *ui;

    // TCP 客户端
    QTcpSocket *m_tcpClientSocket;
    bool m_tcpClientConnected;

    // TCP 服务端
    QTcpServer *m_tcpServer;
    QList<QTcpSocket*> m_tcpClientList;
    QTcpSocket *m_selectedClientSocket;

    // UDP
    QUdpSocket *m_udpSocket;
    bool m_udpBound;

    // 串口
    QSerialPort *m_serialPort;
    QStringList m_availablePorts;

    // 定时发送
    QTimer *m_autoSendTimer;
    int m_receiveBytesCount;
};

#endif // MAINWINDOW_H
