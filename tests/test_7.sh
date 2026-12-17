cd "$(dirname "$0")/.." || exit 1
LOG_FILE="tests/logs/test_7.log"
PORT=33333

echo "=== Тест 7: Нагрузочное тестирование (10 плохих клиентов) ==="
> $LOG_FILE

./vcalc_server --run -p $PORT -d tests/db/vcalc_normal.conf -l $LOG_FILE &
SERVER_PID=$!
sleep 2

echo "Запуск 10 плохих клиентов одновременно..."
for i in $(seq 1 10); do
    ./tests/clients/client_int32_t -H SHA256 -S c &
done

sleep 55

if kill -0 $SERVER_PID 2>/dev/null; then
    echo "Тест пройден: сервер работает после 10 плохих клиентов"
else
    echo "ОШИБКА: сервер завершился"
fi

kill $SERVER_PID 2>/dev/null
wait $SERVER_PID 2>/dev/null

echo "=== Журнал сервера ==="
cat $LOG_FILE
echo "=== Тест 7 завершён ==="
