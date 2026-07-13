# AjMqtt

[中文](#中文说明) | [English](#english)

## 中文说明

AjMqtt 是一款使用 Qt Widgets 和 Qt MQTT 模块开发的桌面 MQTT 客户端。它提供图形化操作界面，可用于管理 Broker 连接、发布和订阅主题、查看收发消息，以及按规则过滤消息日志。

![AjMqtt icon](assets/AjMqtt-icon.png)

### 主要功能

- 创建、编辑、保存和复用 MQTT Broker 连接配置
- 通过后台 MQTT 工作线程连接和断开服务器
- 按指定主题、QoS 等参数发布消息
- 订阅和取消订阅 MQTT 主题
- 查看接收和发布的消息日志
- 使用可配置的过滤规则筛选消息
- 使用 `QSettings` 保存应用设置和最近连接记录
- 支持内置日间与夜间主题
- 包含过滤器、配置存储、MQTT 适配器和界面组件测试

### 环境要求

- 支持 C++17 的编译器
- Qt 5，并安装以下模块：
  - Qt Core
  - Qt Widgets
  - Qt MQTT
  - Qt Test（仅测试工程需要）
- qmake

根据 Qt 的安装方式不同，Qt MQTT 可能需要单独安装。

### 编译方法

在仓库根目录执行：

```sh
qmake AjMqtt.pro
make
```

Windows + MinGW 环境可使用对应 Qt 套件中的工具：

```powershell
qmake AjMqtt.pro -spec win32-g++
mingw32-make -j4
```

生成的可执行程序会根据 Debug 或 Release 配置输出到 `bin/` 下的对应目录。也可以直接在 Qt Creator 中打开 `AjMqtt.pro`，选择兼容的 Qt 构建套件后编译。

### 运行测试

测试代码使用独立的 qmake 工程：

```powershell
cd tests
qmake tests.pro -spec win32-g++
mingw32-make -j4
```

编译完成后，从配置的输出目录运行测试程序。

### 项目结构

```text
AjMqtt/
|-- assets/                 应用图标
|-- src/
|   |-- config/             配置持久化
|   |-- domain/             连接、消息、过滤规则和 MQTT 接口
|   |-- logging/            消息存储与过滤
|   |-- services/           MQTT 会话适配器与工作线程
|   `-- ui/                 Qt 界面、表单和样式表
|-- tests/                  单元测试和界面测试
|-- AjMqtt.pro              主 qmake 工程
|-- AjMqtt.qrc              Qt 资源集合
|-- project.pri             公共 qmake 配置
`-- main.cpp                应用入口
```

### 配置与安全

连接配置、最近连接、窗口状态和主题偏好通过 `QSettings` 保存。请勿将真实的 Broker 密码、访问令牌或本地运行配置提交到源码仓库。

### 项目状态

当前项目版本为 `1.0.0.0`，仓库暂未提供打包发行版，也暂未添加开源许可证。没有许可证时，默认不代表他人可以自由复制、修改或再分发代码；如需正式开源，建议后续选择并添加合适的许可证。

### 参与贡献

欢迎提交 Issue 和 Pull Request。提交修改时，请勿加入 qmake 自动生成文件或编译输出；条件允许时，请为功能变更补充或更新测试。

## English

AjMqtt is a desktop MQTT client built with Qt Widgets and the Qt MQTT module. It provides a graphical interface for managing broker connections, publishing and subscribing to topics, inspecting messages, and filtering message logs.

### Features

- Create, edit, save, and reuse MQTT broker connection profiles
- Connect and disconnect through a background MQTT worker
- Publish messages with configurable topics and QoS options
- Subscribe to and unsubscribe from MQTT topics
- View received and published messages in a message log
- Filter messages using configurable filtering rules
- Persist application settings and recent connections with `QSettings`
- Switch between the bundled day and night visual themes
- Run unit tests for the filtering, profile storage, MQTT adapter, and UI components

### Requirements

- A C++17-compatible compiler
- Qt 5 with the following modules:
  - Qt Core
  - Qt Widgets
  - Qt MQTT
  - Qt Test (for the test project)
- qmake

Qt MQTT may need to be installed separately from the base Qt package, depending on how Qt was installed.

### Build

Open a terminal in the repository root and run:

```sh
qmake AjMqtt.pro
make
```

On Windows with MinGW, use the matching Qt and MinGW tools:

```powershell
qmake AjMqtt.pro -spec win32-g++
mingw32-make -j4
```

The executable is written below `bin/` according to the selected debug or release configuration.

You can also open `AjMqtt.pro` directly in Qt Creator, select a compatible Qt kit, and build the project there.

### Tests

The test suite is a separate qmake project:

```powershell
cd tests
qmake tests.pro -spec win32-g++
mingw32-make -j4
```

Run the generated test executable from the configured output directory.

### Project structure

```text
AjMqtt/
|-- assets/                 Application icons
|-- src/
|   |-- config/             Persistent configuration storage
|   |-- domain/             Profiles, messages, filters, and MQTT interfaces
|   |-- logging/            Message storage and filtering
|   |-- services/           MQTT session adapter and worker
|   `-- ui/                 Qt Widgets, forms, and style sheets
|-- tests/                  Unit and UI tests
|-- AjMqtt.pro              Main qmake project
|-- AjMqtt.qrc              Qt resource collection
|-- project.pri             Shared qmake configuration
`-- main.cpp                Application entry point
```

### Configuration

Connection profiles, recent connections, window state, and theme preferences are stored through `QSettings`. Avoid committing exported broker credentials or local runtime configuration to source control.

### Status

AjMqtt is currently at an early `1.0.0.0` project version. The repository does not yet include packaged releases or an open-source license.

### Contributing

Issues and pull requests are welcome. When submitting a change, keep generated qmake files and build output out of the repository and add or update tests when practical.
