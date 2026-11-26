# AjMqtt

[涓枃](#涓枃璇存槑) | [English](#english)

![AjMqtt icon](assets/AjMqtt-icon.png)

## 涓枃璇存槑

AjMqtt 鏄竴娆惧熀浜?Qt Widgets 鍜?Qt MQTT 妯″潡寮€鍙戠殑妗岄潰 MQTT 瀹㈡埛绔€傚畠鐢ㄤ簬绠＄悊澶氫釜 Broker 杩炴帴閰嶇疆銆佸彂甯冩秷鎭€佽闃呬富棰樸€佹煡鐪嬫帴鏀舵棩蹇楋紝骞舵寜杩炴帴銆佷富棰樸€佸叧閿瓧鍜屾椂闂寸瓑鏉′欢杩囨护娑堟伅銆?
### 涓昏鍔熻兘

- 鍒涘缓銆佺紪杈戙€佸鍒躲€佷繚瀛樺拰澶嶇敤 MQTT Broker 杩炴帴閰嶇疆
- 涓轰笉鍚岃繛鎺ョ淮鎶ょ嫭绔?MQTT 浼氳瘽锛屽苟閫氳繃鍚庡彴宸ヤ綔绾跨▼澶勭悊缃戠粶閫氫俊
- 宸︿晶杩炴帴閰嶇疆鏍忔敮鎸佹敹璧峰拰灞曞紑锛屽睍寮€鏃舵仮澶嶄箣鍓嶅搴?- 鍙戝竷闈㈡澘鏀寔 UTF-8銆丣SON銆丠EX銆丅ase64 绛夎礋杞借緭鍏ユ牸寮?- 鏀寔鍗曟鍙戝竷鍜屾寜杩炴帴鐙珛杩愯鐨勫畾鏃跺彂甯冧换鍔?- 瀹氭椂鍙戝竷浼氶攣瀹氬紑濮嬫椂鐨勮繛鎺ャ€佷富棰樸€佽礋杞姐€丵oS 鍜?Retain 璁剧疆锛岄伩鍏嶅垏鎹㈣繛鎺ュ悗璇彂
- 鏀寔淇濆瓨甯哥敤鍙戝竷妯℃澘锛屼究浜庨噸澶嶅彂閫佸浐瀹氫富棰樺拰璐熻浇
- 璁㈤槄闈㈡澘鏀寔涓婚璁㈤槄銆佸彇娑堣闃呫€佹殏鍋?鎭㈠璁㈤槄銆佷富棰樺埆鍚嶅拰娑堟伅璁℃暟
- 璁㈤槄娑堟伅闃呰鍖烘敮鎸?Text銆丣SON銆丠EX銆丅ase64 鏄剧ず鏍煎紡鍒囨崲
- 娑堟伅鏃ュ織鏀寔鎸夎繛鎺ヤ綔鐢ㄥ煙銆佷富棰樿繃婊ゅ櫒銆佸叧閿瓧鍜屾椂闂磋寖鍥磋繃婊?- 鏀寔瀵煎嚭褰撳墠杩炴帴鎺ユ敹鍒扮殑娑堟伅涓?CSV
- 浣跨敤 `QSettings` 鎸佷箙鍖栬繛鎺ラ厤缃€佹渶杩戣繛鎺ャ€佺獥鍙ｇ姸鎬併€佷富棰樺亸濂姐€佸彂甯冨伐浣滃尯鍜岃闃呰鍒?- 鍐呯疆鏅€氥€佺櫧澶┿€侀粦澶滀笁濂楃晫闈富棰?- 鍖呭惈杩囨护鍣ㄣ€侀厤缃瓨鍌ㄣ€丮QTT 閫傞厤鍣ㄣ€佸彂甯冮潰鏉裤€佽闃呴潰鏉垮拰娑堟伅鏃ュ織绛夋祴璇?
### 鐜瑕佹眰

- 鏀寔 C++17 鐨勭紪璇戝櫒
- Qt 5锛屽苟瀹夎浠ヤ笅妯″潡锛?  - Qt Core
  - Qt Widgets
  - Qt MQTT
  - Qt Network
  - Qt Test锛堜粎娴嬭瘯宸ョ▼闇€瑕侊級
- qmake

鏍规嵁 Qt 鐨勫畨瑁呮柟寮忎笉鍚岋紝Qt MQTT 鍙兘闇€瑕佸崟鐙畨瑁呫€?
### 鏋勫缓

鍦ㄩ」鐩牴鐩綍鎵ц锛?
```sh
qmake AjMqtt.pro
make
```

Windows + MinGW 鐜鍙娇鐢ㄥ搴?Qt 濂椾欢涓殑宸ュ叿锛?
```powershell
qmake AjMqtt.pro -spec win32-g++
mingw32-make -j4
```

Debug 鎴?Release 鍙墽琛岀▼搴忎細杈撳嚭鍒颁粨搴撲笂灞傜殑 `bin/` 瀵瑰簲鐩綍銆備篃鍙互鐩存帴鍦?Qt Creator 涓墦寮€ `AjMqtt.pro`锛岄€夋嫨鍏煎鐨?Qt Kit 鍚庣紪璇戙€?
### 杩愯娴嬭瘯

娴嬭瘯浠ｇ爜浣跨敤鐙珛鐨?qmake 宸ョ▼锛?
```powershell
cd tests
qmake tests.pro -spec win32-g++
mingw32-make -j4
```

杩愯鐢熸垚鐨勬祴璇曠▼搴忥細

```powershell
.\debug\AjMqttTests.exe
```

濡傛灉闇€瑕佹妸姣忎釜娴嬭瘯绫昏緭鍑哄埌鐙珛鏃ュ織鏂囦欢锛屽彲浠ヨ缃細

```powershell
$env:AJMQTT_TEST_LOG_DIR = "$PWD\test-logs"
.\debug\AjMqttTests.exe
```

### Windows 瀹夎鍖?
椤圭洰鎻愪緵浜?Windows 鎵撳寘鑴氭湰锛?
```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\packaging\build-installer.ps1
```

鑴氭湰浼氭瀯寤?64 浣?Release 绋嬪簭锛屾敹闆?Qt 鍜?MinGW 杩愯鏃舵枃浠讹紝骞跺湪 `dist/` 涓嬬敓鎴愬畨瑁呭寘鎴?ZIP 瀹夎鍖呫€俙dist/` 鏄敓鎴愯緭鍑猴紝涓嶅缓璁彁浜ゅ埌浠撳簱銆?
### 椤圭洰缁撴瀯

```text
AjMqtt/
|-- assets/                 搴旂敤鍥炬爣
|-- packaging/              Windows 鎵撳寘鍜屽畨瑁呰剼鏈?|-- src/
|   |-- config/             杩炴帴閰嶇疆鍜屾渶杩戣繛鎺ユ寔涔呭寲
|   |-- domain/             杩炴帴銆佹秷鎭€佽繃婊よ鍒欏拰 MQTT 鎺ュ彛
|   |-- logging/            娑堟伅瀛樺偍鍜岃繃婊?|   |-- services/           MQTT 浼氳瘽閫傞厤鍣ㄥ拰宸ヤ綔绾跨▼
|   `-- ui/                 Qt Widgets 鐣岄潰銆丏esigner 琛ㄥ崟鍜屾牱寮忚〃
|-- tests/                  鍗曞厓娴嬭瘯鍜岀晫闈㈢粍浠舵祴璇?|-- AjMqtt.pro              涓?qmake 宸ョ▼
|-- AjMqtt.qrc              Qt 璧勬簮闆嗗悎
|-- project.pri             鍏叡 qmake 閰嶇疆
`-- main.cpp                搴旂敤鍏ュ彛
```

### 閰嶇疆涓庡畨鍏?
杩炴帴閰嶇疆銆佹渶杩戣繛鎺ャ€佺獥鍙ｇ姸鎬併€佷富棰樺亸濂姐€佸彂甯冨伐浣滃尯鍜岃闃呰鍒掗€氳繃 `QSettings` 淇濆瓨銆傝涓嶈鎶婄湡瀹?Broker 瀵嗙爜銆佽闂护鐗屾垨鏈湴杩愯閰嶇疆鎻愪氦鍒版簮鐮佷粨搴撱€?
### 椤圭洰鐘舵€?
AjMqtt 褰撳墠澶勪簬鏃╂湡杩唬闃舵锛岀増鏈彿涓?`5.0.0`銆備粨搴撳皻鏈坊鍔犲紑婧愯鍙瘉锛涘鏋滈渶瑕佹寮忓紑婧愶紝搴斿悗缁ˉ鍏呭悎閫傜殑璁稿彲璇佹枃浠躲€?
### 鍙備笌璐＄尞

娆㈣繋鎻愪氦 Issue 鍜?Pull Request銆傛彁浜や慨鏀规椂锛岃涓嶈鍔犲叆 qmake 鑷姩鐢熸垚鏂囦欢銆佺紪璇戣緭鍑恒€佹祴璇曟棩蹇楁垨鎵撳寘浜х墿锛涘姛鑳藉彉鏇村缓璁悓姝ヨˉ鍏呮垨鏇存柊娴嬭瘯銆?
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
- Persist profiles, recent connections, window state, theme selection, publish workspaces, and subscription plans with `QSettings`
- Load UI themes from the runtime themes folder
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

Connection profiles, recent connections, window state, theme selections, publish workspaces, and subscription plans are stored through `QSettings`. Avoid committing real broker passwords, access tokens, or local runtime configuration to source control.

### Status

AjMqtt is currently in an early iteration stage at version `5.0.0`. The repository does not yet include an open-source license; add an appropriate license before treating it as a formal open-source project.

### Contributing

Issues and pull requests are welcome. When submitting a change, keep qmake-generated files, build output, test logs, and packaging artifacts out of the repository. Add or update tests for functional changes when practical.
