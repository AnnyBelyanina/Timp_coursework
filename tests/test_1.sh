cd "$(dirname "$0")/.." || exit 1
LOG_FILE="tests/logs/test_1.log"
PORT=33333

echo "=== Тест 1: Удачный стандартный запуск ==="

> $LOG_FILE

./vcalc_server --run -p $PORT -d tests/db/vcalc_normal.conf -l $LOG_FILE &
SERVER_PID=$!
sleep 2

if ! kill -0 $SERVER_PID 2>/dev/null; then
    echo "ОШИБКА: Сервер не запустился"
    exit 1
fi

./tests/clients/client_double -H SHA256 -S c
sleep 2

kill $SERVER_PID 2>/dev/null
wait $SERVER_PID 2>/dev/null

echo "=== Журнал сервера ==="
cat $LOG_FILE

echo "=== Тест 1 завершён ==="
