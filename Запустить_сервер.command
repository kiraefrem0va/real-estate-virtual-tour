#!/bin/bash
set -eu
cd "$(dirname "$0")/server"
export PATH="/opt/homebrew/opt/postgresql@18/bin:/opt/homebrew/bin:/usr/local/bin:$PATH"
export PGCLIENTENCODING=UTF8
export PGHOST=127.0.0.1 PGPORT=5432 PGUSER="${TOUR_DB_USER:-postgres}"
export PGPASSWORD="${TOUR_DB_PASSWORD:-}"
export TOUR_DB_URL=jdbc:postgresql://127.0.0.1:5432/tour_stage4_utf8
export SERVER_PORT="${TOUR_PORT:-8080}"
url="http://127.0.0.1:$SERVER_PORT"
if ! pg_isready -q; then echo "Сначала запустите PostgreSQL на порту 5432."; exit 1; fi
if [ "$(psql -XAt -d postgres -c "SELECT 1 FROM pg_database WHERE datname='tour_stage4_utf8'")" != 1 ]; then
 createdb -T template0 -E UTF8 --locale=C tour_stage4_utf8
fi
psql -X -v ON_ERROR_STOP=1 -d tour_stage4_utf8 -f db/01_schema.sql -f db/02_catalog.sql
if curl -sf --max-time 2 "$url/api/statistics" >/dev/null; then
 echo "Сервер уже работает. Откройте $url/manager.html"; exit 0
fi
echo "После сообщения Started TourServerApplication откройте $url/manager.html"
echo "Оставьте это окно открытым. Остановка сервера — Ctrl+C."
export JAVA_TOOL_OPTIONS="-Djava.net.preferIPv4Stack=true ${JAVA_TOOL_OPTIONS:-}"
cp="target/tour-local:src/main/resources"
while IFS= read -r jar; do
 file="$HOME/.m2/repository/$jar"
 if [ ! -f "$file" ]; then exec ./mvnw spring-boot:run; fi
 cp="$cp:$file"
done < local-jars.txt
driver="$HOME/.m2/repository/org/postgresql/postgresql/42.7.13/postgresql-42.7.13.jar"
if [ ! -f "$driver" ]; then
 driver="$HOME/Downloads/postgresql-42.7.13.jar"
 if [ ! -f "$driver" ] || [ "$(shasum -a 256 "$driver" | cut -d' ' -f1)" != "6e0e4cc2d8cae902084f8a2b18728b073a6fd9d1f87c9d8bff8f298c18185b93" ]; then exec ./mvnw spring-boot:run; fi
fi
cp="$cp:$driver"
mkdir -p target/tour-local
find src/main/java -name '*.java' >target/tour-sources.txt
javac --release 21 -encoding UTF-8 -parameters -cp "$cp" -d target/tour-local @target/tour-sources.txt
exec java -cp "$cp" ru.mirea.tour.tour_server.TourServerApplication
