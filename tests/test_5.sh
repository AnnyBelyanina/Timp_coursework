cd "$(dirname "$0")/.." || exit 1
LOG_FILE="tests/logs/test_5.log"
PORT=33333

echo "=== Тест 5: Логин другой длины (admin_test - 9 символов > 4) ==="

> $LOG_FILE

./vcalc_server --run -p $PORT -d tests/db/vcalc_long.conf -l $LOG_FILE &
SERVER_PID=$!
sleep 2

./tests/clients/client_long -H SHA256 -S c
sleep 2

kill $SERVER_PID 2>/dev/null
wait $SERVER_PID 2>/dev/null

echo "=== Журнал сервера ==="
cat $LOG_FILE

echo "=== Тест 5 завершён ==="
