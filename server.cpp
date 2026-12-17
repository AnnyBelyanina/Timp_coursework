/** @file
 * @author Белянина А.А.
 * @version 1.0
 * @date 18.12.2026
 * @copyright ИБСТ ПГУ
 * @warning Это учебный пример
 * @brief Реализация главного модуля сервера
 */
 
#include "server.h"
#include "errors.h"
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <cstring>
#include <iostream>
#include <vector>
#include <cmath> 

Server::Server(const ServerParams& params) 
    : port(params.port), serverSocket(-1) {
    
    // Инициализация всех модулей
    log = std::make_unique<Logger>(params.logFile);
    
    db = std::make_unique<UserDatabase>(params.databaseFile);
    log->logInfo("Загрузка базы данных из файла: " + params.databaseFile);
    db->load();
    log->logInfo("База данных успешно загружена.");
    
    auth = std::make_unique<Authenticator>(*db);
    processor = std::make_unique<DataProcessor>();
}

Server::~Server() {
    if (serverSocket >= 0) {
        close(serverSocket);
    }
}

void Server::start() {
    // 1. Создаем TCP сокет
    serverSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (serverSocket < 0) throw IOError("Не удалось создать сокет");

    // Настройка: разрешаем переиспользовать порт сразу после перезапуска
    int opt = 1;
    setsockopt(serverSocket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    // 2. Привязываем сокет к порту
    struct sockaddr_in address;
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(port);

    /**
    * @brief Обработка ошибки привязки сокета
    * 
    * При невозможности занять порт (например, порт < 1024 без прав 
    * суперпользователя или порт уже занят) ошибка записывается 
    * в журнал работы программы перед выбросом исключения.
    */
    if (bind(serverSocket, (struct sockaddr *)&address, sizeof(address)) < 0) {
        std::string errMsg = "Не удалось привязать сокет к порту " + std::to_string(port);
        log->logError(errMsg);
        throw IOError(errMsg);
    }

    // 3. Начинаем слушать
    if (listen(serverSocket, 10) < 0) {
        throw IOError("Ошибка при прослушивании сокета");
    }

    log->logInfo("Сервер запущен на порту " + std::to_string(port));

    // 4. Главный бесконечный цикл
    while (true) {
        struct sockaddr_in clientAddr;
        socklen_t clientLen = sizeof(clientAddr);
        
        // Ждем подключения клиента
        int clientSocket = accept(serverSocket, (struct sockaddr *)&clientAddr, &clientLen);
        if (clientSocket < 0) {
            log->logError("Ошибка при приеме соединения");
            continue;
        }

        log->logInfo("Клиент подключился: " + std::string(inet_ntoa(clientAddr.sin_addr)));

        // Обрабатываем клиента
        try {
            acceptClient(clientSocket);
        } catch (const std::exception& e) {
            log->logError(std::string("Ошибка при обработке клиента: ") + e.what());
        }
    }
}

std::string Server::readAuthMessage(int clientSocket) {
    int buflen = 256;
    std::unique_ptr<char[]> buf(new char[buflen]);
    int actualSize = 0;  // реальное количество байт
    
    while (true) {
        int rc = recv(clientSocket, buf.get(), buflen, MSG_PEEK);
        if (rc == -1) {
            throw NetworkError("Ошибка чтения аутентификационного сообщения");
        }
        if (rc < buflen) {
            actualSize = rc;  // запоминаем реальную длину
            break;
        }
        buflen *= 2;
        buf = std::unique_ptr<char[]>(new char[buflen]);
    }
    
    // Используем actualSize
    std::string authMsg(buf.get(), actualSize);
    int rc2 = recv(clientSocket, nullptr, actualSize, MSG_TRUNC);
    if (rc2 == -1) {
        throw NetworkError("Ошибка очистки буфера сокета");
    }
    
    return authMsg;
}
void Server::acceptClient(int clientSocket) {
    Communicator comm(clientSocket);

    // Аутентификация (чтение всего сообщения целиком)
    std::string authMsg = readAuthMessage(clientSocket);

    log->logInfo("Получено аутентификационное сообщение длиной: " + std::to_string(authMsg.length()));

    bool isAuth = auth->authenticate(authMsg);

    if (isAuth) {
        std::string okMsg = "OK\n";
        comm.send(okMsg.data(), okMsg.length());
        log->logInfo("Клиент успешно авторизован.");
    } else {
        std::string errMsg = "ERR\n";
        comm.send(errMsg.data(), errMsg.length());
        log->logError("Ошибка аутентификации. Разрыв соединения.");
        return;
    }

    // Приём данных
    uint32_t N = 0;
    comm.receive(&N, sizeof(N));

    std::vector<double> results;
    results.reserve(N);

    for (uint32_t i = 0; i < N; ++i) {
        uint32_t S = 0;
        comm.receive(&S, sizeof(S));

        std::vector<double> vec(S);
        if (S > 0) {
            comm.receive(vec.data(), S * sizeof(double));
        }

        double mean = processor->calculateMean(vec);

        if (std::isinf(mean)) {
            if (mean > 0) {
                log->logInfo("Переполнение вверх (+inf) при вычислении среднего для вектора " + std::to_string(i + 1));
            } else {
                log->logInfo("Переполнение вниз (-inf) при вычислении среднего для вектора " + std::to_string(i + 1));
            }
        }

        results.push_back(mean);
        
        // Отправляем промежуточный результат после каждого вектора
        comm.send(&mean, sizeof(double));
    }

    // Отправка общего результата
    comm.send(&N, sizeof(N));
    if (N > 0) {
        comm.send(results.data(), N * sizeof(double));
    }

    log->logInfo("Вычисления завершены, результаты отправлены");
    log->logInfo("Соединение с клиентом закрыто");
}
