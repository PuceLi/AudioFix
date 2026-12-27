#include "AudioFix/Main.h"

#include "ll/api/memory/Hook.h"
#include "ll/api/mod/RegisterHelper.h"
#include "mc/deps/audio/fmod/SoundSystemFMOD.h"

#include <Windows.h>
#include <cstddef>

namespace my_mod {
namespace detail {
using namespace ll::literals;

// SoundSystemFMOD::_initSystem GDK 1.26.60.05
constexpr auto initSignature =
    "48 83 EC 28 48 8B 49 ? BA 20 00 00 00"_sig;
static_assert(offsetof(SoundSystemFMOD, mSystem) == 0x50);

constexpr int maxChannels = 512;        // 最大播放通道
constexpr int softwareChannels = 256;
constexpr unsigned initFlags = 4;       // FMOD_INIT_3D_RIGHTHANDED
using Init = int (*)(FMOD::System*, int, unsigned, void*);
using GetSoftwareChannels = int (*)(FMOD::System*, int*);
using SetSoftwareChannels = int (*)(FMOD::System*, int);

Init initSystem{};
GetSoftwareChannels getSoftwareChannels{};
SetSoftwareChannels setSoftwareChannels{};
// FMOD 2.02.35 x64  保留 GetAdvancedSettings 返回的其余字段  FSB 解码器池与软件声道数量无关
struct alignas(8) AdvancedSettings {
    int size;
    int otherCodecs[5];
    int maxFADPCMCodecs;
    std::byte remaining[76];
};
static_assert(sizeof(AdvancedSettings) == 104);
static_assert(offsetof(AdvancedSettings, maxFADPCMCodecs) == 24);
using Advanced = int (*)(FMOD::System*, AdvancedSettings*);
using GetVersion = int (*)(FMOD::System*, unsigned*);
Advanced getSettings{};
Advanced setSettings{};
GetVersion getVersion{};
bool hooked{};

LL_TYPE_INSTANCE_HOOK(
    AudioInitHook,
    ll::memory::HookPriority::Normal,
    SoundSystemFMOD,
    initSignature,
    bool
) {
    auto* system = mSystem;
    if (!system) return false;

    auto& logger = MyMod::getInstance().getSelf().getLogger();
    int previous = 0;
    bool const known = getSoftwareChannels && getSoftwareChannels(system, &previous) == 0;
    bool const changed = known && previous < softwareChannels && setSoftwareChannels
                      && setSoftwareChannels(system, softwareChannels) == 0; // 实际调用 FMOD 设置混音通道

    unsigned version{};
    AdvancedSettings saved{};
    saved.size = sizeof(saved);
    bool const supported = getVersion && getVersion(system, &version) == 0 && version == 0x00020235
                        && getSettings && setSettings && getSettings(system, &saved) == 0;
    auto settings = saved;
    bool adjusted = false;
    if (supported && settings.maxFADPCMCodecs < softwareChannels) {
        settings.maxFADPCMCodecs = softwareChannels;
        adjusted = setSettings(system, &settings) == 0;
    }

    int const result = initSystem(system, maxChannels, initFlags, nullptr);
    if (result == 0) {
        int actual = -1;
        if (!getSoftwareChannels || getSoftwareChannels(system, &actual) != 0) actual = -1;
        if (supported && (adjusted || saved.maxFADPCMCodecs >= softwareChannels)) {
            logger.info("FMOD initialized with {} total channels, {} software channels, {} FADPCM codecs",
                        maxChannels, actual, settings.maxFADPCMCodecs);
        } else {
            logger.warn("FMOD initialized with {} total channels, {} software channels. FADPCM limit unchanged",
                        maxChannels, actual);
        }
        return true;
    }

    if (adjusted && setSettings(system, &saved) != 0) {
        logger.warn("Could not restore original FMOD codec settings");
    }
    if (changed && setSoftwareChannels(system, previous) != 0) {
        logger.warn("Could not restore the original FMOD software channel count");
    }
    logger.warn("FMOD init returned {}, retrying the original Minecraft initialization", result);
    return origin();
}

bool installHook() {
    if (hooked) return true;
    auto& logger = MyMod::getInstance().getSelf().getLogger();
    auto module = GetModuleHandleW(L"fmod.dll");
    if (!module || !initSignature.resolve()) {
        logger.error("Missing fmod.dll or unsupported Minecraft audio initialization code");
        return false;
    }
    // 只解析游戏现有 FMOD 运行时的公开导出内容
    initSystem = reinterpret_cast<Init>(GetProcAddress(module, "?init@System@FMOD@@QEAA?AW4FMOD_RESULT@@HIPEAX@Z"));
    if (!initSystem) {
        logger.error("FMOD System::init is unavailable");
        return false;
    }
    getSoftwareChannels = reinterpret_cast<GetSoftwareChannels>(GetProcAddress(module, "FMOD_System_GetSoftwareChannels"));
    setSoftwareChannels = reinterpret_cast<SetSoftwareChannels>(GetProcAddress(module, "FMOD_System_SetSoftwareChannels"));
    getVersion = reinterpret_cast<GetVersion>(GetProcAddress(module, "FMOD_System_GetVersion"));
    getSettings = reinterpret_cast<Advanced>(GetProcAddress(module, "FMOD_System_GetAdvancedSettings"));
    setSettings = reinterpret_cast<Advanced>(GetProcAddress(module, "FMOD_System_SetAdvancedSettings"));
    auto const status = AudioInitHook::hook();
    if (status < 0) {
        logger.error("Could not hook SoundSystemFMOD::_initSystem ({})", status);
        return false;
    }
    hooked = true;
    logger.info("Audio hook installed, waiting for Minecraft to initialize FMOD");
    return true;
}
} // namespace detail

MyMod& MyMod::getInstance() {
    static MyMod instance;
    return instance;
}

bool MyMod::load() {
    return detail::installHook();
}

bool MyMod::enable() {
    return detail::installHook();
}

bool MyMod::disable() {
    if (!detail::hooked) return true;
    if (!detail::AudioInitHook::unhook()) return false;
    detail::hooked = false;
    return true;
}

} // namespace my_mod

LL_REGISTER_MOD(my_mod::MyMod, my_mod::MyMod::getInstance());
