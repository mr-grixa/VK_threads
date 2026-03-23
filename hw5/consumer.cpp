#include "ipc_queue.hpp"
#include <iostream>
#include <vector>
#include <string>
#include <thread>
#include <chrono>

int main() {
    try {
        std::cout << "[Consumer] Ожидание создания очереди продюсером...\n";
        
        ConsumerNode* consumer_ptr = nullptr;
        while (!consumer_ptr) {
            try {
                consumer_ptr = new ConsumerNode("/my_cool_queue");
            } catch (...) {
                std::this_thread::sleep_for(std::chrono::milliseconds(500));
            }
        }
        
        std::unique_ptr<ConsumerNode> consumer(consumer_ptr);
        std::cout << "[Consumer] Успешно подключились к очереди. Версия протокола совпадает.\n";

        std::vector<uint8_t> buffer;
        uint16_t target_type = 1; 

        while (true) {
            buffer.clear();

            if (consumer->pop(target_type, buffer)) {
                if (!buffer.empty()) {
                    std::string msg_text(buffer.begin(), buffer.end());
                    std::cout << "[Consumer] Прочитано: " << msg_text << "\n";
                }
                // Если buffer пустой, значит мы отбросили сообщение чужого типа или PADDING.
            } else {
                // Очередь пуста или сообщение еще в процессе записи (is_ready == 0)
                std::this_thread::yield();
            }
        }
    } catch (const std::exception& e) {
        std::cerr << "[Consumer] Фатальная ошибка: " << e.what() << "\n";
    }

    return 0;
}