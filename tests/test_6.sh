#!/bin/bash
cd "$(dirname "$0")/.." || exit 1

LOG_FILE="tests/logs/test_6.log"
PORT=33333

echo "=== Тест 6: Устойчивость (плохой клиент + 10 нормальных) ==="

> $LOG_FILE

./vcalc_server --run -p $PORT -d tests/db/vcalc_normal.conf -l $LOG_FILE &
SERVER_PID=$!
sleep 2

echo "Шаг 1: Запуск плохого клиента (int32_t)..."
./tests/clients/client_int32_t -H SHA256 -S c
sleep 2

echo "Шаг 2: Запуск 10 нормальных клиентов..."
for i in $(seq 1 10); do
    echo "  Клиент $i из 10..."
    ./tests/clients/client_double -H SHA256 -S c
    sleep 1
done

if kill -0 $SERVER_PID 2>/dev/null; then
    echo "Тест пройден: сервер работает после 1 плохого и 10 нормальных клиентов"
else
    echo "ОШИБКА: сервер завершился"
fi

kill $SERVER_PID 2>/dev/null
wait $SERVER_PID 2>/dev/null

echo "=== Журнал сервера ==="
cat $LOG_FILE

echo "=== Тест 6 завершён ==="
