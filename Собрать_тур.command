#!/bin/bash
set -eu
apartment="${1:-K-12}"
case "$apartment" in
 K-12|K-27) ;;
 *) echo "Доступны K-12 и K-27."; exit 1 ;;
esac
cd "$(dirname "$0")/unreal/ApartmentTour"
engine="${UE_ENGINE:-/Users/Shared/Epic Games/UE_5.8/Engine}"
if [ ! -f "$engine/Build/BatchFiles/Mac/Build.sh" ]; then
 echo "Не найден Unreal Engine 5.8. Задайте путь UE_ENGINE до каталога Engine."; exit 1
fi
mkdir -p Saved
set -o pipefail
bash "$engine/Build/BatchFiles/Mac/Build.sh" ApartmentTourEditor Mac Development -Project="$PWD/ApartmentTour.uproject" -NoHotReload -NoEngineChanges 2>&1 | tee Saved/TourBuild.log
echo "Сборка завершена. Для записи осмотра нужен сервер по адресу http://127.0.0.1:8080"
exec "$engine/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor" "$PWD/ApartmentTour.uproject" -game -Apartment="$apartment" -windowed -ResX=1280 -ResY=800 -NoSplash
