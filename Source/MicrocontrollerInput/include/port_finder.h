#pragma once
#include <cstdint>
#include <string>
#include <vector>

class PortFinder {
public:
    enum class DeviceType : uint32_t {
        ALL_USB = 0x0000'0000,
        ARDUINO_NANO_EVERY = 0x2341'0058,
        RASPBERRY_PI_PICO_W = 0x2E8A'F00A,
    };
    struct Port {
        std::string name;
        uint16_t vendor_id = 0;
        uint16_t product_id = 0;
    };
    static std::vector<Port> find(DeviceType device_type = DeviceType::ALL_USB);

private:
    static bool parse_vid_pid(const std::string& hardware_id, Port& port);
};
