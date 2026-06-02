# MultiDebugAssistant - 多功能网络调试助手

基于 Qt6 开发的跨平台网络调试工具，支持 TCP 客户端/服务端、UDP 通信和串口通信。

## 功能特性

### TCP 客户端
- 连接/断开 TCP 服务器
- 发送和接收数据
- 支持文本和十六进制数据显示
- 实时显示连接状态

### TCP 服务端
- 启动/停止 TCP 服务器
- 支持多客户端连接
- 选择特定客户端进行通信
- 实时显示客户端连接列表

### UDP 通信
- 绑定/解绑本地端口
- 发送单播/广播数据
- 接收 UDP 数据报

### 串口通信
- 自动检测可用串口
- 支持波特率、数据位、校验位、停止位配置
- 打开/关闭串口
- 发送和接收串口数据

### 通用功能
- 定时自动发送
- 接收数据统计
- 清空接收/发送区
- 文本/十六进制数据格式切换

## 技术栈

- **框架**: Qt 6.9.1
- **语言**: C++17
- **构建系统**: CMake / qmake
- **编译器**: MinGW 64-bit

## 依赖

- Qt6 Core
- Qt6 Gui
- Qt6 Widgets
- Qt6 Network
- Qt6 SerialPort

## 编译说明

### 环境要求

- Qt 6.9.1 或更高版本
- CMake 3.16 或更高版本
- MinGW 或 MSVC 编译器

### 编译步骤

1. 克隆仓库
```bash
git clone https://github.com/luck-fox/qt-.git
cd qt-
```

2. 使用 Qt Creator 打开 `CMakeLists.txt` 或 `MultiDebugAssistant.pro`

3. 配置构建套件（Kit）

4. 构建项目

### CMake 命令行编译

```bash
mkdir build
cd build
cmake ..
cmake --build .
```

## 使用说明

1. 运行程序后，选择对应的功能标签页
2. 根据需求配置连接参数（IP、端口、串口等）
3. 点击连接/启动按钮建立通信
4. 在发送区输入数据，点击发送
5. 接收区将显示接收到的数据

## 项目结构

```
├── CMakeLists.txt          # CMake 构建配置
├── MultiDebugAssistant.pro # qmake 构建配置
├── main.cpp                # 程序入口
├── mainwindow.h            # 主窗口头文件
├── mainwindow.cpp          # 主窗口实现
├── mainwindow.ui           # UI 界面设计
└── README.md               # 项目说明
```

## 许可证

本项目仅供学习和参考使用。

## 开发者

- **Lucky-FOX**
