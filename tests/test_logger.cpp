#include<UnitTest++/UnitTest++.h>
#include<fstream>
#include<iostream>
#include<string>
#include<chrono>
#include<ctime>
#include<cstdio>
#include"logger.h"

#define TEST_LOG_FILE "test_run.log"

struct LoggerFixture {
    LoggerFixture() { std::remove(TEST_LOG_FILE); }
    ~LoggerFixture() { std::remove(TEST_LOG_FILE); }
};

SUITE(LoggerTest) {
    TEST_FIXTURE(LoggerFixture, CreateLogFile) { // Тест 5.1.1
        Logger log(TEST_LOG_FILE);
        std::ifstream f(TEST_LOG_FILE);
        bool isOpen = f.is_open();
        std::string line;
        std::getline(f, line);
        bool hasInfo = line.find("[INFO]") != std::string::npos;
        std::cout << "=== Модуль Logger ===" << std::endl;
        std::cout << "Тест 5.1.1: файл открыт=" << (isOpen ? "true" : "false") 
                  << ", содержит [INFO]=" << (hasInfo ? "true" : "false") << std::endl;
        CHECK(isOpen);
        CHECK(hasInfo);
    }

    TEST_FIXTURE(LoggerFixture, LogInfoFormat) { // Тест 5.2.1
        Logger log(TEST_LOG_FILE);
        log.logInfo("Test");
        std::ifstream f(TEST_LOG_FILE);
        std::string line;
        std::getline(f, line); std::getline(f, line);
        bool hasInfo = line.find("[INFO]") != std::string::npos;
        bool hasText = line.find("Test") != std::string::npos;
        std::cout << "Тест 5.2.1: содержит [INFO]=" << (hasInfo ? "true" : "false") 
                  << ", содержит 'Test'=" << (hasText ? "true" : "false") << std::endl;
        CHECK(hasInfo);
        CHECK(hasText);
    }

    TEST_FIXTURE(LoggerFixture, LogErrorFormat) { // Тест 5.2.2
        Logger log(TEST_LOG_FILE);
        log.logError("Error test");
        std::ifstream f(TEST_LOG_FILE);
        std::string line;
        std::getline(f, line); std::getline(f, line);
        bool hasError = line.find("[ERROR]") != std::string::npos;
        bool hasText = line.find("Error test") != std::string::npos;
        std::cout << "Тест 5.2.2: содержит [ERROR]=" << (hasError ? "true" : "false") 
                  << ", содержит 'Error test'=" << (hasText ? "true" : "false") << std::endl;
        CHECK(hasError);
        CHECK(hasText);
    }

    TEST_FIXTURE(LoggerFixture, AppendOnRestart){// Тест 5.3.1
    // Тест: при повторном запуске сервера информация дозаписывается, старая не удаляется
    {
        Logger log1(TEST_LOG_FILE);
        log1.logInfo("First run");
    }
    {
        Logger log2(TEST_LOG_FILE);
        log2.logInfo("Second run");
    }
    
    std::ifstream f(TEST_LOG_FILE);
    std::string line;
    bool hasFirst = false;
    bool hasSecond = false;
    
    while(std::getline(f, line)){
        if(line.find("First run") != std::string::npos) hasFirst = true;
        if(line.find("Second run") != std::string::npos) hasSecond = true;
    }
    
    std::cout<<"Тест 5.3.1: содержит 'First run'="
             <<(hasFirst?"true":"false")
             <<", содержит 'Second run'="
             <<(hasSecond?"true":"false")<<std::endl;
    
    CHECK(hasFirst);
    CHECK(hasSecond);
}

TEST_FIXTURE(LoggerFixture, LogTimeMatchesRealTime){// Тест 5.4.1
    // Тест: время в записи журнала совпадает с реальным временем процесса
    
    // 1. Запоминаем время ДО вызова logInfo
    auto time_before = std::chrono::system_clock::now();
    time_t time_before_t = std::chrono::system_clock::to_time_t(time_before);
    struct tm* tm_before = std::localtime(&time_before_t);
    
    // Вызываем функцию логирования
    Logger log(TEST_LOG_FILE);
    log.logInfo("Time check");
    
    // 2. Запоминаем время ПОСЛЕ вызова функции логирования
    auto time_after = std::chrono::system_clock::now();
    time_t time_after_t = std::chrono::system_clock::to_time_t(time_after);
    struct tm* tm_after = std::localtime(&time_after_t);
    
    // 3. Читаем вторую строку из лога (первая - инициализация)
    std::ifstream f(TEST_LOG_FILE);
    std::string line;
    std::getline(f, line); // пропускаем первую строку
    std::getline(f, line); // читаем строку с "Time check"
    
    // 4. Парсим время из строки формата [ЧЧ:ММ:СС ДД-ММ-ГГГГ]
    size_t pos_start = line.find('[');
    size_t pos_end = line.find(']');
    CHECK(pos_start != std::string::npos);
    CHECK(pos_end != std::string::npos);
    
    std::string time_str = line.substr(pos_start + 1, pos_end - pos_start - 1);
    
    int log_hour, log_min, log_sec, log_day, log_month, log_year;
    sscanf(time_str.c_str(), "%d:%d:%d %d-%d-%d", 
           &log_hour, &log_min, &log_sec, 
           &log_day, &log_month, &log_year);
    
    // Преобразуем время из лога в time_t для сравнения
    struct tm tm_log;
    tm_log.tm_year = log_year - 1900;
    tm_log.tm_mon = log_month - 1;
    tm_log.tm_mday = log_day;
    tm_log.tm_hour = log_hour;
    tm_log.tm_min = log_min;
    tm_log.tm_sec = log_sec;
    tm_log.tm_isdst = -1;
    time_t log_time = mktime(&tm_log);
    
    std::cout << "Тест 5.4.1: время в логе=" << time_str << std::endl;
    std::cout << "  Время до: " << tm_before->tm_hour << ":" 
              << tm_before->tm_min << ":" << tm_before->tm_sec << std::endl;
    std::cout << "  Время после: " << tm_after->tm_hour << ":" 
              << tm_after->tm_min << ":" << tm_after->tm_sec << std::endl;
    
    // 5. Проверяем, что время в логе находится в диапазоне [time_before, time_after]
    bool time_in_range = (log_time >= time_before_t) && (log_time <= time_after_t);
    
    std::cout << "  Время в диапазоне: " << (time_in_range ? "true" : "false") << std::endl;
    
    CHECK(time_in_range);
}
}
