# libavm-emon

[![pipeline status](https://git.avmenergo.ru/avm-energo/libavm-emon/badges/master/pipeline.svg)](https://git.avmenergo.ru/avm-energo/libavm-emon/-/pipelines)
[![latest release](https://git.avmenergo.ru/avm-energo/libavm-emon/-/badges/release.svg)](https://git.avmenergo.ru/avm-energo/libavm-emon/-/releases)

English version: [README.md](README.md)

Программа разработана ООО «АВМ-Энерго» с помощью Claude.

**libavm-emon** — библиотека протокола измерителя показателей качества электроэнергии ЭМ‑3.1КМ
(«EMon») для проектов АВМ-Энерго. Общается с устройством по RS-232 или USB (через собственный
USB-порт устройства) и реализует `GetDeviceInfo`, `SetLimits`, `GetSupportedLimits` и
`GetAnalogInputs` (а также исторический API из `Calibration.h` для обратной совместимости).

Параллельная реализация на Python (`py/`) использовалась для обратной разработки и проверки
протокола на реальном оборудовании до переноса в C++. Полная история исследования —
в `md/mindflow.md`, план работ — в `md/plan.md`, описание формата кадров — в `md/pseudocode.md`.

# Требования

- Инструменты:
  - CMake 3.25+ и Ninja (для сборки пресетами)
  - Clang (пресеты Linux и кросс-сборки) или MSVC 2019 16.10+ (нативная сборка Windows)
  - Для кросс-сборок MinGW: `x86_64-w64-mingw32-gcc`, `g++` и `windres` (пакеты MinGW Fedora;
    окружение Qt 6 для кросс-компиляции с хостовыми инструментами в `/usr`, как в образе
    CI `fedora-mingw-qt6`)
  - Для хуков разработчика: `pre-commit`, `clang-format`, `cmake-format` и `cmake-lint`
    (две последние программы входят в пакет `cmakelang`)
- Зависимости:
  - Qt 6 (Core + SerialPort) — https://www.qt.io/
  - Пакеты разработки, нужные потребителю библиотеки: `qt6-base-dev` и `qt6-serialport-dev`
    (DEB) или `qt6-qtbase-devel` и `qt6-qtserialport-devel` (RPM).

# Сборка и установка

Сборка пресетами из корня репозитория:

```bash
# Проверка сборки Linux amd64 (configure + build, Ninja + Clang)
cmake --workflow --preset test

# Workflow упаковки (сборка + пакеты в build/<preset>/packages/)
cmake --workflow --preset amd64-deb
cmake --workflow --preset amd64-fc43
# Также доступны arm64-deb и armhf-deb (нужны sysroot с Qt 6 для целевой архитектуры)

# Список всех пресетов
cmake --list-presets=all
```

Для получения пакетов с правильным суффиксом дистрибутива собирайте их в окружении целевого
дистрибутива (`deb13` на Debian Trixie и `fc43` на Fedora 43).
Генераторам пакетов также нужны `dpkg-dev`/`file`/`gzip` для DEB и `rpmbuild` для RPM.

Обычная сборка CMake (удобна для нативного MSVC в Windows или конкретного набора Qt):

```bash
cmake -B build/local -S . -G Ninja -DBUILD_SHARED_LIBS=ON -DCMAKE_PREFIX_PATH=/путь/к/qt
cmake --build build/local
cmake --install build/local --prefix /tmp/emon-install
```

Параметры:
- `BUILD_SHARED_LIBS` (`ON`/`OFF`): собирает `libavm-emon` как динамическую или статическую
  библиотеку. При самостоятельной сборке с `BUILD_SHARED_LIBS=ON` дополнительно собирается
  статическая цель `libavm-emon-static` из тех же исходников и устанавливается вместе с
  динамической (в MSVC её архив называется `libavm-emon-static.lib` и не конфликтует с
  библиотекой импорта DLL).
- `CMAKE_PREFIX_PATH`: путь к установке Qt, если Qt не находится автоматически.
- `CMAKE_INSTALL_LIBDIR`: каталог установки библиотек; пресеты задают его для каждой платформы
  (`lib/x86_64-linux-gnu`, `lib/aarch64-linux-gnu`, `lib/arm-linux-gnueabihf`, `lib64`).
- `PROJECT_INSTALL_CMAKEDIR`: каталог установки CMake-файлов пакета (по умолчанию
  `${CMAKE_INSTALL_LIBDIR}/cmake/libavm-emon`).
- `AVM_PROJECT_VERSION` (переменная окружения): переопределяет версию пакета в самостоятельной
  сборке верхнего уровня (CI задаёт её для тегов `dev-*`/`beta-*`/`release-*`). Вложенная
  библиотека в `add_subdirectory`/`FetchContent` сохраняет собственную версию `2.1.0` из
  `AVM_EMON_VERSION` в `CMakeLists.txt`.

`tests/` (ручные программы проверки на оборудовании и офлайн-тест транспорта Windows) и
`examples/` собираются только когда этот репозиторий является проектом верхнего уровня.
Ничего из `tests/` и `examples/` не устанавливается и не упаковывается.

# Подключение библиотеки

Установленный пакет (цель `libavm-emon::libavm-emon`, а также `libavm-emon::libavm-emon-static`,
если пакет собран из shared-конфигурации):

```cmake
find_package(libavm-emon CONFIG REQUIRED)
target_link_libraries(my_app PRIVATE libavm-emon::libavm-emon)
```

Через `add_subdirectory()` / `FetchContent` (имя цели — `libavm-emon` или `libavm-emon-static`;
прежний алиас `avm-energo::libavm-emon` больше не создаётся):

```cmake
add_subdirectory(libavm-emon)
target_link_libraries(my_app PRIVATE libavm-emon)
```

И экспортируемые, и исходные цели передают `Qt6::Core` и `Qt6::SerialPort` как публичные
зависимости линковки; `libavm-emonConfig.cmake` вызывает `find_dependency` для них автоматически.

# Использование

```cpp
#include <libavm-emon/Device.h>

// LinkType выбирает параметры последовательного порта, подтверждённые на оборудовании:
// RS-232: 115200 8N1; USB: 3 000 000 бод 8N2.
avm_emon::Device device("COM1", avm_emon::LinkType::Rs232);
device.connectDevice();

avm_emon::DeviceInfo info = device.getDeviceInfo();
avm_emon::AppliedLimits limits = device.setLimits(/* currentLimitType */ 0,
                                                   /* currentLimitIndex */ 3,
                                                   /* voltageLimitIndex */ 0);
avm_emon::AnalogInputs values = device.getAnalogInputs();

device.disconnectDevice();
```

При ошибке вызовы бросают `avm_emon::ProtocolError` или `avm_emon::DeviceError` (оба наследуют
`avm_emon::Exception`); CRC кадра проверяется до возврата результата. Полные рабочие программы —
в каталоге `examples/`.

## USB в Windows (FTDI D2XX)

В Windows для USB используется системный драйвер FTDI D2XX (`ftd2xx.dll` загружается во время
работы, линковка на этапе сборки не требуется) с входным USB-запросом 8192 байта. Выберите
COM-порт адаптера ЭМ как обычно: адаптер FTDI должен иметь уникальный серийный номер и
назначенный COM-порт. Закройте другие программы опроса. Библиотека проверяет соответствие
открытого дескриптора выбранному COM-порту и сообщает об ошибке, если D2XX недоступен.
Для RS-232 и в Linux используется `QSerialPort`.

При неполном ответе USB в Windows для режимов 3 и 15 выполняется не более одного повторного
запроса. Запись диапазонов (режим 2) автоматически не повторяется — не добавляйте свой цикл
повторов в вызывающем коде. Параметр `timeoutMs` конструктора действует на каждое чтение.

Для ручной проверки на оборудовании запустите `usb_read_test PORT METER_SERIAL` с собранной
DLL в `PATH` (дважды проверяет идентификацию и поддерживаемые диапазоны через переподключение,
затем читает 100 измерений). `usb_transport_test` проверяет кадры и поведение повторов без
оборудования в Windows. Программа `manual_test` в `tests/` поддерживает подкоманды `info`,
`analog`, `limits`, `supported` и `dump`.

# Поддерживаемые типы соединения

|              | RS-232  | USB           |
|--------------|---------|---------------|
| Скорость     | 115200  | 3 000 000     |
| Формат       | 8N1     | 8N2           |
| `LinkType`   | `Rs232` | `Usb`         |

Оба варианта подтверждены на реальном оборудовании (см. `md/mindflow.md`, «Step 3.1» и «Step 5»).
