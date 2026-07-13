# AjMqtt

AjMqtt is a desktop MQTT client built with Qt Widgets and the Qt MQTT module. It provides a graphical interface for managing broker connections, publishing and subscribing to topics, inspecting messages, and filtering message logs.

![AjMqtt icon](assets/AjMqtt-icon.png)

## Features

- Create, edit, save, and reuse MQTT broker connection profiles
- Connect and disconnect through a background MQTT worker
- Publish messages with configurable topics and QoS options
- Subscribe to and unsubscribe from MQTT topics
- View received and published messages in a message log
- Filter messages using configurable filtering rules
- Persist application settings and recent connections with `QSettings`
- Switch between the bundled day and night visual themes
- Run unit tests for the filtering, profile storage, MQTT adapter, and UI components

## Requirements

- A C++17-compatible compiler
- Qt 5 with the following modules:
  - Qt Core
  - Qt Widgets
  - Qt MQTT
  - Qt Test (for the test project)
- qmake

Qt MQTT may need to be installed separately from the base Qt package, depending on how Qt was installed.

## Build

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

## Tests

The test suite is a separate qmake project:

```powershell
cd tests
qmake tests.pro -spec win32-g++
mingw32-make -j4
```

Run the generated test executable from the configured output directory.

## Project structure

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

## Configuration

Connection profiles, recent connections, window state, and theme preferences are stored through `QSettings`. Avoid committing exported broker credentials or local runtime configuration to source control.

## Status

AjMqtt is currently at an early `1.0.0.0` project version. The repository does not yet include packaged releases or an open-source license.

## Contributing

Issues and pull requests are welcome. When submitting a change, keep generated qmake files and build output out of the repository and add or update tests when practical.
