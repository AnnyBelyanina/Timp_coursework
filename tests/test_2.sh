cd "$(dirname "$0")/.." || exit 1

LOG_FILE="tests/logs/test_2.log"
PORT=80

echo "=== Тест 2: Ошибка запуска на порту $PORT ==="

./vcalc_server --run -p $PORT -d tests/db/vcalc_normal.conf -l $LOG_FILE
EXIT_CODE=$?

echo "Код возврата сервера: $EXIT_CODE"

if [ $EXIT_CODE -ne 0 ]; then
    echo "Тест пройден: сервер не запустился на порту $PORT"
else
    echo "ОШИБКА: сервер запустился на порту $PORT"
fi

echo "=== Журнал сервера ==="
cat $LOG_FILE

echo "=== Тест 2 завершён ==="
