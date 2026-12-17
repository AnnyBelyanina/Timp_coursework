cd "$(dirname "$0")/.." || exit 1
LOG_FILE="tests/logs/test_3.log"
PORT=33333

echo "=== Тест 3: Плохой клиент (int32_t вместо double) ==="

> $LOG_FILE

./vcalc_server --run -p $PORT -d tests/db/vcalc_normal.conf -l $LOG_FILE &
SERVER_PID=$!
sleep 2

./tests/clients/client_int32_t -H SHA256 -S c
sleep 2

if kill -0 $SERVER_PID 2>/dev/null; then
    echo "Тест пройден: сервер продолжает работать после ошибки"
else
    echo "ОШИБКА: сервер завершился после ошибки"
fi

kill $SERVER_PID 2>/dev/null
wait $SERVER_PID 2>/dev/null

echo "=== Журнал сервера ==="
cat $LOG_FILE

echo "=== Тест 3 завершён ==="
