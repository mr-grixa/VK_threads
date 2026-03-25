#pragma once

#include <iostream>
#include <vector>
#include <string>
#include <atomic>
#include <cstring>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#include <stdexcept>

constexpr uint32_t PROTOCOL_VERSION = 1;
constexpr uint16_t TYPE_PADDING = 0xFFFF; 

struct MessageHeader {
    std::atomic<uint8_t> is_ready; // 0 - пишем, 1 - готово
    uint16_t type;
    uint32_t length; 
};

struct QueueMeta {
    uint32_t protocol_version;
    uint32_t capacity;  
    std::atomic<uint64_t> write_pos; // Логические индексы (монотонно растут, без сброса)
    std::atomic<uint64_t> read_pos;
};

class IPCQueueBase {
protected:
    int shm_fd = -1;
    void* shm_ptr = MAP_FAILED;
    QueueMeta* meta = nullptr;
    uint8_t* buffer = nullptr;
    std::string shm_name;
    uint32_t total_size;

    IPCQueueBase(const std::string& name) : shm_name(name) {}

    virtual ~IPCQueueBase() {
        if (shm_ptr != MAP_FAILED) munmap(shm_ptr, total_size);
        if (shm_fd != -1) close(shm_fd);
    }
};

class ProducerNode : public IPCQueueBase {
public:
    ProducerNode(const std::string& name, uint32_t capacity) : IPCQueueBase(name) {
        total_size = sizeof(QueueMeta) + capacity;

        shm_fd = shm_open(shm_name.c_str(), O_CREAT | O_RDWR, 0666);
        if (shm_fd == -1) throw std::runtime_error("shm_open failed");
        if (ftruncate(shm_fd, total_size) == -1) throw std::runtime_error("ftruncate failed");

        shm_ptr = mmap(nullptr, total_size, PROT_READ | PROT_WRITE, MAP_SHARED, shm_fd, 0);
        if (shm_ptr == MAP_FAILED) throw std::runtime_error("mmap failed");

        meta = static_cast<QueueMeta*>(shm_ptr);
        buffer = static_cast<uint8_t*>(shm_ptr) + sizeof(QueueMeta);

        // placement new для атомиков в разделяемой памяти
        meta->protocol_version = PROTOCOL_VERSION;
        meta->capacity = capacity;
        new (&meta->write_pos) std::atomic<uint64_t>(0);
        new (&meta->read_pos) std::atomic<uint64_t>(0);
    }

    ~ProducerNode() {
        // Продюсер владеет памятью, он же чистит
        shm_unlink(shm_name.c_str()); 
    }

    bool push(uint16_t type, const void* data, uint32_t length) {
        uint32_t required_size = sizeof(MessageHeader) + length;
        if (required_size > meta->capacity) return false;

        uint64_t current_write_pos;
        uint64_t new_write_pos;
        uint32_t padding_size = 0;
        uint64_t padding_pos = 0;

        // Lock-free резервирование (CAS)
        do {
            current_write_pos = meta->write_pos.load(std::memory_order_relaxed);
            uint64_t current_read_pos = meta->read_pos.load(std::memory_order_relaxed);

            if (current_write_pos + required_size - current_read_pos > meta->capacity) {
                return false; // Нет места
            }

            uint32_t physical_pos = current_write_pos % meta->capacity;
            uint32_t space_until_end = meta->capacity - physical_pos;
            padding_size = 0;

            // Если не влезает физически до конца буфера - нужен padding для wrap-around
            if (required_size > space_until_end) {
                padding_size = space_until_end;
                
                if (current_write_pos + padding_size + required_size - current_read_pos > meta->capacity) {
                    return false; 
                }
            }

            new_write_pos = current_write_pos + padding_size + required_size;
            padding_pos = current_write_pos; 

        } while (!meta->write_pos.compare_exchange_weak(current_write_pos, new_write_pos, std::memory_order_relaxed));

        // Резерв успешен. Пишем эксклюзивно.
        
        if (padding_size > 0) {
            uint32_t phys_pad = padding_pos % meta->capacity;
            auto* pad_header = reinterpret_cast<MessageHeader*>(buffer + phys_pad);
            pad_header->type = TYPE_PADDING;
            pad_header->length = padding_size - sizeof(MessageHeader);
            pad_header->is_ready.store(1, std::memory_order_release);
            
            current_write_pos += padding_size; 
        }

        uint32_t phys_write = current_write_pos % meta->capacity;
        auto* header = reinterpret_cast<MessageHeader*>(buffer + phys_write);
        
        header->is_ready.store(0, std::memory_order_relaxed);
        header->type = type;
        header->length = length;

        std::memcpy(buffer + phys_write + sizeof(MessageHeader), data, length);

        // Коммит готовности (release)
        header->is_ready.store(1, std::memory_order_release);

        return true;
    }
};

class ConsumerNode : public IPCQueueBase {
public:
    ConsumerNode(const std::string& name) : IPCQueueBase(name) {
        shm_fd = shm_open(shm_name.c_str(), O_RDWR, 0666);
        if (shm_fd == -1) throw std::runtime_error("shm_open failed. Producer must be started first.");

        struct stat statbuf;
        fstat(shm_fd, &statbuf);
        total_size = statbuf.st_size;

        shm_ptr = mmap(nullptr, total_size, PROT_READ | PROT_WRITE, MAP_SHARED, shm_fd, 0);
        if (shm_ptr == MAP_FAILED) throw std::runtime_error("mmap failed");

        meta = static_cast<QueueMeta*>(shm_ptr);
        buffer = static_cast<uint8_t*>(shm_ptr) + sizeof(QueueMeta);

        if (meta->protocol_version != PROTOCOL_VERSION) {
            throw std::runtime_error("Protocol version mismatch!");
        }
    }

    // true: обработали (прочитали или пропустили чужой тип). false: пусто.
    bool pop(uint16_t expected_type, std::vector<uint8_t>& out_data) {
        uint64_t current_read_pos = meta->read_pos.load(std::memory_order_relaxed);
        uint64_t current_write_pos = meta->write_pos.load(std::memory_order_relaxed);

        if (current_read_pos == current_write_pos) return false;

        uint32_t physical_read = current_read_pos % meta->capacity;
        auto* header = reinterpret_cast<MessageHeader*>(buffer + physical_read);

        // Продюсер зарезервировал место, но еще копирует (acquire)
        if (header->is_ready.load(std::memory_order_acquire) == 0) return false;

        uint32_t full_msg_size = sizeof(MessageHeader) + header->length;

        // Пропускаем padding (wrap-around)
        if (header->type == TYPE_PADDING) {
            meta->read_pos.store(current_read_pos + full_msg_size, std::memory_order_release);
            return true; 
        }

        if (header->type == expected_type) {
            out_data.resize(header->length);
            std::memcpy(out_data.data(), buffer + physical_read + sizeof(MessageHeader), header->length);
        }

        // Сдвиг read_pos освобождает память
        meta->read_pos.store(current_read_pos + full_msg_size, std::memory_order_release);

        return true;
    }
};