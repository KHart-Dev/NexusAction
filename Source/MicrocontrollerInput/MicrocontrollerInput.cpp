#include <Nexus/GameModule.h>

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <memory>

#include <packet.h>
#include <packet_io.h>
#include <port_finder.h>

namespace {
using Clock = std::chrono::steady_clock;
using namespace std::chrono_literals;

constexpr char ModuleId[] = "MicrocontrollerInput";
constexpr char ProjectId[] = "28924c60-1860-488c-9cfa-7bf5f2729310";
constexpr char EngineId[] = NEXUS_HOST_ENGINE_ID;
constexpr char EngineVersion[] = NEXUS_HOST_ENGINE_VERSION;

struct InputState {
    NexusGameApiV1 api;
    uint64_t world;
    std::unique_ptr<PacketIO> port;
    Clock::time_point nextConnect{};
    FromDevicePacket baseline{};
    bool hasPacket = false;
};

void Log(const InputState& state, const char* message) noexcept {
    state.api.log(state.world, {message, static_cast<uint32_t>(std::char_traits<char>::length(message))});
}

void LogInput(const InputState& state, const FromDevicePacket& packet) noexcept {
    char message[96]{};
    std::snprintf(message, sizeof(message), "[MicrocontrollerInput] sw=%u vol=%u",
        static_cast<unsigned>(packet.sw), static_cast<unsigned>(packet.vol));
    Log(state, message);
}

NexusGameStatus NEXUS_GAME_CALL Create(const NexusGameModuleContextV1* context, void** output) noexcept {
    if (!output) {
        return NEXUS_GAME_INVALID_ARGUMENT;
    }
    *output = nullptr;
    if (!context || context->abiVersion != 1 || context->structSize != sizeof(*context)) {
        return NEXUS_GAME_INCOMPATIBLE_ABI;
    }
    try {
        auto state = std::make_unique<InputState>();
        state->api = context->api;
        state->world = context->world;
        Log(*state, "[MicrocontrollerInput] Waiting for Arduino Nano Every");
        *output = state.release();
        return NEXUS_GAME_OK;
    } catch (...) {
        return NEXUS_GAME_FAILED;
    }
}

NexusGameStatus NEXUS_GAME_CALL Update(void* instance, float) noexcept {
    auto& state = *static_cast<InputState*>(instance);
    const auto now = Clock::now();
    try {
        if (!state.port && now >= state.nextConnect) {
            state.nextConnect = now + 1s;
            const auto ports = PortFinder::find(PortFinder::DeviceType::ARDUINO_NANO_EVERY);
            if (!ports.empty()) {
                auto port = std::make_unique<PacketIO>(ports.front().name);
                if (port->open()) {
                    state.port = std::move(port);
                    state.hasPacket = false;
                    char message[96]{};
                    std::snprintf(message, sizeof(message), "[MicrocontrollerInput] Connected: %s",
                        ports.front().name.c_str());
                    Log(state, message);
                }
            }
        }
        if (!state.port) {
            return NEXUS_GAME_OK;
        }

        // フレームごとの処理量を制限しつつ、同一フレーム内のボタン変化も記録する。
        FromDevicePacket packet{};
        for (int count = 0; count < 64 && state.port->read(packet); ++count) {
            if (!state.hasPacket) {
                state.baseline = packet;
                state.hasPacket = true;
                continue;
            }

            // 静止時のADCの揺れを除き、ゆっくり回した場合も前回の記録値との差で検出する。
            constexpr int AnalogChangeThreshold = 4;
            const int analogChange = std::abs(static_cast<int>(packet.vol) - state.baseline.vol);
            if (packet.sw != state.baseline.sw || analogChange >= AnalogChangeThreshold) {
                LogInput(state, packet);
                state.baseline = packet;
            }
        }
        if (!state.port->is_open()) {
            state.port.reset();
            state.nextConnect = now + 1s;
            Log(state, "[MicrocontrollerInput] Disconnected");
        }
    } catch (...) {
        // USBやポート列挙のエラーでゲームを停止させず、次回の接続を試す。
        state.port.reset();
        state.nextConnect = now + 1s;
        Log(state, "[MicrocontrollerInput] Serial error. Retrying.");
    }
    return NEXUS_GAME_OK;
}

NexusGameStatus NEXUS_GAME_CALL Destroy(void* instance) noexcept {
    // Play停止時にPacketIOを破棄し、COMポートを解放する。
    delete static_cast<InputState*>(instance);
    return NEXUS_GAME_OK;
}
}

extern "C" __declspec(dllexport) NexusGameStatus NEXUS_GAME_CALL NexusGetGameModule(
    uint32_t abi, NexusGameModuleV1* output) noexcept {
    if (!output) {
        return NEXUS_GAME_INVALID_ARGUMENT;
    }
    *output = {};
    if (abi != 1) {
        return NEXUS_GAME_INCOMPATIBLE_ABI;
    }
    *output = {1, sizeof(*output), {EngineId, sizeof(EngineId) - 1},
        {EngineVersion, sizeof(EngineVersion) - 1}, {ProjectId, sizeof(ProjectId) - 1},
        {ModuleId, sizeof(ModuleId) - 1}, Create, Update, Destroy};
    return NEXUS_GAME_OK;
}