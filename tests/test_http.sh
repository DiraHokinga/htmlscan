#!/bin/sh
set -eu

BIN="$1"
PORT=18080

"$BIN" serve --port "$PORT" >/dev/null 2>&1 &
PID=$!
trap 'kill -TERM "$PID" 2>/dev/null || true; wait "$PID" 2>/dev/null || true' EXIT

# Ждем запуска сервера
for _ in 1 2 3 4 5 6 7 8 9 10; do
    if curl -sf "http://127.0.0.1:$PORT/health" >/dev/null; then
        break
    fi
    sleep 0.2
done

curl -sf "http://127.0.0.1:$PORT/health" | grep -q '"status":"ok"'
curl -sf "http://127.0.0.1:$PORT/" | grep -q 'htmlscan'
curl -sf -X POST "http://127.0.0.1:$PORT/run?cmd=headings" \
     -d '<h1>Hello</h1><h2>World</h2>' | grep -q '\[H1\] Hello'
curl -sf -X POST "http://127.0.0.1:$PORT/run?cmd=no-alt" \
     -d '<img src="bad.png">' | grep -q 'bad.png'
