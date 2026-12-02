# 🔌 HLK-W801-KIT-V1.1 — собираем и прошиваем прошивку (Windows)

👋 Привет! Это простая пошаговая инструкция «для чайников»: как собрать свою
прошивку для платы **HLK-W801-KIT-V1.1** (чип WinnerMicro **W801**,
Wi-Fi + Bluetooth, 2 МБ flash) и залить её по USB.

<p align="center">
  <img src="docs/hlk-w801-kit-v1.1.png" alt="Плата HLK-W801-KIT-V1.1" width="420">
</p>

Никакой теории, только шаги: поставили драйвер → скачали две вещи → собрали → прошили → смотрим, как мигает. 🙂

---

## 📦 Что лежит в этом репозитории

| Пример | Что делает | Где смотреть |
|--------|------------|--------------|
| 🟢 [`led_blink`](examples/led_blink) | **один** светодиод моргает раз в полсекунды | [`main.c`](examples/led_blink/main/src/main.c) |
| 🏓 [`led_run`](examples/led_run) | **один** светодиод бегает по линии туда-обратно, как мячик | [`main.c`](examples/led_run/main/src/main.c) |

Оба примера — готовые проекты: папку достаточно скопировать в SDK и собрать.

---

## 🧰 Что понадобится

- Плата HLK-W801-KIT-V1.1 и кабель **USB Type-C** (именно с данными, не «только зарядка»).
- Windows 10 или 11.
- Права администратора (поставить драйвер и окружение).
- ~2 ГБ свободного места.
- 30–40 минут и немного терпения 🙂

---

## 1️⃣ Ставим драйвер — чтобы появился COM-порт

На плате стоит USB-UART мост **CH340N**. Без драйвера Windows показывает
«USB Serial» с ошибкой **код 28**, и COM-порт не появляется.

1. Скачайте драйвер WCH: <https://www.wch.cn/downloads/CH341SER_ZIP.html>
2. Распакуйте архив, нажмите правой кнопкой на `CH341SER.INF` → **Установить**
   (или запустите `SETUP.EXE` от имени администратора).
3. Подключите плату. Откройте **Диспетчер устройств** → раздел **Порты (COM и LPT)**.

Должно появиться:

```
USB-SERIAL CH340 (COM9)
```

🎉 Запомните номер в скобках — это ваш порт. Дальше в командах вместо `COM9`
подставляйте свой.

> 💡 Проверить порты можно и в PowerShell: `[System.IO.Ports.SerialPort]::GetPortNames()`

---

## 2️⃣ Скачиваем две вещи

Обе лежат на одной странице: <https://doc.winnermicro.net/download/version/index.html>

### A. Исходники SDK

Файл **`wm_iot_sdk_v2.4-rc.zip`** → распакуйте в `C:\wm\wm_iot_sdk`.

> ⚠️ В пути **не должно быть пробелов и русских букв** — иначе сборка будет ругаться.

Проверка: внутри должна быть папка `tools\wm` и файл `tools\wm\wm.py`.

### B. Сборочное окружение (компилятор + инструменты)

Файл **`winnermicro_cli_compile_suite_setup_v1.4.0.exe`** → запустите
**от имени администратора**, установите в `D:\winnermicro\wmclics` (тоже без пробелов).

Внутри уже есть всё нужное: компилятор для W801, `cmake`, `ninja`, `python`,
утилита прошивки. Отдельно ничего доустанавливать не надо. 👍

---

## 3️⃣ Кладём пример в SDK

Скопируйте папку примера из этого репозитория в папку `examples` внутри SDK.

Например, для `led_blink`:

```
C:\wm\wm_iot_sdk\examples\led_blink\main\src\main.c
```

> 💡 Зачем копировать? Тогда сборщик сам найдёт SDK, и вам не придётся
> ничего настраивать вручную.

---

## 4️⃣ Открываем PowerShell и «включаем» инструменты

Пуск → наберите **PowerShell** → откройте **Windows PowerShell**.

Выполните две команды:

```powershell
cd C:\wm\wm_iot_sdk
. D:\winnermicro\wmclics\export.ps1
```

Что произошло: к этому окну подключились компилятор и утилиты.
Вы увидите что-то вроде:

```
WM_IOT_SDK_PATH: C:\wm\wm_iot_sdk
Adding tools to PATH:
    D:\winnermicro\wmclics\cmake\bin
    ...
The WM IoT SDK compilation environment is ready.
```

> ⚠️ Это нужно делать **каждый раз**, когда открываете новое окно PowerShell.

> 💡 Если PowerShell пишет «выполнение сценариев отключено в этой системе» —
> выполните один раз команду ниже и повторите шаг:
> ```powershell
> Set-ExecutionPolicy -Scope Process -ExecutionPolicy Bypass
> ```

---

## 5️⃣ Собираем прошивку

```powershell
cd examples\led_blink
wm.py set-soc w801s
wm.py build
```

Разберём по строчкам:

| Команда | Что делает |
|---------|------------|
| `cd examples\led_blink` | заходим в папку проекта |
| `wm.py set-soc w801s` | говорим, что у нас чип W801 (делается один раз для проекта) |
| `wm.py build` | компилируем (первый раз ~1–2 минуты) |

Успешная сборка заканчивается так:

```
Creating w801s image...
Image created successfully
All build complete
```

Готовый файл прошивки лежит в `build\led_blink.img` 📦

---

## 6️⃣ Прошиваем плату

Плата подключена, монитор/терминал закрыт (порт должен быть свободен).

```powershell
wm.py flash -p COM9
```

Замените `COM9` на свой номер порта. Что вы увидите:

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
download led_blink.img...
flash device complete
```

🎉 Всё, прошивка записана, плата перезагрузилась и уже моргает светодиодом!

> 💡 `Warning: No valid output stream` — это безобидное предупреждение про прогресс-бар.
>
> 💡 Хотите стереть flash полностью перед прошивкой? Добавьте `-e`:
> `wm.py flash -e -p COM9`

---

## 7️⃣ Смотрим, что плата «говорит»

```powershell
wm.py monitor -p COM9
```

Выход — `Ctrl+C`. В окне побежит примерно это:

```
[I] (3) main: ver: 2.4-rc build at Dec  2 2026 16:00:36
[I] (4) main: heap size 272504(266.12KB)
[I] (5) main: flash size 0x200000(2MB)
[I] (6) blink: blink: one LED (PB5), 500 ms
[I] (6) blink: LED ON
[I] (506) blink: LED OFF
[I] (1006) blink: LED ON
```

Если видите такие строки — прошивка работает. ✅

---

## 💡 Что внутри (и как поменять светодиод)

На плате 7 светодиодов:

| № | Пин | Как называется в коде |
|---|-----|------------------------|
| 1 | PB5  | `WM_GPIO_NUM_21` |
| 2 | PB25 | `WM_GPIO_NUM_41` |
| 3 | PB26 | `WM_GPIO_NUM_42` |
| 4 | PB18 | `WM_GPIO_NUM_34` |
| 5 | PB17 | `WM_GPIO_NUM_33` |
| 6 | PB16 | `WM_GPIO_NUM_32` |
| 7 | PB11 | `WM_GPIO_NUM_27` |

Они подключены к +3.3 В, поэтому **низкий уровень (0) = светодиод горит**, а
высокий (1) = погашен. В примерах это спрятано в макросах `LED_ON()` / `LED_OFF()`.

Хотите, чтобы моргал другой светодиод? В `led_blink\main\src\main.c` поменяйте одну строку:

```c
#define LED_PIN WM_GPIO_NUM_21 /* PB5 */
```

например, на `WM_GPIO_NUM_41` — и будет моргать PB25. И пересоберите: `wm.py build`.

---

## ✍️ Своя прошивка за 5 минут

1. Скопируйте `examples\led_blink` → `C:\wm\wm_iot_sdk\examples\my_app`
   (имя папки = имя прошивки, получится `my_app.img`).
2. Откройте `main\src\main.c` и правьте под себя.
3. В PowerShell:

```powershell
cd C:\wm\wm_iot_sdk\examples\my_app
wm.py set-soc w801s
wm.py build
wm.py flash -p COM9
```

Минимум, что нужно знать внутри `main.c`:

| Что | Как |
|-----|-----|
| Точка входа | `int main(void) { ... }` |
| Своя задача | `xTaskCreate(имя_функции, "имя", 512, NULL, 5, NULL);` |
| Пауза | `vTaskDelay(pdMS_TO_TICKS(500));` |
| Лог в консоль | `wm_log_info("значение = %d", x);` |
| Настройка пина | `wm_drv_gpio_iomux_func_sel(...)`, `wm_drv_gpio_set_dir(...)` |

---

## 🆘 Если что-то пошло не так

| Симптом | Что делать |
|---------|------------|
| Нет COM-порта, «код 28» | Не установлен драйвер CH340 — вернитесь к шагу 1 |
| `wm.py : Имя "wm.py" не распознано` | Не выполнили `. D:\winnermicro\wmclics\export.ps1` (шаг 4) |
| `SDK path Error, Please set WM_IOT_SDK_PATH variable` | Пример лежит вне папки SDK. Скопируйте его в `C:\wm\wm_iot_sdk\examples\` |
| `please run me at project folder!` | Команду `wm.py` запустили не из папки проекта — сделайте `cd` в неё |
| `CreateProcess failed: ... ccache` | Снова шаг 4: инструменты не подключены к этому окну PowerShell |
| `ninja: build stopped: subcommand failed` | Смотрите **первую** ошибку выше в логе — обычно это опечатка в коде |
| `serial sync success` не появляется | Порт занят (закройте монитор/PuTTY) или плата не отвечает — передёрните USB |
| Прошилось, но в логе тишина | Неверный порт или скорость (нужно **115200**), проверьте `wm.py monitor -p COM9` |
| Моргает «не тот» светодиод | Поменяйте `LED_PIN` в `main.c` (см. таблицу пинов) |
| Хочется начать с чистого листа | `wm.py distclean` в папке проекта, затем `wm.py build` |

---

## 📚 Полезные команды

```text
wm.py set-soc w801s        выбрать чип (сбрасывает настройки проекта)
wm.py build                собрать
wm.py flash -p COM9        прошить (при необходимости сам пересоберёт)
wm.py flash -e -p COM9     стереть flash и прошить заново
wm.py monitor -p COM9      смотреть UART (115200 8N1)
wm.py distclean            удалить сборочные файлы
```

---

## 🔗 Ссылки

- WM IoT SDK: <https://github.com/winnermicro/wm_iot_sdk>
- Документация SDK: <https://doc.winnermicro.net/w800/zh_CN/latest/>
- Загрузки SDK и окружения: <https://doc.winnermicro.net/download/version/index.html>
- Драйвер CH341SER: <https://www.wch.cn/downloads/CH341SER_ZIP.html>
- Плата HLK-W801-KIT: <https://www.hlktech.com/>

---

Если инструкция помогла — поставьте ⭐ репозиторию. Если что-то не получилось —
откройте issue, разберёмся вместе 🙂
