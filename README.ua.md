<h1 align="center">Deye HMI</h1>

<p align="center"><b>7-дюймовий сенсорний екран на ESP32-S3: поточний стан гібридного інвертора Deye<br>і найближче відключення світла на 24-годинному циферблаті.</b></p>

<p align="center">
  <a href="https://github.com/shaposhnikoff/esp32-deye-hmi/actions/workflows/ci.yml"><img src="https://github.com/shaposhnikoff/esp32-deye-hmi/actions/workflows/ci.yml/badge.svg?branch=main" alt="CI"></a>
  <a href="https://github.com/shaposhnikoff/esp32-deye-hmi/releases/latest"><img src="https://img.shields.io/github/v/release/shaposhnikoff/esp32-deye-hmi" alt="Останній реліз"></a>
  <a href="LICENSE"><img src="https://img.shields.io/github/license/shaposhnikoff/esp32-deye-hmi" alt="Ліцензія: Apache-2.0"></a>
  <img src="https://img.shields.io/badge/MCU-ESP32--S3-E7352C?logo=espressif&amp;logoColor=white" alt="ESP32-S3">
  <img src="https://img.shields.io/badge/ESP--IDF-5.5.1-E7352C?logo=espressif&amp;logoColor=white" alt="ESP-IDF 5.5.1">
  <img src="https://img.shields.io/badge/LVGL-9.3.0-343839" alt="LVGL 9.3.0">
</p>

<p align="center"><a href="README.md">EN</a> | <a href="README.ru.md">RU</a> | <b>UA</b> &nbsp;·&nbsp; <a href="#швидкий-старт">Швидкий старт</a> &nbsp;·&nbsp; <a href="#налаштування">Налаштування</a> &nbsp;·&nbsp; <a href="docs/architecture.md">Архітектура</a> &nbsp;·&nbsp; <a href="docs/troubleshooting.md">Усунення несправностей</a> &nbsp;·&nbsp; <a href="https://github.com/shaposhnikoff/esp32-deye-hmi/releases">Релізи</a></p>

![Живий 24-годинний Overview, знятий з плати 7B](docs/screenshots/overview-7b-live.png)

<p align="center"><sub>Знімок з робочої плати Waveshare 7B від 2026-11-22: жива телеметрія інвертора і реальний графік відключень для групи 4.1.</sub></p>

Дисплей призначений для гібридного інвертора Deye SUN-6K-SG05LP1-EU-AM2-P і працює
на платі **Waveshare ESP32-S3-Touch-LCD-7B** (7 дюймів, 1024x600). Телеметрію він
отримує через Wi-Fi від наявного Prometheus-експортера на Raspberry Pi і сам
ніколи не звертається до Modbus.

> Запис в інвертор **вимкнено**: бекенд не має задокументованого API для запису.
> Див. [безпека керування](docs/control-safety.md).

## Чому Deye HMI

- **Лише читання, і так задумано.** Дисплей надсилає тільки HTTP `GET /metrics`.
  Лінія RS485 залишається за експортером на Raspberry Pi, і з екрана неможливо
  змінити налаштування інвертора.
- **Графік відключень на тому самому екрані.** 24-годинний циферблат показує
  підтверджені інтервали відключень для групи 4.1 з публічного
  [JSON для Київської області](https://shaposhnikoff.github.io/kyiv-region-outages/data/kyiv-region.json):
  біла стрілка позначає поточний час, бурштинові дуги позначають відключення.
- **Чесні дані.** Стани live, stale і offline показуються разом із давністю
  даних. Невідомі значення відображаються як `--`, а не як нуль.
- **Оцінка часу роботи від батареї.** Розраховується за сумарною ємністю
  20 кВт·год, резервом 20% і п'ятихвилинним середнім виміряного навантаження
  будинку.
- **Тести на хості.** Парсер, модель, свіжість даних, історія, циферблат
  відключень і логіка безпеки керування винесені в платформонезалежний компонент
  з модульними тестами під ASan/UBSan. CI також збирає прошивку й перевіряє
  lock-файл залежностей.
- **Перевірено на реальному залізі.** Поточний Overview прошито й знято на
  фізичній платі 7B.

## Можливості

- Один екран Overview із 24-годинним циферблатом відключень: погодинні поділки,
  біла стрілка поточного часу, заголовок із виміряним станом, картки батареї та
  інвертора, шість плиток із живими даними й оцінка за середнім навантаженням
  за п'ять хвилин
- Оцінка часу роботи за сумарною ємністю батарей 20 кВт·год і резервом 20%
  ([формула](docs/runtime-estimate.md))
- Індикація live / stale / offline із давністю даних; невідомі значення
  показуються як `--`
- JSON із відключеннями завантажується через HTTPS кожні 10 хвилин; якщо
  джерело відсутнє або застаріле, показується `SCHEDULE UNAVAILABLE`
- Налаштування мережі з файлу, DHCP або статичний IPv4, DNS і NTP
- Живі BMP-знімки Overview і метрики health/schedule/memory у довіреній
  локальній мережі ([докладніше](docs/screenshots.md))
- OTA через HTTPS з автоматичним відкотом
- Підсвічування завжди ввімкнене, навіть якщо старіша прошивка зберегла тайм-аут

## Знімки екрана

Це рендери LVGL на хості з тестовими даними, а не живий графік. Їх зроблено в
попередньому макеті з навігацією, тому на них ще видно нижню панель.

| Від батареї | Від мережі |
|---|---|
| ![Overview 7B від батареї](docs/screenshots/host-7b-ok.png) | ![Overview 7B від мережі](docs/screenshots/host-7b-grid.png) |
| **Низький заряд** | **Графік недоступний** |
| ![Overview 7B з низьким зарядом](docs/screenshots/host-7b-warn.png) | ![Overview 7B без графіка](docs/screenshots/host-7b-schedule-unavailable.png) |

Інші стани: [помилка інвертора](docs/screenshots/host-7b-fault.png) і
[немає даних](docs/screenshots/host-7b-stale.png).

<details>
<summary>Попередні знімки з пристрою 5B</summary>

Ці знімки зроблено на попередній прошивці для 5B під час читання реального
експортера. Їх збережено як історичні дані з пристрою, це не знімки 7B.
Детальні екрани перезнято на інтерфейсі 5B 2026-11-21.

| Від батареї | Від мережі |
|---|---|
| ![Overview від батареї](docs/screenshots/overview.png) | ![Overview від мережі](docs/screenshots/overview-grid.png) |
| **Батарея** | **Сонячні панелі** |
| ![Батарея](docs/screenshots/battery.png) | ![Сонячні панелі](docs/screenshots/solar.png) |
| **Мережа й навантаження** | **Історія** |
| ![Мережа й навантаження](docs/screenshots/grid.png) | ![Історія](docs/screenshots/charts.png) |

</details>

## Обладнання

| Компонент | Опис |
|---|---|
| Плата дисплея | Waveshare ESP32-S3-Touch-LCD-7B (ESP32-S3-WROOM-1-N16R8, 16 МБ flash, octal PSRAM) |
| Панель і сенсор | RGB565-панель 1024x600, сенсор GT911, розширювач вводу-виводу CH422G для живлення LCD, скидання сенсора й підсвічування |
| Живлення | USB-C 5 В |
| Інвертор | гібридний Deye SUN-6K-SG05LP1-EU-AM2-P |
| Джерело даних | Prometheus-експортер Deye на Raspberry Pi, порт 9101, `GET /metrics` |

Розпіновка й таймінги панелі: [сумісність обладнання](docs/hardware-compatibility.md).
Драйвер попередньої плати 5B досі є у вихідному коді, але ця збірка його не використовує.

## Швидкий старт

Потрібні Docker (або локально встановлений ESP-IDF v5.5.1) і
[uv](https://docs.astral.sh/uv/) для зафіксованої версії esptool.

```bash
cp config/network.example.h config/network.local.h
# Вкажіть SSID, пароль і адресу експортера в config/network.local.h.
scripts/idf.sh set-target esp32s3 && scripts/idf.sh build   # Docker, ESP-IDF 5.5.1
cd build
uvx --from esptool==4.9.0 esptool.py --chip esp32s3 --port PORT --baud 460800 \
  --before default_reset --after hard_reset write_flash @flash_args
```

`scripts/idf.sh` збирає локальний образ `deye-hmi-idf:5.5.1` на основі
зафіксованого `espressif/idf:v5.5.1` із двома невеликими патчами
(див. [збірка](docs/build.md)).

Під час завантаження профіль зберігається в NVS, і дисплей підключається
автоматично. Локальний файл і прошивки з профілем містять ваш пароль, тому вони
виключені з Git.

### Примітки щодо прошивання

- Прошивання через `@flash_args` записує застосунок і завантажувальні метадані
  та не зачіпає розділ NVS.
- Для першого прошивання або відновлення запишіть об'єднаний образ за адресою `0x0`:
  ```bash
  uvx --from esptool==4.9.0 esptool.py --chip esp32s3 -p PORT -b 460800 write_flash 0x0 \
    dist/deye-hmi-<version>/deye-hmi-<version>-full.bin
  ```
  Об'єднаний повний образ покриває також проміжки між розділами, тому може
  стерти збережені налаштування.
- Docker Desktop на macOS не прокидає USB-serial-пристрої в контейнери, тож
  прошивайте з хоста. У Linux контейнер може прошивати напряму.
- Якщо порт не визначається, утримуйте BOOT під час підключення, потім відпустіть.
  Якщо після прошивання через serial плата не перезапустилася, натисніть RESET.

Докладніше: [прошивання](docs/flashing.md).

### Готові образи

[Релізи на GitHub](https://github.com/shaposhnikoff/esp32-deye-hmi/releases)
містять повний образ, OTA-образ (`deye_hmi.bin`) і `SHA256SUMS`. Публічні
образи не містять мережевого профілю, а поточний одноекранний інтерфейс не має
налаштувань мережі на екрані, тож для підключення до свого Wi-Fi та експортера
зберіть власний образ із `config/network.local.h`.

### Без Raspberry Pi

Запустіть мок-експортер і вкажіть адресу свого ПК у `DEYE_BACKEND_HOST`:

```bash
cd backend/mock && uv run deye-mock --port 9101
```

Сценарії: `normal`, `soc_drop`, `alarm`, `backend_stale`, `offline`, `timeout`,
`malformed`, `missing_core` ([README мок-експортера](backend/mock/README.md)).

## Налаштування

Мережеві налаштування зберігаються в `config/network.local.h` (Git його
ігнорує). Скопіюйте його з [`config/network.example.h`](config/network.example.h)
і ніколи не записуйте справжній пароль у шаблон.

| Параметр | Значення |
|---|---|
| `DEYE_WIFI_SSID` | Назва мережі Wi-Fi, не більше 32 байтів |
| `DEYE_WIFI_PASSWORD` | Пароль WPA2; порожній для відкритої мережі |
| `DEYE_BACKEND_HOST` | Лише хост/IP експортера, без `http://` і `/metrics` |
| `DEYE_BACKEND_PORT` | Порт експортера, зазвичай 9101 |
| `DEYE_POLL_INTERVAL_S` | Інтервал опитування, 2-60 секунд |
| `DEYE_STALE_AFTER_S` | Поріг застарівання, 10-3600 секунд |
| `DEYE_STATIC_IP` | Порожнє значення для DHCP; інакше статична IPv4-адреса |
| `DEYE_NETMASK`, `DEYE_GATEWAY`, `DEYE_DNS_SERVER` | Обов'язкові для статичного IPv4; для DHCP залиште всі порожніми |
| `DEYE_NTP_SERVER` | Сервер часу для перевірки HTTPS-сертифікатів |

Шлях експортера завжди `/metrics`. Під час завантаження новий або змінений
профіль зберігається в NVS до запуску Wi-Fi; збережений дайджест SHA-256 не дає
перезаписувати NVS під час кожного завантаження. Порожній SSID вимикає імпорт
профілю й залишає збережені налаштування. Скидання до заводських налаштувань
очищає NVS, але непорожній профіль, вбудований в образ, знову імпортується під
час наступного завантаження; щоб прибрати його, прошийте збірку з порожнім SSID.
Усі подробиці: [мережеві налаштування](docs/network-config.md).

Інші параметри збірки містяться в `idf.py menuconfig` -> *Deye HMI*:

| Параметр | Типове значення | Призначення |
|---|---|---|
| `CONFIG_DEYE_SCREENSHOT_HTTP` | `y` | Знімки екрана й діагностика дисплея в локальній мережі через HTTP на порту 80 |
| `CONFIG_DEYE_DEFAULT_BACKEND_PORT` | `9101` | Типовий порт експортера |
| `CONFIG_DEYE_BATTERY_CAPACITY_WH` | `20000` | Сумарна ємність батарей для оцінки часу роботи; після додавання батарей перезберіть прошивку |
| `CONFIG_DEYE_OTA_ALLOW_HTTP` | `n` | Дозволити OTA через звичайний HTTP (лише для розробки) |
| `CONFIG_DEYE_TELEMETRY_MAX_BYTES` | `65536` | Максимальний допустимий розмір відповіді `/metrics` |

Довільний `sdkconfig.local` цей проєкт автоматично не завантажує.

## Як це працює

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

- Задачі-постачальники розбирають дані поза блокуванням і копіюють результат в `app_state`.
- Інтерфейс ніколи не блокується: знімок стану береться через try-lock, а в разі
  конкуренції один такт пропускається.
- Під час завантаження створюється лише Overview; оновлення змінюють підписи й
  кути дуг на місці.
- Після 60 с нормальної роботи OTA-образ позначається робочим, інакше завантажувач
  відкочується до попереднього.

Докладніше: [архітектура](docs/architecture.md), [модель задач](docs/task-model.md),
[модель пам'яті](docs/memory-model.md), [контракт API](docs/api-contract.md),
[діаграми](docs/diagrams/overview-state-flow.md).

## Структура проєкту

| Шлях | Вміст |
|---|---|
| `main/` | послідовність завантаження |
| `components/deye_core/` | платформонезалежні парсер, модель, свіжість даних, історія, циферблат відключень, безпека керування (тести на хості) |
| `components/app/` | налаштування, стан, Wi-Fi, телеметрія, читання графіка відключень, OTA, діагностика |
| `components/board/` | дисплей, сенсор і підсвічування 7B |
| `components/ui/` | тема LVGL, віджети, екрани |
| `backend/mock/` | мок-експортер (Python, uv) |
| `config/` | шаблон мережевого профілю |
| `tests/` | модульні тести, перевірки UI на хості, реальні й похідні фікстури |
| `scripts/` | збірка, форматування, аналіз, пакування |
| `docs/` | архітектура, контракт API, безпека, збірка/прошивання/реліз, результати тестів |

## Тестування

```bash
scripts/host_tests.sh          # модульні тести ядра (ASan/UBSan) + тести мок-бекенда; потрібні cmake, cc, uv
scripts/format.sh --check      # clang-format 19.1.7; потрібен uv
scripts/static_analysis.sh     # cppcheck
scripts/idf.sh build           # збірка прошивки
scripts/package_release.sh     # dist/deye-hmi-<version>/ + архів
```

GitHub Actions запускає лінтер і перевірку форматування, cppcheck, модульні тести
на хості та збірку прошивки, потім перевіряє, що `dependencies.lock` не змінився,
і пакує артефакти. Тег `v*` публікує реліз на GitHub. Smoke-тест UI на хості
рендерить справжній Overview на LVGL без драйверів ESP32
(див. [tests/ui](tests/ui/README.md)). Останні результати:
[результати тестів](docs/test-results.md), [перевірка на залізі](docs/hardware-validation.md).

## Відомі обмеження

- Тривала стабільність, статичний IPv4 і OTA з відкотом ще потребують перевірки
  на залізі.
- Немає запису в інвертор; немає метрик генератора; немає даних модулів BMS;
  немає історії на бекенді (історія на пристрої втрачається після перезавантаження).
- Знак потужності мережі не перевірено; знак потужності батареї визначено за
  одним вимірюванням.
- Звичайний HTTP і читання без автентифікації (експортер іншого не пропонує).
- PIN і облікові дані Wi-Fi зберігаються в NVS без шифрування flash.
- Діагностика зі знімками екрана працює через HTTP без автентифікації;
  використовуйте її лише в довіреній локальній мережі або вимкніть
  `DEYE_SCREENSHOT_HTTP`.
- Інтерфейс лише англійською; для кирилиці потрібно перезібрати шрифт.
- Джерело графіка відключень - публічне стороннє дзеркало, а не офіційний API
  ДТЕК. Показуються лише підтверджені інтервали, а план, старший за 24 години,
  відкидається.
- Сторінок налаштувань мережі й діагностики в одноекранному інтерфейсі немає.
  OTA і налаштування екрана не можна запустити з дисплея в цьому макеті.

## Документація

Документацію в `docs/` написано англійською.

[Інженерний звіт і стан реалізації](docs/engineering-report.md) ·
[архітектура](docs/architecture.md) · [контракт API](docs/api-contract.md) ·
[безпека керування](docs/control-safety.md) · [параметри для запису](docs/writable-parameters.md) ·
[збірка](docs/build.md) · [прошивання](docs/flashing.md) · [реліз/OTA](docs/release.md) ·
[мережевий файл](docs/network-config.md) · [знімки екрана](docs/screenshots.md) ·
[усунення несправностей](docs/troubleshooting.md) · [результати тестів](docs/test-results.md) ·
[перевірка на залізі](docs/hardware-validation.md) ·
[стани Overview](docs/diagrams/overview-state-flow.md) ·
[навігація](docs/diagrams/navigation-flow.md)

## Ліцензія

Apache-2.0, див. [LICENSE](LICENSE) і [NOTICE](NOTICE). Шрифт Montserrat
ExtraBold поширюється за ліцензією SIL OFL 1.1 (див.
[components/ui/fonts/OFL.txt](components/ui/fonts/OFL.txt)).
