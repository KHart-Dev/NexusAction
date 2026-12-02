// Keep identical: app/src/packet_io.cpp, firmware/lib/packet_io/packet_io.cpp
#include <string.h>

#ifdef ARDUINO
#include <Arduino.h>
#else
#include <algorithm>
#include <iostream>
#include <utility>
#include <serial/serial.h>
#endif

#include <packet_io.h>

// ===== ===== Public ===== =====
#ifdef ARDUINO
PacketIO::PacketIO(arduino::Stream& stream) : stream(stream) {}
#else
PacketIO::PacketIO(std::string port_name) : port_name(std::move(port_name)) {}

PacketIO::~PacketIO() {
    this->close();
}

bool PacketIO::open(uint32_t baudrate) {
    if (this->serial) {
        std::cerr << "PacketIO::open(): Already open" << std::endl;
        return false;
    }
    try {
        serial::Timeout timeout(0, 0, 0, 100, 0);  // Write timeout 100ms
        this->serial = std::make_unique<serial::Serial>(this->port_name, baudrate, timeout);
        this->serial->setDTR(true);
        this->serial->setRTS(true);
    } catch (const std::exception& e) {
        std::cerr << "PacketIO::open(): " << e.what() << std::endl;
        this->serial.reset();
        return false;
    }
    return true;
}

bool PacketIO::is_open() const {
    return this->serial != nullptr;
}

void PacketIO::close() {
    this->serial.reset();
    this->rx_frame_pos = 0;
    this->rx_buffer_len = 0;
    this->rx_buffer_pos = 0;
}
#endif

bool PacketIO::flush() {
#ifdef ARDUINO
    this->stream.flush();
    return true;
#else
    if (!this->serial) {
        std::cerr << "PacketIO::flush(): Not open" << std::endl;
        return false;
    }
    try {
        this->serial->flush();
    } catch (const std::exception& e) {
        std::cerr << "PacketIO::flush(): " << e.what() << std::endl;
        this->close();
        return false;
    }
    return true;
#endif
}

// ===== ===== Private ===== =====
bool PacketIO::read_raw(void* packet, size_t packet_size) {
    uint8_t byte;
    while (this->read_byte(byte)) {
        // ----- header -----
        if (this->rx_frame_pos < sizeof(HEADER)) {
            this->rx_frame[this->rx_frame_pos++] = byte;
            if (this->rx_frame_pos == sizeof(HEADER)) {  // Ready to compare header
                if (memcmp(this->rx_frame, HEADER, sizeof(HEADER)) == 0) {
                    // Header found, ready for body
                } else {
                    // Not header, shift header candidate
                    memmove(this->rx_frame, this->rx_frame + 1, sizeof(HEADER) - 1);
                    this->rx_frame_pos--;
                }
            }
            continue;
        }

        // ----- body -----
        this->rx_frame[this->rx_frame_pos++] = byte;
        if (this->rx_frame_pos == sizeof(HEADER) + packet_size) {
            memcpy(packet, this->rx_frame + sizeof(HEADER), packet_size);
            this->rx_frame_pos = 0;
            return true;
        }
    }
    return false;
}

bool PacketIO::write_raw(const void* packet, size_t packet_size) {
    uint8_t frame[sizeof(this->rx_frame)];
    memcpy(frame, HEADER, sizeof(HEADER));
    memcpy(frame + sizeof(HEADER), packet, packet_size);
    return this->write_bytes(frame, sizeof(HEADER) + packet_size);
}

bool PacketIO::read_byte(uint8_t& byte) {
#ifdef ARDUINO
    const int value = this->stream.read();  // 0~255, or -1 if no data
    if (value < 0) return false;
    byte = static_cast<uint8_t>(value);
    return true;
#else
    if (!this->serial) {
        std::cerr << "PacketIO::read(): Not open" << std::endl;
        return false;
    }
    if (this->rx_buffer_pos == this->rx_buffer_len) {  // rx_buffer is consumed
        try {
            const size_t available = this->serial->available();
            if (available == 0) return false;
            this->rx_buffer_len = this->serial->read(this->rx_buffer, std::min(available, sizeof(this->rx_buffer)));
        } catch (const std::exception& e) {
            std::cerr << "PacketIO::read(): " << e.what() << std::endl;
            this->close();
            return false;
        }
        this->rx_buffer_pos = 0;
        if (this->rx_buffer_len == 0) return false;
    }
    byte = this->rx_buffer[this->rx_buffer_pos++];
    return true;
#endif
}

bool PacketIO::write_bytes(const uint8_t* data, size_t size) {
#ifdef ARDUINO
    return this->stream.write(data, size) == size;
#else
    if (!this->serial) {
        std::cerr << "PacketIO::write(): Not open" << std::endl;
        return false;
    }
    size_t written = 0;
    try {
        written = this->serial->write(data, size);
    } catch (const std::exception& e) {
        std::cerr << "PacketIO::write(): " << e.what() << std::endl;
        this->close();
        return false;
    }
    if (written != size) {
        std::cerr << "PacketIO::write(): Incomplete write" << std::endl;
        this->close();
        return false;
    }
    return true;
#endif
}

constexpr uint8_t PacketIO::HEADER[];
