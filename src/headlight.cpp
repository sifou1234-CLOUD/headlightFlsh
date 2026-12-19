#include "natives.h"
#include <atomic>
#include <windows.h>

static constexpr DWORD VK_HEADLIGHT_KEY = 0x48;  // keyboard H
static constexpr DWORD VK_STEADY_KEY = 0x4A;     // keyboard J
static constexpr DWORD VK_BRAKE_KEY = 0x20;      // keyboard Space
static constexpr WORD PAD_B_BIT = 0x2000;        // XINPUT_GAMEPAD_B
static constexpr WORD PAD_A_BIT = 0x1000;        // XINPUT_GAMEPAD_A
static constexpr WORD PAD_R3_BIT = 0x0080;       // XINPUT_GAMEPAD_RIGHT_THUMB
static constexpr ULONGLONG HOLD_TOGGLE_MS = 1000; // hold this long to toggle main headlights
static constexpr ULONGLONG MIN_FLASH_MS = 150;   // minimum momentary high-beam pulse

// SET_VEHICLE_LIGHTS modes verified on build 1.0.2.1 (0 and >= 3 are rejected).
static constexpr int LIGHTS_OFF = 1;
static constexpr int LIGHTS_ON = 2;
static constexpr int HEADLIGHT_MODE_MANUAL_ON = 2;

// Keyboard handler only records input state; it never calls game natives.
static std::atomic<bool> g_kbHeld{false};
static std::atomic<bool> g_padEventHeld{false};
static std::atomic<bool> g_jHeld{false};
static std::atomic<bool> g_kbBrakeHeld{false};
static std::atomic<bool> g_phoneOpen{false};
static std::atomic<uint32_t> g_pressSeq{0};
static std::atomic<ULONGLONG> g_pressAt{0};
static std::atomic<uint32_t> g_steadyPressSeq{0};

// Script-fiber state only.
static uint32_t g_seenPress = 0;
static uint32_t g_seenSteadyPress = 0;
static bool g_r3WasDown = false;
static bool g_ignoreInput = false;
static bool g_steadyHighBeam = false;
static bool g_headlightsOn = false;
static Entity g_lightVehicle{};

static bool g_pressActive = false;
static ULONGLONG g_pressStart = 0;
static bool g_holdHandled = false;
static Entity g_pressVehicle{};

static bool g_flashActive = false;
static Entity g_flashVehicle{};
static bool g_flashRestoreOn = false;
static ULONGLONG g_flashMinEnd = 0;

static bool g_brakeActive = false;
static Entity g_brakeVehicle{};

static void RecordPress() {
    g_pressAt.store(GetTickCount64(), std::memory_order_release);
    g_pressSeq.fetch_add(1, std::memory_order_release);
}

static void OnKey(DWORD key, WORD, BYTE, BOOL, BOOL, BOOL, BOOL isUpNow) {
    if (key == VK_HEADLIGHT_KEY) {
        if (isUpNow) {
            g_kbHeld.store(false, std::memory_order_release);
            return;
        }
        bool expected = false;
        if (!g_kbHeld.compare_exchange_strong(expected, true, std::memory_order_acq_rel)) {
            return;
        }
        if (!g_phoneOpen.load(std::memory_order_acquire)) {
            RecordPress();
        }
    } else if (key == VK_GAMEPAD_B) {
        if (isUpNow) {
            g_padEventHeld.store(false, std::memory_order_release);
            return;
        }
        bool expected = false;
        if (!g_padEventHeld.compare_exchange_strong(expected, true, std::memory_order_acq_rel)) {
            return;
        }
        if (!g_phoneOpen.load(std::memory_order_acquire)) {
            RecordPress();
        }
    } else if (key == VK_STEADY_KEY) {
        if (isUpNow) {
            g_jHeld.store(false, std::memory_order_release);
            return;
        }
        bool expected = false;
        if (!g_jHeld.compare_exchange_strong(expected, true, std::memory_order_acq_rel)) {
            return;
        }
        if (!g_phoneOpen.load(std::memory_order_acquire)) {
            g_steadyPressSeq.fetch_add(1, std::memory_order_release);
        }
    } else if (key == VK_BRAKE_KEY) {
        g_kbBrakeHeld.store(!isUpNow, std::memory_order_release);
    }
}

static bool Exists(Entity ent) {
    return ent.valid() && ENTITY::DOES_ENTITY_EXIST(ent);
}

static void EnsureManualHeadlightMode(Entity veh) {
    if (!Exists(veh)) return;
    const uint32_t mode = static_cast<uint32_t>(_UNNAMED::_0x869C1F4818C690F1(veh)) & 7u;
    if (mode != HEADLIGHT_MODE_MANUAL_ON) {
        VEHICLE::_0x4F5D183C846CFE99(veh, HEADLIGHT_MODE_MANUAL_ON, 0, 0);
    }
}

static void ForceFlash(Entity veh) {
    if (!Exists(veh)) return;
    VEHICLE::SET_VEHICLE_LIGHTS(veh, LIGHTS_ON);
    VEHICLE::SET_VEHICLE_FULLBEAM(veh, TRUE);
}

static void RestoreMainLights(Entity veh, bool on) {
    if (!Exists(veh)) return;
    VEHICLE::SET_VEHICLE_FULLBEAM(veh, FALSE);
    VEHICLE::SET_VEHICLE_LIGHTS(veh, on ? LIGHTS_ON : LIGHTS_OFF);
}

static void EndFlash() {
    if (g_flashActive) {
        RestoreMainLights(g_flashVehicle, g_flashRestoreOn);
    }
    g_flashActive = false;
    g_flashVehicle = Entity{};
    g_flashMinEnd = 0;
}

static void EndBrakeLights() {
    if (g_brakeActive && Exists(g_brakeVehicle)) {
        VEHICLE::_0x50DA6AD7E0691AF6(g_brakeVehicle, FALSE);
    }
    g_brakeActive = false;
    g_brakeVehicle = Entity{};
}

static void BeginPress(Entity veh, ULONGLONG pressAt) {
    if (g_flashActive && g_flashVehicle != veh) {
        EndFlash();
    }
    g_pressActive = true;
    g_pressStart = pressAt;
    g_holdHandled = false;
    g_pressVehicle = veh;

    if (Exists(veh) && g_headlightsOn) {
        g_flashActive = true;
        g_flashVehicle = veh;
        g_flashRestoreOn = g_headlightsOn;
        g_flashMinEnd = pressAt + MIN_FLASH_MS;
        ForceFlash(veh);
    }
}

static void ApplyLightState(Entity veh) {
    if (!Exists(veh)) return;
    if (g_flashActive && g_flashVehicle == veh) {
        ForceFlash(veh);
    } else {
        VEHICLE::SET_VEHICLE_FULLBEAM(veh, FALSE);
        VEHICLE::SET_VEHICLE_LIGHTS(veh, g_headlightsOn ? LIGHTS_ON : LIGHTS_OFF);
    }
}

static void ToggleMainLights(Entity veh) {
    if (g_flashActive) {
        if (Exists(g_flashVehicle)) {
            VEHICLE::SET_VEHICLE_FULLBEAM(g_flashVehicle, FALSE);
        }
        g_flashActive = false;
        g_flashVehicle = Entity{};
        g_flashMinEnd = 0;
    }
    g_headlightsOn = !g_headlightsOn;
    if (Exists(veh)) {
        VEHICLE::SET_VEHICLE_FULLBEAM(veh, FALSE);
        VEHICLE::SET_VEHICLE_LIGHTS(veh, g_headlightsOn ? LIGHTS_ON : LIGHTS_OFF);
        showNotification(g_headlightsOn ? "Headlights ON" : "Headlights OFF");
    }
}

static void ScriptMain() {
    for (;;) {
        const ULONGLONG now = GetTickCount64();
        VhPad pad{};
        getPadState(&pad);
        const bool padB = (pad.buttons & PAD_B_BIT) != 0;
        const bool padA = (pad.buttons & PAD_A_BIT) != 0;
        const bool padR3 = (pad.buttons & PAD_R3_BIT) != 0;
        const bool r3Pressed = padR3 && !g_r3WasDown;
        g_r3WasDown = padR3;
        const bool kbH = g_kbHeld.load(std::memory_order_acquire);
        const bool kbBrake = g_kbBrakeHeld.load(std::memory_order_acquire);
        const bool brakeDown = padA || kbBrake;
        const bool downRaw = padB || kbH;

        Ped ped = PLAYER::PLAYER_PED_ID();
        Vehicle veh = PED::GET_VEHICLE_PED_IS_USING(ped, FALSE);
        const bool phoneOpen = PED::IS_PED_RUNNING_MOBILE_PHONE_TASK(ped, FALSE) != FALSE;
        g_phoneOpen.store(phoneOpen, std::memory_order_release);

        EnsureManualHeadlightMode(veh);

        if (phoneOpen) {
            if (g_flashActive) {
                EndFlash();
            }
            EndBrakeLights();
            g_pressActive = false;
            g_pressVehicle = Entity{};
            g_holdHandled = false;
            g_ignoreInput = true;
        } else if (!downRaw) {
            g_ignoreInput = false;
        }
        const bool down = !phoneOpen && !g_ignoreInput && downRaw;

        if (veh.valid() && !phoneOpen && !g_ignoreInput) {
            blockGameKey(VK_HEADLIGHT_KEY);
            blockGameKey(VK_STEADY_KEY);
        }

        if (g_lightVehicle != veh) {
            if (g_flashActive && g_flashVehicle != veh) {
                EndFlash();
            }
            EndBrakeLights();
            g_lightVehicle = veh;
            g_headlightsOn = false;
            g_steadyHighBeam = false;
        }

        if (veh.valid() && !phoneOpen) {
            if (g_brakeActive && g_brakeVehicle != veh) {
                EndBrakeLights();
            }
            if (brakeDown && !g_brakeActive && Exists(veh)) {
                g_brakeActive = true;
                g_brakeVehicle = veh;
                VEHICLE::_0x50DA6AD7E0691AF6(veh, TRUE);
            } else if (!brakeDown && g_brakeActive) {
                EndBrakeLights();
            }
        } else if (g_brakeActive) {
            EndBrakeLights();
        }

        const uint32_t steadySeq = g_steadyPressSeq.load(std::memory_order_acquire);
        const bool jPressed = (steadySeq != g_seenSteadyPress);
        if (jPressed) {
            g_seenSteadyPress = steadySeq;
        }
        if (veh.valid() && !phoneOpen) {
            if (r3Pressed) {
                g_steadyHighBeam = !g_steadyHighBeam;
            }
            if (jPressed) {
                g_steadyHighBeam = !g_steadyHighBeam;
            }
        }

        const uint32_t pressSeq = g_pressSeq.load(std::memory_order_acquire);
        const bool newPress = (pressSeq != g_seenPress);
        ULONGLONG eventAt = 0;
        if (newPress) {
            g_seenPress = pressSeq;
            eventAt = g_pressAt.load(std::memory_order_acquire);
        }
        if (!phoneOpen && !g_ignoreInput) {
            if (newPress) {
                BeginPress(veh, eventAt);
            } else if (down && !g_pressActive) {
                BeginPress(veh, now);
            }
        }

        if (g_pressActive) {
            if (down) {
                if (!g_holdHandled && g_pressVehicle.valid() && g_pressVehicle == veh) {
                    if (now - g_pressStart >= HOLD_TOGGLE_MS) {
                        g_holdHandled = true;
                        ToggleMainLights(veh);
                    } else if (g_flashActive && g_flashVehicle == veh) {
                        ForceFlash(veh);
                    }
                }
            } else {
                const bool holdWasHandled = g_holdHandled;
                g_pressActive = false;
                g_pressVehicle = Entity{};
                g_holdHandled = false;
                if (!holdWasHandled && g_flashActive && g_flashVehicle == veh &&
                    now >= g_flashMinEnd) {
                    EndFlash();
                }
            }
        } else if (g_flashActive) {
            if (g_flashVehicle == veh && Exists(veh)) {
                if (now >= g_flashMinEnd) {
                    EndFlash();
                } else {
                    ForceFlash(veh);
                }
            } else {
                EndFlash();
            }
        }

        if (g_flashActive && g_flashVehicle != veh) {
            EndFlash();
        }
        if (g_steadyHighBeam && Exists(veh)) {
            VEHICLE::SET_VEHICLE_LIGHTS(veh, 2);
            VEHICLE::SET_VEHICLE_FULLBEAM(veh, true);
        } else {
            ApplyLightState(veh);
        }

        WAIT(0);
    }
}

static void OnUnload() {
    EndFlash();
    EndBrakeLights();
}

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(module);
        scriptRegister(module, ScriptMain);
        keyboardHandlerRegister(OnKey);
        unloadHandlerRegister(module, OnUnload);
    }
    if (reason == DLL_PROCESS_DETACH) {
        keyboardHandlerUnregister(OnKey);
        scriptUnregister(module);
    }
    return TRUE;
}
