<h1 align="center">Deye HMI</h1>

<p align="center"><b>7-дюймовый сенсорный экран на ESP32-S3: текущее состояние гибридного инвертора Deye<br>и ближайшее отключение света на 24-часовом циферблате.</b></p>

<p align="center">
  <a href="https://github.com/shaposhnikoff/esp32-deye-hmi/actions/workflows/ci.yml"><img src="https://github.com/shaposhnikoff/esp32-deye-hmi/actions/workflows/ci.yml/badge.svg?branch=main" alt="CI"></a>
  <a href="https://github.com/shaposhnikoff/esp32-deye-hmi/releases/latest"><img src="https://img.shields.io/github/v/release/shaposhnikoff/esp32-deye-hmi" alt="Последний релиз"></a>
  <a href="LICENSE"><img src="https://img.shields.io/github/license/shaposhnikoff/esp32-deye-hmi" alt="Лицензия: Apache-2.0"></a>
  <img src="https://img.shields.io/badge/MCU-ESP32--S3-E7352C?logo=espressif&amp;logoColor=white" alt="ESP32-S3">
  <img src="https://img.shields.io/badge/ESP--IDF-5.5.1-E7352C?logo=espressif&amp;logoColor=white" alt="ESP-IDF 5.5.1">
  <img src="https://img.shields.io/badge/LVGL-9.3.0-343839" alt="LVGL 9.3.0">
</p>

<p align="center"><a href="README.md">EN</a> | <b>RU</b> | <a href="README.ua.md">UA</a> &nbsp;·&nbsp; <a href="#быстрый-старт">Быстрый старт</a> &nbsp;·&nbsp; <a href="#настройка">Настройка</a> &nbsp;·&nbsp; <a href="docs/architecture.md">Архитектура</a> &nbsp;·&nbsp; <a href="docs/troubleshooting.md">Неполадки</a> &nbsp;·&nbsp; <a href="https://github.com/shaposhnikoff/esp32-deye-hmi/releases">Релизы</a></p>

![Живой 24-часовой Overview, снятый с платы 7B](docs/screenshots/overview-7b-live.png)

<p align="center"><sub>Снимок с работающей платы Waveshare 7B от 2026-11-22: живая телеметрия инвертора и реальный график отключений для группы 4.1.</sub></p>

Дисплей сделан для гибридного инвертора Deye SUN-6K-SG05LP1-EU-AM2-P и работает
на плате **Waveshare ESP32-S3-Touch-LCD-7B** (7 дюймов, 1024x600). Телеметрию он
получает по Wi-Fi от уже существующего Prometheus-экспортера на Raspberry Pi и сам
никогда не обращается к Modbus.

> Запись в инвертор **отключена**: у бэкенда нет документированного API записи.
> См. [безопасность управления](docs/control-safety.md).

## Почему Deye HMI

- **Только чтение.** Дисплей отправляет лишь HTTP `GET /metrics`. Линия RS485
  остаётся за экспортером на Raspberry Pi, и с экрана нельзя изменить настройки
  инвертора.
- **График отключений на том же экране.** 24-часовой циферблат показывает
  подтверждённые интервалы отключений для группы 4.1 из публичного
  [JSON по Киевской области](https://shaposhnikoff.github.io/kyiv-region-outages/data/kyiv-region.json):
  белая стрелка отмечает текущее время, янтарные дуги отмечают отключения.
- **Честные данные.** Состояния live, stale и offline показываются вместе с
  возрастом данных. Неизвестные значения выводятся как `--`, а не как ноль.
- **Оценка времени работы от батареи.** Считается по суммарной ёмкости 20 кВт·ч,
  резерву 20% и среднему потреблению дома за пять минут.
- **Тесты на хосте.** Парсер, модель, свежесть данных, история, циферблат
  отключений и логика безопасности управления вынесены в переносимый компонент с
  юнит-тестами под ASan/UBSan. CI также собирает прошивку и проверяет lock-файл
  зависимостей.
- **Проверено на железе.** Текущий Overview прошит и снят на физической плате 7B.

## Возможности

- Один экран Overview с 24-часовым циферблатом отключений: часовые деления,
  белая стрелка текущего времени, заголовок с измеренным состоянием, карточки
  батареи и инвертора, шесть плиток с живыми данными и оценка по средней
  нагрузке за пять минут
- Оценка времени работы по суммарной ёмкости батарей 20 кВт·ч и резерву 20%
  ([формула](docs/runtime-estimate.md))
- Индикация live / stale / offline с возрастом данных; неизвестные значения
  показываются как `--`
- JSON с отключениями скачивается по HTTPS каждые 10 минут; если источник
  недоступен или устарел, показывается `SCHEDULE UNAVAILABLE`
- Настройка сети из файла, DHCP или статический IPv4, DNS и NTP
- Живые BMP-снимки Overview и метрики health/schedule/memory в доверенной
  локальной сети ([подробнее](docs/screenshots.md))
- OTA по HTTPS с автоматическим откатом
- Подсветка всегда включена, даже если старая прошивка сохранила таймаут

## Скриншоты

Это рендеры LVGL на хосте с тестовыми данными, а не живой график. Они сделаны
в прежней раскладке с навигацией, поэтому на них ещё видна нижняя панель.

| От батареи | От сети |
|---|---|
| ![Overview 7B от батареи](docs/screenshots/host-7b-ok.png) | ![Overview 7B от сети](docs/screenshots/host-7b-grid.png) |
| **Низкий заряд** | **График недоступен** |
| ![Overview 7B с низким зарядом](docs/screenshots/host-7b-warn.png) | ![Overview 7B без графика](docs/screenshots/host-7b-schedule-unavailable.png) |

Другие состояния: [ошибка инвертора](docs/screenshots/host-7b-fault.png) и
[нет данных](docs/screenshots/host-7b-stale.png).

<details>
<summary>Прежние снимки с устройства 5B</summary>

Эти снимки сделаны на прежней прошивке для 5B при чтении реального экспортера.
Они оставлены как исторические данные с устройства, это не снимки 7B.
Подробные экраны пересняты на интерфейсе 5B 2026-11-21.

| От батареи | От сети |
|---|---|
| ![Overview от батареи](docs/screenshots/overview.png) | ![Overview от сети](docs/screenshots/overview-grid.png) |
| **Батарея** | **Солнце** |
| ![Батарея](docs/screenshots/battery.png) | ![Солнце](docs/screenshots/solar.png) |
| **Сеть и нагрузка** | **История** |
| ![Сеть и нагрузка](docs/screenshots/grid.png) | ![История](docs/screenshots/charts.png) |

</details>

## Оборудование

| Компонент | Описание |
|---|---|
| Плата дисплея | Waveshare ESP32-S3-Touch-LCD-7B (ESP32-S3-WROOM-1-N16R8, 16 МБ flash, octal PSRAM) |
| Панель и сенсор | RGB565-панель 1024x600, сенсор GT911, расширитель CH422G для питания LCD, сброса сенсора и подсветки |
| Питание | USB-C 5 В |
| Инвертор | гибридный Deye SUN-6K-SG05LP1-EU-AM2-P |
| Источник данных | Prometheus-экспортер Deye на Raspberry Pi, порт 9101, `GET /metrics` |

Распиновка и тайминги панели: [совместимость оборудования](docs/hardware-compatibility.md).
Прежний драйвер 5B остался в исходниках, но в эту сборку не входит.

## Быстрый старт

Нужны Docker (или локально установленный ESP-IDF v5.5.1) и
[uv](https://docs.astral.sh/uv/) для зафиксированной версии esptool.

```bash
cp config/network.example.h config/network.local.h
# Укажите SSID, пароль и адрес экспортера в config/network.local.h.
scripts/idf.sh set-target esp32s3 && scripts/idf.sh build   # Docker, ESP-IDF 5.5.1
cd build
uvx --from esptool==4.9.0 esptool.py --chip esp32s3 --port PORT --baud 460800 \
  --before default_reset --after hard_reset write_flash @flash_args
```

`scripts/idf.sh` собирает локальный образ `deye-hmi-idf:5.5.1` на основе
зафиксированного `espressif/idf:v5.5.1` с двумя небольшими патчами
(см. [сборка](docs/build.md)).

При загрузке профиль сохраняется в NVS, и дисплей подключается автоматически.
Локальный файл и прошивки с профилем содержат ваш пароль и исключены из Git.

### Заметки о прошивке

- Запись через `@flash_args` пишет приложение и загрузочные данные и не трогает
  раздел NVS.
- Для первой прошивки или восстановления запишите объединённый образ по адресу `0x0`:
  ```bash
  uvx --from esptool==4.9.0 esptool.py --chip esp32s3 -p PORT -b 460800 write_flash 0x0 \
    dist/deye-hmi-<version>/deye-hmi-<version>-full.bin
  ```
  Объединённый образ покрывает и промежутки между разделами, поэтому может
  стереть сохранённые настройки.
- Docker Desktop на macOS не пробрасывает USB-serial в контейнеры, поэтому
  прошивайте с хоста. В Linux контейнер может прошивать напрямую.
- Если порт не определяется, удерживайте BOOT при подключении, затем отпустите.
  Если плата не перезапустилась после прошивки, нажмите RESET.

Подробнее: [прошивка](docs/flashing.md).

### Готовые образы

[Релизы на GitHub](https://github.com/shaposhnikoff/esp32-deye-hmi/releases)
содержат полный образ, OTA-образ (`deye_hmi.bin`) и `SHA256SUMS`. В публичных
образах нет сетевого профиля, а в текущем одноэкранном интерфейсе нет настроек
сети, поэтому для подключения к своему Wi-Fi и экспортеру соберите образ с
`config/network.local.h`.

### Без Raspberry Pi

Запустите мок экспортера и укажите адрес своего ПК в `DEYE_BACKEND_HOST`:

```bash
cd backend/mock && uv run deye-mock --port 9101
```

Сценарии: `normal`, `soc_drop`, `alarm`, `backend_stale`, `offline`, `timeout`,
`malformed`, `missing_core` ([README мока](backend/mock/README.md)).

## Настройка

Сетевые настройки хранятся в `config/network.local.h` (игнорируется Git).
Скопируйте его из [`config/network.example.h`](config/network.example.h) и
никогда не записывайте настоящий пароль в шаблон.

| Параметр | Значение |
|---|---|
| `DEYE_WIFI_SSID` | Имя сети Wi-Fi, не более 32 байт |
| `DEYE_WIFI_PASSWORD` | Пароль WPA2; пустой для открытой сети |
| `DEYE_BACKEND_HOST` | Только хост/IP экспортера, без `http://` и `/metrics` |
| `DEYE_BACKEND_PORT` | Порт экспортера, обычно 9101 |
| `DEYE_POLL_INTERVAL_S` | Интервал опроса, 2-60 секунд |
| `DEYE_STALE_AFTER_S` | Порог устаревания, 10-3600 секунд |
| `DEYE_STATIC_IP` | Пусто для DHCP, иначе статический IPv4-адрес |
| `DEYE_NETMASK`, `DEYE_GATEWAY`, `DEYE_DNS_SERVER` | Обязательны при статическом IPv4; для DHCP оставьте пустыми |
| `DEYE_NTP_SERVER` | Сервер времени для проверки HTTPS-сертификатов |

Путь экспортера всегда `/metrics`. При загрузке новый или изменённый профиль
сохраняется в NVS до запуска Wi-Fi; сохранённый SHA-256 не даёт переписывать NVS
при каждой загрузке. Пустой SSID отключает импорт профиля и оставляет сохранённые
настройки. Сброс к заводским настройкам очищает NVS, но непустой профиль, вшитый в
образ, снова импортируется при следующей загрузке; чтобы убрать его, прошейте
сборку с пустым SSID. Подробности: [сетевая настройка](docs/network-config.md).

Остальные параметры сборки находятся в `idf.py menuconfig` -> *Deye HMI*:

| Параметр | По умолчанию | Назначение |
|---|---|---|
| `CONFIG_DEYE_SCREENSHOT_HTTP` | `y` | Снимки экрана и диагностика по HTTP на порту 80 |
| `CONFIG_DEYE_DEFAULT_BACKEND_PORT` | `9101` | Порт экспортера по умолчанию |
| `CONFIG_DEYE_BATTERY_CAPACITY_WH` | `20000` | Суммарная ёмкость батарей для оценки времени работы; после добавления батарей пересоберите прошивку |
| `CONFIG_DEYE_OTA_ALLOW_HTTP` | `n` | Разрешить OTA по обычному HTTP (только для разработки) |
| `CONFIG_DEYE_TELEMETRY_MAX_BYTES` | `65536` | Максимальный размер ответа `/metrics` |

Произвольный `sdkconfig.local` этот проект автоматически не загружает.

## Как это работает

```text
Raspberry Pi (unchanged)                ESP32-S3-Touch-LCD-7B
+---------------------------+  Wi-Fi   +------------------------------------------+
| Deye exporter :9101       | <------- | telemetry task: HTTP GET /metrics        |
|  Modbus RS485 -> inverter |  GET     |   -> deye_core parser -> inverter_model  |
+---------------------------+          |   -> app_state (mutex) + history         |
Public Kyiv-region JSON -- HTTPS GET ->| outage task -> validated group 4.1 plan  |
                                       |   -> app_state (mutex)                   |
                                       | LVGL task: 500 ms timer copies state     |
                                       |   -> Overview updates labels and dial    |
                                       +------------------------------------------+
```

- Производители данных разбирают ответ вне блокировки и копируют результат в `app_state`.
- Интерфейс никогда не блокируется: снимок состояния берётся через try-lock, при
  конкуренции один такт пропускается.
- При загрузке создаётся только Overview; обновления меняют подписи и углы дуг на месте.
- После 60 с нормальной работы OTA-образ помечается рабочим, иначе загрузчик
  откатывается на прежний.

Подробнее: [архитектура](docs/architecture.md), [модель задач](docs/task-model.md),
[модель памяти](docs/memory-model.md), [контракт API](docs/api-contract.md),
[диаграммы](docs/diagrams/overview-state-flow.md).

## Структура проекта

| Путь | Содержимое |
|---|---|
| `main/` | последовательность загрузки |
| `components/deye_core/` | переносимые парсер, модель, свежесть данных, история, циферблат отключений, безопасность управления (тесты на хосте) |
| `components/app/` | настройки, состояние, Wi-Fi, телеметрия, чтение графика отключений, OTA, диагностика |
| `components/board/` | дисплей, сенсор и подсветка 7B |
| `components/ui/` | тема LVGL, виджеты, экраны |
| `backend/mock/` | мок экспортера (Python, uv) |
| `config/` | шаблон сетевого профиля |
| `tests/` | юнит-тесты, проверки UI на хосте, реальные и производные фикстуры |
| `scripts/` | сборка, форматирование, анализ, упаковка |
| `docs/` | архитектура, контракт API, безопасность, сборка/прошивка/релиз, результаты тестов |

## Тестирование

```bash
scripts/host_tests.sh          # юнит-тесты ядра (ASan/UBSan) + тесты мока; нужны cmake, cc, uv
scripts/format.sh --check      # clang-format 19.1.7; нужен uv
scripts/static_analysis.sh     # cppcheck
scripts/idf.sh build           # сборка прошивки
scripts/package_release.sh     # dist/deye-hmi-<version>/ + архив
```

GitHub Actions запускает линтер и проверку форматирования, cppcheck, юнит-тесты
на хосте и сборку прошивки, затем проверяет, что `dependencies.lock` не изменился,
и упаковывает артефакты. Тег `v*` публикует релиз на GitHub. Smoke-тест UI на
хосте рендерит настоящий Overview на LVGL без драйверов ESP32
(см. [tests/ui](tests/ui/README.md)). Последние результаты:
[результаты тестов](docs/test-results.md), [проверка на железе](docs/hardware-validation.md).

## Известные ограничения

- Долгая стабильность, статический IPv4 и OTA с откатом ещё требуют проверки на железе.
- Нет записи в инвертор; нет метрик генератора; нет данных модулей BMS; нет
  истории на бэкенде (история на устройстве теряется при перезагрузке).
- Знак мощности сети не проверен; знак мощности батареи выведен по одному замеру.
- Обычный HTTP и чтение без аутентификации (экспортер другого не предлагает).
- PIN и данные Wi-Fi хранятся в NVS без шифрования flash.
- Диагностика со снимками экрана работает по HTTP без аутентификации; используйте
  её только в доверенной сети или отключите `DEYE_SCREENSHOT_HTTP`.
- Интерфейс только на английском; для кириллицы нужно пересобрать шрифт.
- Источник графика отключений - публичное стороннее зеркало, а не официальный API
  ДТЭК. Показываются только подтверждённые интервалы, план старше 24 часов
  отбрасывается.
- Страниц настроек сети и диагностики в одноэкранном интерфейсе нет. OTA и
  настройки экрана нельзя запустить с дисплея в этой раскладке.

## Документация

Документация в `docs/` написана на английском.

[Инженерный отчёт и статус реализации](docs/engineering-report.md) ·
[архитектура](docs/architecture.md) · [контракт API](docs/api-contract.md) ·
[безопасность управления](docs/control-safety.md) · [записываемые параметры](docs/writable-parameters.md) ·
[сборка](docs/build.md) · [прошивка](docs/flashing.md) · [релиз/OTA](docs/release.md) ·
[сетевой файл](docs/network-config.md) · [снимки экрана](docs/screenshots.md) ·
[неполадки](docs/troubleshooting.md) · [результаты тестов](docs/test-results.md) ·
[проверка на железе](docs/hardware-validation.md) ·
[состояния Overview](docs/diagrams/overview-state-flow.md) ·
[навигация](docs/diagrams/navigation-flow.md)

## Лицензия

Apache-2.0, см. [LICENSE](LICENSE) и [NOTICE](NOTICE). Шрифт Montserrat
ExtraBold распространяется по лицензии SIL OFL 1.1 (см.
[components/ui/fonts/OFL.txt](components/ui/fonts/OFL.txt)).
