/** @file
 * @author Белянина А.А.
 * @version 1.0
 * @date 18.12.2026
 * @copyright ИБСТ ПГУ
 * @warning Это учебный пример
 * @brief Реализация модуля сетевого взаимодействия
 */

#include "communicator.h"
#include "errors.h"
#include <unistd.h>
#include <sys/socket.h>
#include<cerrno>

Communicator::Communicator(int fd) : socket(fd) {
    // конструктор с инициализацией дескриптора сокета
}

Communicator::~Communicator(){
    // деструктор, гарантирующий закрытие сокета при уничтожении объекта
    close();
}

void Communicator::setTimeout(int seconds){
    struct timeval timeout;
    timeout.tv_sec = seconds;
    timeout.tv_usec = 0;
    setsockopt(socket, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));
}

bool Communicator::connect(){
    // базовая проверка валидности дескриптора сокета
    return(socket >= 0);
}

void Communicator::send(const void* buffer, size_t size){
    const char* data = static_cast<const char*>(buffer);
    size_t totalSent = 0;
    
    // циклическая отправка данных до полного завершения передачи
    while (totalSent < size){
        ssize_t bytes = ::send(socket, data + totalSent, size - totalSent, 0);
        if (bytes <= 0) {
            throw NetworkError("Ошибка отправки данных");
        }
        totalSent += bytes;
    }
}

/**
 * @brief Принимает данные из сокета с таймаутом
 * 
 * Метод читает ровно size байт в буфер buffer. 
 * Устанавливает таймаут приёма 5 секунды через setsockopt() 
 * с опцией SO_RCVTIMEO для предотвращения бесконечного 
 * блокирования при получении некорректных данных от клиента.
 * 
 * Если клиент отправляет меньше данных, чем ожидается 
 * (например, неверный тип данных), метод выбрасывает 
 * NetworkError после истечения таймаута.
 * 
 * @param buffer Указатель на буфер для приёма данных
 * @param size Количество байт для приёма
 * @throws NetworkError При таймауте, ошибке сокета или отключении клиента
 */
void Communicator::receive(void* buffer, size_t size) {
    char* data = static_cast<char*>(buffer);
    size_t totalRecv = 0;
    
    // Устанавливаем таймаут 5 секунд
    struct timeval timeout;
    timeout.tv_sec = 5;
    timeout.tv_usec = 0;
    setsockopt(socket, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));
    
    // циклический прием данных до полного заполнения буфера
    while(totalRecv< size){
        ssize_t bytes= recv(socket, data+ totalRecv, size-totalRecv, 0);
        if(bytes< 0){
            if(errno == EAGAIN || errno == EWOULDBLOCK){
                throw NetworkError("Таймаут приёма данных (клиент отправил неполные данные)");
            }
            throw NetworkError("Ошибка приема данных");
        }
        if(bytes== 0){
            throw NetworkError("Клиент отключился");
        }
        totalRecv+= bytes;
    }
}

void Communicator::close() {
    // безопасное закрытие сокета и сброс дескриптора
    if (socket >= 0) {
        ::close(socket);
        socket = -1;
    }
}



