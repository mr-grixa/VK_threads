#include "ipc_queue.hpp"
#include <iostream>
#include <string>
#include <thread>
#include <chrono>

int main() {
    try {
        ProducerNode producer("/my_cool_queue", 1024 * 1024);
        std::cout << "[Producer] Очередь успешно создана и инициализирована.\n";

        uint32_t counter = 0;
        while (true) {
            // Формируем два разных сообщения
            std::string msg_type_1 = "Сообщение ТИП 1. Итерация: " + std::to_string(counter);
            std::string msg_type_2 = "Сообщение ТИП 2. Итерация: " + std::to_string(counter);

            if (producer.push(1, msg_type_1.data(), msg_type_1.size())) {
                std::cout << "[Producer] Отправлено (Тип 1): " << msg_type_1 << "\n";
            } else {
                std::cerr << "[Producer] Ошибка: очередь заполнена!\n";
            }

            if (producer.push(2, msg_type_2.data(), msg_type_2.size())) {
                std::cout << "[Producer] Отправлено (Тип 2): " << msg_type_2 << "\n";
            } else {
                std::cerr << "[Producer] Ошибка: очередь заполнена!\n";
            }

            counter++;
            std::this_thread::sleep_for(std::chrono::milliseconds(500)); // Ждем полсекунды
        }
    } catch (const std::exception& e) {
        std::cerr << "[Producer] Фатальная ошибка: " << e.what() << "\n";
    }

    return 0;
}