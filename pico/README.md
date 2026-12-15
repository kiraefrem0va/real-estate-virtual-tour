# Apartment Tour для PICO 4 · версия 0.1

Самостоятельное приложение Android ARM64. Java рисует панель и пишет журнал. В C++ OpenXR получает позу головы, а OpenGL ES 3 выводит интерьер для каждого глаза. В APK входят копии двух описаний из `server/src/main/resources/static/views`, шейдеры и загрузчик OpenXR. Карты Unreal и сервер для этой демонстрации не нужны.

## Сборка без пользовательских сценариев

Проверенная среда — macOS, JDK 21, Android SDK Platform 35, Build Tools 35.0.0, NDK r27c (27.2.12479018), Platform-Tools. Установите компоненты в SDK Manager Android Studio, в SDK Tools включите показ версий. Команды рассчитаны на Terminal с Bash. Из корня проекта введите `bash`, затем `cd pico`. Выполняйте блоки в одном окне. При любой ошибке остановитесь. Для другого расположения SDK измените первую строку.

### 1. Рабочие каталоги

Файлы сборки останутся в папке build, которую Git пропускает. Каждый запуск получает новую подпапку.

```bash
SDK="$HOME/Library/Android/sdk"
BT="$SDK/build-tools/35.0.0"
NDK="$SDK/ndk/27.2.12479018"
JAR="$SDK/platforms/android-35/android.jar"
mkdir -p build
T=$(mktemp -d "$PWD/build/apk.XXXXXX")
XR="$T/xr"
echo "$T"
```

### 2. Загрузчик Khronos OpenXR 1.1.54

Скачайте архив AAR из Maven Central. Продолжайте распаковку только при результате `OK`.

```bash
curl -fsSL "https://repo.maven.apache.org/maven2/org/khronos/openxr/openxr_loader_for_android/1.1.54/openxr_loader_for_android-1.1.54.aar" -o "$T/xr.aar"
echo "66702fc24475d7a5362688e77444670124c2fa119745d14c2524bcf3eb584834  $T/xr.aar" | shasum -a 256 -c -
unzip -q "$T/xr.aar" -d "$XR"
```

### 3. Библиотека ARM64

Скопируйте ресурсы и лицензию, соберите связующий код Android и клиент в libtour.so. Минимальный API — 29.

```bash
mkdir -p "$T"/{classes,dex,lib/arm64-v8a,assets}
cp assets/* "$T/assets/"
cp "$NDK/NOTICE" "$T/assets/LICENSE-NDK.txt"
cp "$XR/jni/arm64-v8a/libopenxr_loader.so" "$T/lib/arm64-v8a/"
GLUE="$NDK/sources/android/native_app_glue"
BIN="$NDK/toolchains/llvm/prebuilt/darwin-x86_64/bin"
CC="$BIN/aarch64-linux-android29-clang"
"$CC" -O2 -fPIC -c "$GLUE/android_native_app_glue.c" -o "$T/glue.o"
"$CC++" -std=c++17 -O2 -Wall -fPIC -shared -static-libstdc++ -Wl,-z,max-page-size=16384 -Wl,--no-undefined -Wl,-soname,libtour.so -I"$GLUE" -I"$XR/prefab/modules/headers/include" tour.cpp "$T/glue.o" -L"$T/lib/arm64-v8a" -lopenxr_loader -landroid -llog -lEGL -lGLESv3 -o "$T/lib/arm64-v8a/libtour.so"
"$BIN/llvm-strip" --strip-unneeded "$T/lib/arm64-v8a/libtour.so"
```

### 4. Java и упаковка

javac создаёт классы, D8 переводит их в DEX, aapt2 упаковывает ресурсы и манифест. Добавьте DEX и обе библиотеки, затем выровняйте APK до подписания.

```bash
javac --release 8 -encoding UTF-8 -cp "$JAR" -d "$T/classes" TourActivity.java
"$BT/d8" --min-api 29 --lib "$JAR" --output "$T/dex" "$T"/classes/ru/mirea/tour/pico/*.class
"$BT/aapt2" compile --dir res -o "$T/res.zip"
"$BT/aapt2" link "$T/res.zip" -I "$JAR" --manifest AndroidManifest.xml -A "$T/assets" -o "$T/unsigned.apk"
(cd "$T"; cp dex/classes.dex .; zip -q -0 unsigned.apk classes.dex lib/arm64-v8a/*.so)
"$BT/zipalign" -f -P 16 4 "$T/unsigned.apk" "$T/aligned.apk"
```

### 5. Подпись и проверка

Ключ храните вне репозитория. При первой сборке задайте пароль в диалоге keytool. Если уже есть ключ, укажите его путь в K и пропустите строку keytool. Для обновления установленного приложения требуется тот же ключ. Другой сертификат не позволит обновить его. Не удаляйте установленную копию с журналами ради проверки.

```bash
K="$HOME/ApartmentTour-debug.p12"
keytool -genkeypair -keystore "$K" -storetype PKCS12 -alias tour -keyalg RSA -keysize 3072 -dname "CN=Apartment Tour Local" -validity 10000
"$BT/apksigner" sign --ks "$K" --out "$T/ApartmentTour-PICO4.apk" "$T/aligned.apk"
"$BT/apksigner" verify --verbose "$T/ApartmentTour-PICO4.apk"
"$BT/zipalign" -c -P 16 4 "$T/ApartmentTour-PICO4.apk"
echo "$T/ApartmentTour-PICO4.apk"
```

### 6. Установка на собственную гарнитуру

Включите отладку по USB и подтвердите подключение на гарнитуре. Подключите одно устройство. Дождитесь статуса `device`. Для уже установленной рабочей версии достаточно открыть Apartment Tour из библиотеки гарнитуры.

```bash
ADB="$SDK/platform-tools/adb"
"$ADB" devices
"$ADB" -d install -r "$T/ApartmentTour-PICO4.apk"
"$ADB" -d shell am start -n ru.mirea.tour.pico/.TourActivity
```

### Проверка

Начните сидя. Осмотритесь, наведите точку поворотом головы на «Дальше» и удерживайте 1,5 с. Для следующего выбора отведите точку. Проверьте «Отделка», переход в К-27, смену зон и «Завершить». Видимые модели контроллеров не участвуют в выборе. Свободного перемещения стиками нет. События остаются в CSV внутри каталога приложения, передача в Java и форма обращения доступны в настольной и веб-версиях.

Проверка двух маршрутов, смены отделки и однократного срабатывания без гарнитуры из папки pico

```bash
mkdir -p build
clang++ -std=c++17 test.cpp -o build/modelcheck
./build/modelcheck
```

При изменении геометрии сравните CSV с веб-версией и обновите точки в C++ и коды в TourActivity.java. Для диагностики при включённой отладке выполните `"$ADB" -d logcat -d -s ApartmentTour OpenXR-Loader AndroidRuntime`. После проверки отключите отладку.
