# HLK-W801-KIT-V1.1 — сборка и прошивка под Windows

Пошаговая инструкция на русском: как подготовить Windows, собрать прошивку
для платы **HLK-W801-KIT-V1.1** (чип WinnerMicro **W801**, Wi-Fi + BLE, 2 МБ flash)
на официальном [WM IoT SDK](https://github.com/winnermicro/wm_iot_sdk) и залить её
через USB (CH340).

В репозитории два готовых примера:

| Пример | Что делает |
|--------|------------|
| [`examples/blink`](examples/blink) | мигает всеми 7 светодиодами платы |
| [`examples/ball`](examples/ball)  | «теннисный мячик»: один светодиод бегает по линии и отскакивает от краёв |

---

## 1. Что понадобится

* Плата HLK-W801-KIT-V1.1 и кабель USB Type-C (с данными, не «только зарядка»).
* Windows 10/11 x64.
* Права администратора (для установки драйвера и компиляторного окружения).
* ~2 ГБ свободного места (SDK + toolchain + сборочные каталоги).

---

## 2. Драйвер CH340 (COM-порт)

На плате стоит USB-UART мост **CH340N**. Без драйвера плата видна как
«USB Serial» с кодом ошибки 28 и COM-порт не появляется.

1. Скачайте драйвер WCH: <https://www.wch.cn/downloads/CH341SER_ZIP.html>
   (файл `CH341SER.ZIP`) или возьмите его из установщика окружения (шаг 3).
2. Распакуйте, кликните правой кнопкой по `CH341SER.INF` → **Установить**
   (или запустите `SETUP.EXE` от имени администратора).
3. Воткните плату в USB. В **Диспетчере устройств** → *Порты (COM и LPT)*
   должен появиться `USB-SERIAL CH340 (COMx)`.

Запомните номер порта — дальше вместо `COM9` подставляйте свой.

Проверить порты из PowerShell:

```powershell
[System.IO.Ports.SerialPort]::GetPortNames()
```

> Если устройство так и осталось с кодом 28 — вероятно, политика компании
> запрещает установку драйверов; обратитесь к администратору.

---

## 3. Компиляторное окружение

Нужны две вещи: **WM IoT SDK** (исходники) и **CLI compile suite** (toolchain,
cmake, ninja, python — всё в одном установщике).

### 3.1. Скачать SDK

Страница загрузок: <https://doc.winnermicro.net/download/version/index.html>

Возьмите `wm_iot_sdk_v2.4-rc.zip` (или новее) и распакуйте, например в `C:\wm\wm_iot_sdk`.
Путь **без пробелов и русских букв** — это важно для cmake/ninja.

Внутри должен быть файл `tools\wm\wm.py` — он и есть сборщик.

### 3.2. Установить CLI compile suite

1. Оттуда же скачайте `winnermicro_cli_compile_suite_setup_v1.4.0.exe`.
2. Запустите **от имени администратора**, выберите путь установки,
   например `D:\winnermicro\wmclics` (без пробелов!).
3. Дождитесь окончания. В каталоге появятся подпапки:
   `cmake`, `ninja`, `python`, `toolchain\csky-elfabiv2-tools`, `ccache`.

> Установщик также ставит драйвер CH34x — если вы ещё не ставили драйвер,
> это можно сделать здесь.

Проверка версий:

```powershell
& D:\winnermicro\wmclics\toolchain\csky-elfabiv2-tools\bin\csky-elfabiv2-gcc.exe --version
& D:\winnermicro\wmclics\cmake\bin\cmake.exe --version
& D:\winnermicro\wmclics\ninja\ninja.exe --version
& D:\winnermicro\wmclics\python\python.exe --version
```

Должно быть примерно: gcc 6.3.0 (T-HEAD C-SKY), cmake 3.25.x, ninja 1.11.x, python 3.8.x.

---

## 4. Переменные окружения

Штатный `export.ps1` из комплекта ищет SDK вверх по каталогам и удобен только
внутри дерева SDK. Для проектов **вне** SDK (как в этом репозитории) проще
задать переменные самому — это делает [`scripts/env.ps1`](scripts/env.ps1):

```powershell
. .\scripts\env.ps1 -WmCli "D:\winnermicro\wmclics" -SdkPath "C:\wm\wm_iot_sdk"
```

Скрипт выставляет:

| Переменная | Значение |
|------------|----------|
| `PATH` | `...\cmake\bin;...\ninja;...\python;...\toolchain\csky-elfabiv2-tools\bin;...\ccache` |
| `PYTHONPATH` | `...\python\lib\site-packages` |
| `WM_IOT_SDK_PATH` | путь к распакованному SDK |
| `CCACHE_DIR` | `...\ccache\cache` |

Важно: `ccache` **обязан** быть в `PATH` — SDK по умолчанию запускает сборку
через него. Иначе получите `CreateProcess failed: The system cannot find the file specified`.

---

## 5. Сборка примера

```powershell
. .\scripts\env.ps1 -SdkPath "C:\wm\wm_iot_sdk"

cd examples\blink
python "%WM_IOT_SDK_PATH%\tools\wm\wm.py" set-soc w801s   # один раз для проекта
python "%WM_IOT_SDK_PATH%\tools\wm\wm.py" build
```

Или одной командой: `.\scripts\build.ps1 -Project examples\blink`.

Что происходит:

* `set-soc w801s` — выбор чипа. Для W801 (и W801S) в SDK используется конфигурация
  `w801s`: только она знает пины PB16…PB26. Цель `w800` тоже запускается на этой
  плате, но у неё в таблице нет части выводов.
* `build` — cmake + ninja, на выходе `build\<имя_проекта>.img`
  (имя проекта = имя каталога, например `blink.img`).

Успешная сборка заканчивается так:

```
Creating w801s image...
Image created successfully
All build complete
```

---

## 6. Прошивка

Плата должна быть подключена, порт — свободен (закройте монитор/терминал).

```powershell
python "%WM_IOT_SDK_PATH%\tools\wm\wm.py" flash -p COM9
```

Или: `.\scripts\flash.ps1 -Project examples\blink -Port COM9`.

`wm.py flash` сам собирает проект, если он изменился, затем:

```
connecting serial...
serial connected
trying reset device...
wait serial sync...
serial sync success
trying baudrate 2000000...
start download image...
download partition_table.img...
download bootloader.img...
download blink.img...
flash device complete
```

* `Warning: No valid output stream` — безобидное предупреждение про прогресс-бар.
* Полностью стереть flash перед прошивкой: `wm.py flash -e -p COM9`.

---

## 7. Просмотр лога

```powershell
python "%WM_IOT_SDK_PATH%\tools\wm\wm.py" monitor -p COM9
```

Выход — `Ctrl+C`. Или любой терминал (PuTTY, SecureCRT): **115200 8N1**, без flow control.

Пример лога `examples/blink`:

```
[I] (3) main: ver: 2.4-rc build at Dec  2 2026 16:00:36
[I] (4) main: heap size 272504(266.12KB)
[I] (5) main: flash size 0x200000(2MB)
[I] (6) blink: blink: PB5 PB25 PB26 PB18 PB17 PB16 PB11, 500 ms
[I] (6) blink: frame=0 all ON
[I] (506) blink: frame=1 all OFF
[I] (1006) blink: frame=2 all ON
```

Пример лога `examples/ball`:

```
[I] (6) ball: tennis ball: PB5 PB25 PB26 PB18 PB17 PB16 PB11
[I] (6) ball: [O......] ball=0(PB5) dir=1
[I] (367) ball: [.O.....] ball=1(PB25) dir=1
[I] (487) ball: [..O....] ball=2(PB26) dir=1
```

---

## 8. Светодиоды платы

На HLK-W801-KIT-V1.1 доступны 7 светодиодов (проверено на реальной плате):

| № | Пин | `wm_gpio_num_t` (w801s) |
|---|-----|--------------------------|
| 0 | PB5  | `WM_GPIO_NUM_21` |
| 1 | PB25 | `WM_GPIO_NUM_41` |
| 2 | PB26 | `WM_GPIO_NUM_42` |
| 3 | PB18 | `WM_GPIO_NUM_34` |
| 4 | PB17 | `WM_GPIO_NUM_33` |
| 5 | PB16 | `WM_GPIO_NUM_32` |
| 6 | PB11 | `WM_GPIO_NUM_27` |

**Активный уровень — низкий**: светодиоды подключены к +3.3 В, поэтому
`0` на пине = светится, `1` = погашен. В примерах это инкапсулировано в
макросах `LED_ON()` / `LED_OFF()`.

Инициализация пина:

```c
wm_drv_gpio_init("gpio");
wm_drv_gpio_iomux_func_sel(WM_GPIO_NUM_21, WM_GPIO_IOMUX_FUN5); // режим GPIO
wm_drv_gpio_set_pullmode(WM_GPIO_NUM_21, WM_GPIO_FLOAT);
wm_drv_gpio_set_dir(WM_GPIO_NUM_21, WM_GPIO_DIR_OUTPUT);
LED_OFF(WM_GPIO_NUM_21);
```

---

## 9. Свой проект

1. Скопируйте любой пример, например `examples\blink` → `examples\myapp`.
2. Имя проекта = имя каталога (`myapp`) — оно попадает в `build\myapp.img`.
3. Правьте `main\src\main.c`. Точка входа — обычный `int main(void)`,
   внутри создаётся FreeRTOS-задача.
4. Соберите и прошейте:

```powershell
. .\scripts\env.ps1 -SdkPath "C:\wm\wm_iot_sdk"
cd examples\myapp
python "%WM_IOT_SDK_PATH%\tools\wm\wm.py" set-soc w801s
python "%WM_IOT_SDK_PATH%\tools\wm\wm.py" build
python "%WM_IOT_SDK_PATH%\tools\wm\wm.py" flash -p COM9
```

Минимальный проект — это два `CMakeLists.txt`:

```
myapp/
├── CMakeLists.txt              # подключает project.cmake из SDK, задаёт PROJECT_NAME
├── main/
│   ├── CMakeLists.txt          # append_srcs_dir(ADD_SRCS "src") + register_component()
│   └── src/main.c
```

Логирование в консоль:

```c
#define LOG_TAG "myapp"
#include "wm_log.h"
wm_log_info("hello, value=%d", 42);
```

Задержки — через FreeRTOS: `vTaskDelay(pdMS_TO_TICKS(500));`

---

## 10. Частые проблемы

| Симптом | Причина / решение |
|---------|-------------------|
| Плата без COM-порта, «код 28» | Не установлен драйвер CH340 — см. шаг 2 |
| `CreateProcess failed: The system cannot find the file specified` при сборке | В `PATH` нет `ccache` — используйте `scripts\env.ps1` |
| `please run me at project folder!` | `wm.py` запущен не из каталога проекта |
| `SDK path Error, Please set WM_IOT_SDK_PATH variable` | Не задан `WM_IOT_SDK_PATH` или путь с пробелами |
| `ninja: build stopped: subcommand failed` | Смотрите первую ошибку выше в логе (обычно PATH или синтаксис) |
| Прошивка: `serial sync success` не появляется | Порт занят другим терминалом, или плата не отвечает — передёрните USB |
| После прошивки нет лога | Неверный порт/скорость (нужно 115200), либо прошивка не стартовала |
| Светодиоды горят «наоборот» | Инвертируйте уровни: у этой платы активный низкий |
| Хочу начать «с нуля» | `wm.py distclean` в каталоге проекта, затем `build` |

---

## 11. Полезные команды `wm.py`

```text
wm.py set-soc w801s        выбрать чип (сбрасывает конфигурацию проекта)
wm.py menuconfig           текстовое меню конфигурации
wm.py build                собрать
wm.py flash -p COM9        прошить (при необходимости сам пересоберёт)
wm.py flash -e -p COM9     стереть flash и прошить
wm.py monitor -p COM9      смотреть UART
wm.py distclean            удалить сборочные файлы
wm.py --list-socs          список поддерживаемых чипов
```

Полная справка: `wm.py --help`.

---

## 12. Ссылки

* WM IoT SDK: <https://github.com/winnermicro/wm_iot_sdk>
* Документация: <https://doc.winnermicro.net/w800/zh_CN/latest/>
* Загрузки SDK и окружения: <https://doc.winnermicro.net/download/version/index.html>
* Драйвер CH341SER: <https://www.wch.cn/downloads/CH341SER_ZIP.html>
* Плата HLK-W801-KIT: <https://www.hlktech.com/>
