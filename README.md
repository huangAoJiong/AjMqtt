# AjMqtt

[中文](#中文说明) | [English](#english)

![AjMqtt icon](assets/AjMqtt-icon.png)

## 中文说明

AjMqtt 是一款基于 Qt Widgets 和 Qt MQTT 模块开发的桌面 MQTT 客户端。它用于管理多个 Broker 连接配置、发布消息、订阅主题、查看接收日志，并按连接、主题、关键字和时间等条件过滤消息。

### 主要功能

- 创建、编辑、复制、保存和复用 MQTT Broker 连接配置
- 为不同连接维护独立 MQTT 会话，并通过后台工作线程处理网络通信
- 左侧连接配置栏支持收起和展开，展开时恢复之前宽度
- 发布面板支持 UTF-8、JSON、HEX、Base64 等负载输入格式
- 支持单次发布和按连接独立运行的定时发布任务
- 定时发布会锁定开始时的连接、主题、负载、QoS 和 Retain 设置，避免切换连接后误发
- 支持保存常用发布模板，便于重复发送固定主题和负载
- 订阅面板支持主题订阅、取消订阅、暂停/恢复订阅、主题别名和消息计数
- 订阅消息阅读区支持 Text、JSON、HEX、Base64 显示格式切换
- 消息日志支持按连接作用域、主题过滤器、关键字和时间范围过滤
- 支持导出当前连接接收到的消息为 CSV
- 使用 `QSettings` 持久化连接配置、最近连接、窗口状态、主题偏好、发布工作区和订阅计划
- 内置普通、白天、黑夜三套界面主题
- 包含过滤器、配置存储、MQTT 适配器、发布面板、订阅面板和消息日志等测试

### 环境要求

- 支持 C++17 的编译器
- Qt 5，并安装以下模块：
  - Qt Core
  - Qt Widgets
  - Qt MQTT
  - Qt Network
  - Qt Test（仅测试工程需要）
- qmake

根据 Qt 的安装方式不同，Qt MQTT 可能需要单独安装。

### 构建

在项目根目录执行：

```sh
qmake AjMqtt.pro
make
```

Windows + MinGW 环境可使用对应 Qt 套件中的工具：

```powershell
qmake AjMqtt.pro -spec win32-g++
mingw32-make -j4
```

Debug 或 Release 可执行程序会输出到仓库上层的 `bin/` 对应目录。也可以直接在 Qt Creator 中打开 `AjMqtt.pro`，选择兼容的 Qt Kit 后编译。

### 运行测试

测试代码使用独立的 qmake 工程：

```powershell
cd tests
qmake tests.pro -spec win32-g++
mingw32-make -j4
```

运行生成的测试程序：

```powershell
.\debug\AjMqttTests.exe
```

如果需要把每个测试类输出到独立日志文件，可以设置：

```powershell
$env:AJMQTT_TEST_LOG_DIR = "$PWD\test-logs"
.\debug\AjMqttTests.exe
```

### Windows 安装包

项目提供了 Windows 打包脚本：

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\packaging\build-installer.ps1
```

脚本会构建 64 位 Release 程序，收集 Qt 和 MinGW 运行时文件，并在 `dist/` 下生成安装包或 ZIP 安装包。`dist/` 是生成输出，不建议提交到仓库。

### 项目结构

```text
AjMqtt/
|-- assets/                 应用图标
|-- packaging/              Windows 打包和安装脚本
|-- src/
|   |-- config/             连接配置和最近连接持久化
|   |-- domain/             连接、消息、过滤规则和 MQTT 接口
|   |-- logging/            消息存储和过滤
|   |-- services/           MQTT 会话适配器和工作线程
|   `-- ui/                 Qt Widgets 界面、Designer 表单和样式表
|-- tests/                  单元测试和界面组件测试
|-- AjMqtt.pro              主 qmake 工程
|-- AjMqtt.qrc              Qt 资源集合
|-- project.pri             公共 qmake 配置
`-- main.cpp                应用入口
```

### 配置与安全

连接配置、最近连接、窗口状态、主题偏好、发布工作区和订阅计划通过 `QSettings` 保存。请不要把真实 Broker 密码、访问令牌或本地运行配置提交到源码仓库。

### 项目状态

AjMqtt 当前处于早期迭代阶段，版本号为 `1.0.0.0`。仓库尚未添加开源许可证；如果需要正式开源，应后续补充合适的许可证文件。

### 参与贡献

欢迎提交 Issue 和 Pull Request。提交修改时，请不要加入 qmake 自动生成文件、编译输出、测试日志或打包产物；功能变更建议同步补充或更新测试。

## English

AjMqtt is a desktop MQTT client built with Qt Widgets and the Qt MQTT module. It helps manage multiple broker profiles, publish messages, subscribe to topics, inspect received messages, and filter logs by connection, topic, keyword, and time range.

### Features

- Create, edit, copy, save, and reuse MQTT broker connection profiles
- Maintain independent MQTT sessions for different connections
- Use a background worker thread for MQTT network operations
- Collapse and restore the left connection panel, including its previous width
- Publish payloads as UTF-8 text, JSON, HEX, or Base64
- Send one-shot messages or run timed publishing tasks independently per connection
- Lock timed publishing to the connection, topic, payload, QoS, and Retain settings selected when the timer starts
- Save reusable publish templates for frequent topics and payloads
- Subscribe, unsubscribe, pause, and resume MQTT topic filters
- Add aliases to subscriptions and track per-topic received message counts
- Display received payloads as Text, JSON, HEX, or Base64 in the subscription reader
- Filter message logs by connection scope, topic filter, keyword, and time range
- Export received messages for the current connection to CSV
- Persist profiles, recent connections, window state, theme preference, publish workspaces, and subscription plans with `QSettings`
- Switch between normal, day, and night themes
- Run tests for filtering, profile storage, MQTT adapters, publishing, subscriptions, and message logs

### Requirements

- A C++17-compatible compiler
- Qt 5 with the following modules:
  - Qt Core
  - Qt Widgets
  - Qt MQTT
  - Qt Network
  - Qt Test (for the test project)
- qmake

Qt MQTT may need to be installed separately from the base Qt package, depending on how Qt was installed.

### Build

Open a terminal in the project root and run:

```sh
qmake AjMqtt.pro
make
```

On Windows with MinGW, use the matching Qt and MinGW tools:

```powershell
qmake AjMqtt.pro -spec win32-g++
mingw32-make -j4
```

The Debug or Release executable is written to the corresponding `bin/` directory above the project directory. You can also open `AjMqtt.pro` in Qt Creator, select a compatible Qt Kit, and build from there.

### Tests

The test suite is a separate qmake project:

```powershell
cd tests
qmake tests.pro -spec win32-g++
mingw32-make -j4
```

Run the generated test executable:

```powershell
.\debug\AjMqttTests.exe
```

To write per-test-class logs, set:

```powershell
$env:AJMQTT_TEST_LOG_DIR = "$PWD\test-logs"
.\debug\AjMqttTests.exe
```

### Windows Installer Package

Run the packaging script from the project directory:

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\packaging\build-installer.ps1
```

The script builds the 64-bit Release executable, deploys the required Qt and MinGW runtime files, and writes an installer or ZIP installer below `dist/`. The `dist/` directory is generated output and should not be committed.

### Project Structure

```text
AjMqtt/
|-- assets/                 Application icons
|-- packaging/              Windows packaging and installation scripts
|-- src/
|   |-- config/             Profile and recent-connection persistence
|   |-- domain/             Profiles, messages, filters, and MQTT interfaces
|   |-- logging/            Message storage and filtering
|   |-- services/           MQTT session adapter and worker
|   `-- ui/                 Qt Widgets, Designer forms, and style sheets
|-- tests/                  Unit and UI component tests
|-- AjMqtt.pro              Main qmake project
|-- AjMqtt.qrc              Qt resource collection
|-- project.pri             Shared qmake configuration
`-- main.cpp                Application entry point
```

### Configuration And Security

Connection profiles, recent connections, window state, theme preferences, publish workspaces, and subscription plans are stored through `QSettings`. Avoid committing real broker passwords, access tokens, or local runtime configuration to source control.

### Status

AjMqtt is currently in an early iteration stage at version `1.0.0.0`. The repository does not yet include an open-source license; add an appropriate license before treating it as a formal open-source project.

### Contributing

Issues and pull requests are welcome. When submitting a change, keep qmake-generated files, build output, test logs, and packaging artifacts out of the repository. Add or update tests for functional changes when practical.
