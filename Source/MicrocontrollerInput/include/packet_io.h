// Keep identical: app/include/packet_io.h, firmware/lib/packet_io/packet_io.h
#pragma once
#include <stdint.h>
#include <stddef.h>

#ifdef ARDUINO
namespace arduino { class Stream; }  // <Arduino.h>
#else
#include <memory>
#include <string>
namespace serial { class Serial; }  // <serial/serial.h>
#endif

class PacketIO {
public:
#ifdef ARDUINO
    explicit PacketIO(arduino::Stream& stream);
#else
    explicit PacketIO(std::string port_name);
    ~PacketIO();
    bool open(uint32_t baudrate = 115200);
    bool is_open() const;  // Becomes false on I/O errors (e.g. device unplugged)
    void close();
#endif
    template <typename T> bool read(T& packet) {  // Non-blocking, true if packet is filled
        static_assert(sizeof(T) <= sizeof(this->rx_frame) - sizeof(HEADER), "Packet size is too large");
        return this->read_raw(&packet, sizeof(T));
    }
    template <typename T> bool write(const T& packet) {  // Non-blocking
        static_assert(sizeof(T) <= sizeof(this->rx_frame) - sizeof(HEADER), "Packet size is too large");
        return this->write_raw(&packet, sizeof(T));
    }
    bool flush();  // Blocking

private:
    static constexpr uint8_t HEADER[2] = { 0xAA, 0x55 };

    bool read_raw(void* packet, size_t packet_size);
    bool write_raw(const void* packet, size_t packet_size);
    bool read_byte(uint8_t& byte);  // false if no data
    bool write_bytes(const uint8_t* data, size_t size);
#ifdef ARDUINO
    arduino::Stream& stream;
#else
    std::string port_name;
    std::unique_ptr<serial::Serial> serial;
#endif
    uint8_t rx_frame[64];  // Arduino default buffer size is 64 bytes
    size_t rx_frame_pos = 0;
#ifndef ARDUINO
    uint8_t rx_buffer[256];
    size_t rx_buffer_len = 0;
    size_t rx_buffer_pos = 0;
#endif
};
