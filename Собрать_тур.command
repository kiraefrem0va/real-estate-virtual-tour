#!/bin/bash
set -eu
apartment="${1:-K-12}"
case "$apartment" in
 K-12|K-27) ;;
 *) echo "Доступны K-12 и K-27."; exit 1 ;;
esac
cd "$(dirname "$0")"
root="$PWD"
cd unreal/ApartmentTour
engine="${UE_ENGINE:-/Users/Shared/Epic Games/UE_5.8/Engine}"
if [ ! -f "$engine/Build/BatchFiles/Mac/Build.sh" ]; then
 echo "Не найден Unreal Engine 5.8. Задайте путь UE_ENGINE до каталога Engine."; exit 1
fi
mkdir -p Saved
url="http://127.0.0.1:${TOUR_PORT:-8080}"
server_pid=""
# Если готовый сервер найден, не управляем его процессом.
function tour_server_ready() {
 curl -fsS --max-time 2 "$url/api/statistics" 2>/dev/null | grep -q '^\[' &&
 curl -fsS --max-time 2 "$url/scene.js" 2>/dev/null | grep -q 'balcony27'
}
function stop_own_server() {
 if [ -n "$server_pid" ] && kill -0 "$server_pid" 2>/dev/null; then
  kill "$server_pid" 2>/dev/null || true
  wait "$server_pid" 2>/dev/null || true
 fi
}
trap stop_own_server EXIT
trap 'exit 130' INT TERM HUP
if curl -s --max-time 2 -o /dev/null "$url/"; then
 if ! tour_server_ready; then
  echo "Порт занят другой программой или старой версией сервера. Проверьте $url/"; exit 1
 fi
 echo "Сервер уже работает. Обновляю справочники."
 bash "$root/Запустить_сервер.command" > Saved/TourServer-refresh.log 2>&1 || { tail -12 Saved/TourServer-refresh.log; exit 1; }
else
 echo "Запускаю сервер тура и проверяю подключение к PostgreSQL…"
 bash "$root/Запустить_сервер.command" > Saved/TourServer.log 2>&1 &
 server_pid=$!
 for ((i=0;i<120;i++)); do
  if tour_server_ready; then break; fi
  if ! kill -0 "$server_pid" 2>/dev/null; then break; fi
  sleep 1
 done
 if ! tour_server_ready; then
  echo "Сервер не ответил. Тур не запущен, чтобы не потерять осмотр."
  tail -12 Saved/TourServer.log; exit 1
 fi
fi
echo "Сервер готов. Сайт $url/  ·  Отдел продаж $url/manager.html"
if [ "${2:-}" = "--check-server" ]; then exit 0; fi
set -o pipefail
bash "$engine/Build/BatchFiles/Mac/Build.sh" ApartmentTourEditor Mac Development -Project="$PWD/ApartmentTour.uproject" -NoHotReload -NoEngineChanges 2>&1 | tee Saved/TourBuild.log
if ! tour_server_ready; then echo "Потеряна связь с сервером. Повторите запуск."; exit 1; fi
echo "Сборка завершена. Оставьте это окно открытым до отправки обращения."
"$engine/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor" "$PWD/ApartmentTour.uproject" -game -TourServer="$url" -Apartment="$apartment" -windowed -ResX=1280 -ResY=800 -NoSplash

if [ -n "$server_pid" ]; then
 echo "Тур закрыт. Сайт работает. После отправки формы остановите сервер сочетанием Ctrl+C."
 wait "$server_pid"
fi
