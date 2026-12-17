cd "$(dirname "$0")/.." || exit 1
LOG_FILE="tests/logs/test_4.log"
PORT=33333

echo "=== Тест 4: Неправильная аутентификация (пользователь не найден) ==="

> $LOG_FILE

./vcalc_server --run -p $PORT -d tests/db/vcalc_wrong.conf -l $LOG_FILE &
SERVER_PID=$!
sleep 2

./tests/clients/client_double -H SHA256 -S c
sleep 2

kill $SERVER_PID 2>/dev/null
wait $SERVER_PID 2>/dev/null

echo "=== Журнал сервера ==="
cat $LOG_FILE

echo "=== Тест 4 завершён ==="
