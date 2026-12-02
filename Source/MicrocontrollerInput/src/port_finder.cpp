#include <regex>
#include <serial/serial.h>

#include <port_finder.h>

std::vector<PortFinder::Port> PortFinder::find(DeviceType device_type) {
    std::vector<Port> ports;
    for (auto& serial_port : serial::list_ports()) {
        Port port;
        if (!parse_vid_pid(serial_port.hardware_id, port)) continue;
        port.name = std::move(serial_port.port);

        const uint32_t vid_pid = static_cast<uint32_t>(port.vendor_id) << 16 | port.product_id;
        if (device_type == DeviceType::ALL_USB || vid_pid == static_cast<uint32_t>(device_type)) {
            ports.push_back(std::move(port));
        }
    }
    return ports;
}

bool PortFinder::parse_vid_pid(const std::string& hardware_id, Port& port) {
    // Windows: USB\VID_2E8A&PID_F00A&REV_0100&MI_00
    // macOS: USB VID:PID=2e8a:f00a SNR=XXXXXXXXXXXXXXXX
    static const std::regex pattern(R"(VID(?:_|:PID=)([0-9A-Fa-f]{4})(?:&PID_|:)([0-9A-Fa-f]{4}))");

    std::smatch match;
    if (!std::regex_search(hardware_id, match, pattern)) return false;
    port.vendor_id = static_cast<uint16_t>(std::stoi(match[1].str(), nullptr, 16));
    port.product_id = static_cast<uint16_t>(std::stoi(match[2].str(), nullptr, 16));
    return true;
}
