# Android-специфика

## Что здесь

`AndroidManifest.xml` подключается через `QT_ANDROID_PACKAGE_SOURCE_DIR`
(см. конец `CMakeLists.txt`). Файлы из этой папки накладываются поверх
стандартного шаблона Qt.

## Разрешения

| Разрешение | Зачем |
|---|---|
| `INTERNET` | отправка списка кодов на сервер (`controller/HttpSender`) |
| `WRITE_EXTERNAL_STORAGE` (API ≤ 29) | запись CSV в `/storage/emulated/0/Download` |
| `READ_EXTERNAL_STORAGE` (API ≤ 32) | чтение той же папки |

`android:requestLegacyExternalStorage="true"` - чтобы на Android 10 работал
прямой путь к «Загрузкам».

### Android 11+ (API 30+)

Прямая запись в общие «Загрузки» там запрещена, и `requestLegacyExternalStorage`
уже игнорируется. Поэтому в **Настройки → Файл** есть кнопка «Выбрать папку»:
открывается штатный выбор папки Android, система выдаёт приложению право
писать в неё, и `FileExporter` пишет туда через `FileStore.java`
(Storage Access Framework, разрешения в манифесте для этого не нужны).

Если папка не выбрана (или доступ к ней пропал) - `FileExporter` перебирает
папки по порядку и пишет в первую доступную -

1. системные «Загрузки»,
2. `/storage/emulated/0/Download`,
3. «Документы»,
4. личная папка приложения (всегда доступна, разрешений не требует).

Полный путь к созданному файлу показывается в сообщении и на странице настроек,
так что оператор всегда знает, откуда забирать файл.

## HTTPS / OpenSSL

Qt не везёт OpenSSL с собой, а без него `https://` падает на рукопожатии TLS
(`http://` при этом работает). Поэтому в проект положены готовые бинарники из
[KDAB/android_openssl](https://github.com/KDAB/android_openssl) - папка
`lib/android_openssl`, подключается в конце `CMakeLists.txt`:

```cmake
include("${ANDROID_OPENSSL_DIR}/android_openssl.cmake")
add_android_openssl_libraries(appNewQTScanApp)
```

Что делает эта функция: прописывает `libssl_3.so` и `libcrypto_3.so` нужной
архитектуры в `QT_ANDROID_EXTRA_LIBS`, чтобы `androiddeployqt` положил их в APK.
Линковать приложение с OpenSSL не нужно - QtNetwork грузит их в рантайме сам.
Ветка `ssl_3` берётся для Qt 6.5+, в Debug - сборка из `no-asm/`.

Доступны все четыре ABI: `arm64-v8a`, `armeabi-v7a`, `x86`, `x86_64`.

Папка **не хранится в git** (335 МБ бинарников + свой вложенный `.git`), она в
`.gitignore`. На новой машине её надо положить заново:

```bash
git clone https://github.com/KDAB/android_openssl lib/android_openssl
```

Если папки нет, сборка не упадёт - CMake выдаст предупреждение, а приложение
останется без https. Путь можно задать и снаружи:
`-DANDROID_OPENSSL_DIR=/путь/к/android_openssl`.

Проверить на устройстве, что TLS поднялся: `QSslSocket::supportsSsl()`.

## Приём штрихкодов от сканера

Код приходит от штатной службы сканирования ТСД системным сообщением
(broadcast). Оператор просто жмёт аппаратную кнопку сканирования - своих
горячих клавиш и буфера обмена приложению не нужно.

Реализация: `android/src/ru/qtscan/ScanReceiver.java` (сам `BroadcastReceiver`)
и `controller/ScanBroadcast.h/.cpp` (регистрация нативного метода, запуск
приёмника, перенос кода в поток Qt). Приёмник регистрируется **динамически**
из кода, а не в манифесте: манифестные приёмники не получают неявные
broadcast'ы начиная с Android 8. На Android 13+ регистрация идёт с флагом
`Context.RECEIVER_EXPORTED` - без него система бросит `SecurityException`.
Регистрация делается на application-контексте, чтобы Android не ругался на
утёкший приёмник при закрытии экрана.

### Настройка на устройстве (обязательно)

Приложение не получит ни одного кода, пока сканер не переведён в режим
broadcast. На **Mertech MovFast S40/S45/S55**:

утилита **Barcode Utility** → *Functoin_Settings* (в русской прошивке
«Функции сканера» → «Настройки сканирования» → «Режим вывода данных
сканирования») → **Output to broadcast**.

Остальные параметры там же оставить по умолчанию.

### Параметры по моделям

| ТСД | Имя сообщения (action) | Ключ данных |
|---|---|---|
| Mertech MovFast S40/S45/S55 (служба XCheng) | `com.xcheng.scanner.action.BARCODE_DECODING_BROADCAST` | `EXTRA_BARCODE_DECODING_DATA` |
| Mertech Seuic | `com.android.server.scannerservice.broadcast` | `scannerdata` |
| Seuic / Urovo / Chainway | `android.intent.ACTION_DECODE_DATA` | `barcode_string` |
| Newland | `nlscan.action.SCANNER_RESULT` | `SCAN_BARCODE1` |
| Sunmi | `com.sunmi.scanner.ACTION_DATA_CODE_RECEIVED` | `data` |

Приложение подписывается сразу на **все** эти имена (лишняя подписка ничему
не мешает), поэтому на перечисленных моделях работает без настройки в самом
приложении. В интерфейсе эти параметры не показываются: новая модель
дописывается в `kDefaultActions` в `model/AppSettings.cpp`.

Ключ можно оставить **пустым** - тогда код ищется по известным ключам, а если
не нашёлся, берётся первое непустое текстовое поле сообщения, кроме служебных
(тип символики, длина, время). Так приложение заводится и на незнакомой модели.

### Если коды не приходят

- Если на главной странице видно «Приём от сканера не включён» - сканер не в
  режиме broadcast, либо имя сообщения другое. Посмотри его в утилите сканера
  и допиши в `kDefaultActions` (`model/AppSettings.cpp`).
- Код приходит пустой или с мусором (например, тип символики) → ключ не тот,
  поправь `kDefaultKey` по таблице выше или по утилите сканера.
- В логах (`adb logcat -s QTScanReceiver`) приёмник печатает список полей
  сообщения, когда не смог найти код - по нему видно правильное имя ключа.

## Что ещё работает без broadcast

Режим клавиатуры (keyboard-wedge) никуда не делся: если сканер настроен
«печатать» код, он попадёт в поле штрихкода на странице позиции (кнопка
«Ввести вручную» в списке или нажатие по строке). Это запасной путь.
