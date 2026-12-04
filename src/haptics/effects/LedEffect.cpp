#include "haptics/effects/LedEffect.h"
#include "core/MathUtil.h"

#include <algorithm>
#include <cmath>

namespace {
LedColorRgb ScaleColor(LedColorRgb c, float scale01) {
    const float k = std::clamp(scale01, 0.0f, 1.0f);
    return {
        static_cast<uint8_t>(std::lround(static_cast<float>(c.r) * k)),
        static_cast<uint8_t>(std::lround(static_cast<float>(c.g) * k)),
        static_cast<uint8_t>(std::lround(static_cast<float>(c.b) * k))
    };
}

LedColorRgb RpmBandColor(float rpm, const LedColorScheme& colors) {
    if (rpm <= 1000.0f) return colors.rpmLow;
    if (rpm <= 2000.0f) return colors.rpmMid;
    if (rpm <= 2600.0f) return colors.rpmHigh;
    return colors.rpmRedline;
}

LedColorRgb FineStrobeColor(float elapsedSec, const LedColorScheme& colors) {
    // Alternating Primary <-> Off <-> Secondary <-> Off warning strobe (560ms period, 220ms per color)
    // Shared uniformly by all ETS2 fine offences (red_signal, speeding, crash, wrong_way, etc.).
    const float cyc = std::fmod(std::max(0.0f, elapsedSec), 0.56f);
    if (cyc < 0.22f) return colors.finePrimary;
    if (cyc < 0.28f) return {0, 0, 0};
    if (cyc < 0.50f) return colors.fineSecondary;
    return {0, 0, 0};
}

LedColorRgb TollgatePattern(float elapsedSec, LedColorRgb base) {
    // Electronic toll-pass double flash + soft fade (1.6s total)
    const float t = std::max(0.0f, elapsedSec);
    if (t < 0.26f) return base;
    if (t < 0.38f) return {0, 0, 0};
    if (t < 0.68f) return base;
    const float decay = std::clamp(1.0f - (t - 0.68f) / 0.92f, 0.0f, 1.0f);
    return ScaleColor(base, decay * 0.65f);
}

LedColorRgb FerryTrainPattern(float elapsedSec, LedColorRgb base) {
    // Calm rolling maritime / rail crossing wave (2.6s total, 2 slow cycles)
    const float phase = std::max(0.0f, elapsedSec) / 1.3f;
    const float wave = 0.28f + 0.72f * (0.5f - 0.5f * std::cos(mathu::kTwoPi * phase));
    return ScaleColor(base, wave);
}

LedColorRgb JobDeliveredPattern(float elapsedSec, LedColorRgb base) {
    // Celebratory triple pulse followed by a warm triumphant fade (2.8s total)
    const float t = std::max(0.0f, elapsedSec);
    if (t < 0.18f) return base;
    if (t < 0.24f) return ScaleColor(base, 0.18f);
    if (t < 0.42f) return base;
    if (t < 0.48f) return ScaleColor(base, 0.18f);
    if (t < 0.72f) return base;
    const float decay = std::clamp(1.0f - (t - 0.72f) / 2.08f, 0.20f, 1.0f);
    return ScaleColor(base, 0.90f * decay);
}

LedColorRgb JobCancelledPattern(float elapsedSec, LedColorRgb base) {
    // Double alert pulse + fade (1.8s total)
    const float t = std::max(0.0f, elapsedSec);
    if (t < 0.28f) return base;
    if (t < 0.42f) return {0, 0, 0};
    if (t < 0.70f) return base;
    const float decay = std::clamp(1.0f - (t - 0.70f) / 1.10f, 0.0f, 1.0f);
    return ScaleColor(base, decay * 0.70f);
}

LedColorRgb SpeedLimitShortFlash(float elapsedSec, LedColorRgb base) {
    // Crisp 2-blink alert (250ms ON / 130ms OFF -> 760ms total for 2 blinks)
    const float cyc = std::fmod(std::max(0.0f, elapsedSec), 0.38f);
    return (cyc < 0.25f) ? base : LedColorRgb{0, 0, 0};
}

LedColorRgb SleepBreathingPattern(float elapsedSec, LedColorRgb base) {
    // Slow, long 3.2-second breathing sine wave
    const float phase = std::max(0.0f, elapsedSec) / 3.2f;
    const float breath = 0.08f + 0.92f * (0.5f - 0.5f * std::cos(mathu::kTwoPi * phase));
    return ScaleColor(base, breath);
}

LedColorRgb RefuelWavePattern(float elapsedSec, LedColorRgb base) {
    // Smooth liquid-flow pulse while refueling at gas stations
    const float wave = 0.45f + 0.55f * (0.5f + 0.5f * std::sin(std::max(0.0f, elapsedSec) * 5.2f));
    return ScaleColor(base, wave);
}

LedColorRgb EvaluateNotificationColor(LedEffect::NotifKind kind, float elapsedSec, const LedColorScheme& colors) {
    switch (kind) {
        case LedEffect::NotifKind::Fine:         return FineStrobeColor(elapsedSec, colors);
        case LedEffect::NotifKind::Tollgate:     return TollgatePattern(elapsedSec, colors.tollgate);
        case LedEffect::NotifKind::FerryTrain:   return FerryTrainPattern(elapsedSec, colors.ferryTrain);
        case LedEffect::NotifKind::JobDelivered: return JobDeliveredPattern(elapsedSec, colors.jobDelivered);
        case LedEffect::NotifKind::JobCancelled: return JobCancelledPattern(elapsedSec, colors.jobCancelled);
        default:                                 return {0, 0, 0};
    }
}
} // namespace

void LedEffect::Reset() {
    m_hasPrevEvents = false;
    m_prevFined = false;
    m_prevTollgate = false;
    m_prevFerry = false;
    m_prevTrain = false;
    m_prevJobDelivered = false;
    m_prevJobCancelled = false;
    m_overSpeedLatched = false;
    m_hasPrevGameTime = false;
    m_prevGameTimeMinutes = 0;
    m_prevRestStopMinutes = 0;
    m_activeNotifKind = NotifKind::None;
    m_notifFlashStart = std::chrono::steady_clock::time_point{};
    m_notifFlashEnd = std::chrono::steady_clock::time_point{};
    m_speedLimitFlashStart = std::chrono::steady_clock::time_point{};
    m_speedLimitFlashEnd = std::chrono::steady_clock::time_point{};
    m_speedLimitCooldownEnd = std::chrono::steady_clock::time_point{};
    m_sleepFlashStart = std::chrono::steady_clock::time_point{};
    m_sleepFlashEnd = std::chrono::steady_clock::time_point{};
}

bool LedEffect::IsCriticalWarning(const VehicleState& veh) {
    return veh.waterTempWarning ||
           veh.waterTemperatureC >= 100.0f ||
           veh.oilPressureWarning ||
           veh.airPressureEmergency ||
           veh.airPressureWarning ||
           (veh.wearEngine >= 0.35f);
}

void LedEffect::Apply(const VehicleState& veh,
                      const AppSettings& cfg,
                      std::chrono::steady_clock::time_point now,
                      DS5W::DS5OutputState& ioOut) {
    const float bright = mathu::Slider01(cfg.lightbarBrightness);
    ioOut.disableLeds = !cfg.enableLeds;

    // Detect ferry/train events early so a ferry time-jump doesn't masquerade as sleeping
    const bool ferryOrTrainEdge = m_hasPrevEvents &&
                                  ((veh.ferry != m_prevFerry) || (veh.train != m_prevTrain));

    // Detect in-game sleeping / resting (clock jump >= 25 min or rest-stop timer reset while stationary),
    // tracked even across ETS2's brief sleep cutscene pause so the slow breathing LED starts immediately.
    if (veh.connected && veh.sdkActive) {
        if (!m_hasPrevGameTime) {
            if (veh.gameTimeMinutes > 0 || veh.restStopMinutes != 0) {
                m_prevGameTimeMinutes = veh.gameTimeMinutes;
                m_prevRestStopMinutes = veh.restStopMinutes;
                m_hasPrevGameTime = true;
            }
        } else {
            const bool clockJump = (veh.gameTimeMinutes >= m_prevGameTimeMinutes + 25u) &&
                                   (veh.gameTimeMinutes <= m_prevGameTimeMinutes + 1440u);
            const bool restRecharged = (veh.restStopMinutes >= m_prevRestStopMinutes + 60) &&
                                       (veh.speedKmh < 2.0f);
            if ((clockJump || restRecharged) && !ferryOrTrainEdge && veh.speedKmh < 5.0f) {
                m_sleepFlashStart = now;
                m_sleepFlashEnd = now + std::chrono::milliseconds(9600);
            }
            if (veh.gameTimeMinutes > 0) {
                m_prevGameTimeMinutes = veh.gameTimeMinutes;
            }
            m_prevRestStopMinutes = veh.restStopMinutes;
        }
    }

    // When paused, in menu, or Alt+Tabbed: allow Sleep breathing LED if sleeping in foreground, otherwise show calm dim idle
    if (!veh.ActiveForHaptics()) {
        if (veh.connected) {
            m_prevFined = veh.fined;
            m_prevTollgate = veh.tollgate;
            m_prevFerry = veh.ferry;
            m_prevTrain = veh.train;
            m_prevJobDelivered = veh.jobDelivered;
            m_prevJobCancelled = veh.jobCancelled;
            m_hasPrevEvents = true;
        } else {
            Reset();
        }
        m_activeNotifKind = NotifKind::None;
        m_notifFlashEnd = std::chrono::steady_clock::time_point{};
        m_speedLimitFlashEnd = std::chrono::steady_clock::time_point{};
        ioOut.microphoneLed = DS5W::MicLed::OFF;

        if (cfg.enableLeds && veh.connected && veh.sdkActive && veh.ets2InForeground && now < m_sleepFlashEnd) {
            const float elapsed = std::chrono::duration<float>(now - m_sleepFlashStart).count();
            const LedColorRgb col = SleepBreathingPattern(elapsed, cfg.ledColors.sleep);
            ioOut.lightbar.r = static_cast<uint8_t>(col.r * bright);
            ioOut.lightbar.g = static_cast<uint8_t>(col.g * bright);
            ioOut.lightbar.b = static_cast<uint8_t>(col.b * bright);
            ioOut.playerLeds.bitmask = DS5W_OSTATE_PLAYER_LED_MIDDLE;
            return;
        }

        ioOut.playerLeds.bitmask = 0;
        if (cfg.enableLeds) {
            ioOut.lightbar.r = static_cast<uint8_t>(10.0f * bright);
            ioOut.lightbar.g = static_cast<uint8_t>(14.0f * bright);
            ioOut.lightbar.b = static_cast<uint8_t>(22.0f * bright);
        } else {
            ioOut.lightbar = {0, 0, 0};
        }
        return;
    }

    // Track each ETS2 notification event independently (`scs-telemetry.dll` toggles special_b flags via XOR `^= true`).
    // All fine offences (`red_signal`, `speeding`, `crash`, `wrong_way`, etc.) share the Fine Red-Blue strobe.
    NotifKind triggeredKind = NotifKind::None;
    int triggeredDurMs = 0;
    if (!m_hasPrevEvents) {
        m_hasPrevEvents = true;
    } else {
        const bool fineEdge = (veh.fined != m_prevFined);
        const bool tollEdge = (veh.tollgate != m_prevTollgate);
        const bool ferryEdge = (veh.ferry != m_prevFerry) || (veh.train != m_prevTrain);
        const bool deliveredEdge = (veh.jobDelivered != m_prevJobDelivered);
        const bool cancelledEdge = (veh.jobCancelled != m_prevJobCancelled);

        if (fineEdge) {
            triggeredKind = NotifKind::Fine;
            triggeredDurMs = 2800;
        } else if (deliveredEdge) {
            triggeredKind = NotifKind::JobDelivered;
            triggeredDurMs = 2800;
        } else if (ferryEdge) {
            triggeredKind = NotifKind::FerryTrain;
            triggeredDurMs = 2600;
        } else if (tollEdge) {
            triggeredKind = NotifKind::Tollgate;
            triggeredDurMs = 1600;
        } else if (cancelledEdge) {
            triggeredKind = NotifKind::JobCancelled;
            triggeredDurMs = 1800;
        }
    }

    m_prevFined = veh.fined;
    m_prevTollgate = veh.tollgate;
    m_prevFerry = veh.ferry;
    m_prevTrain = veh.train;
    m_prevJobDelivered = veh.jobDelivered;
    m_prevJobCancelled = veh.jobCancelled;

    if (cfg.enableNotificationLeds && triggeredKind != NotifKind::None) {
        const bool fineActiveNow = (m_activeNotifKind == NotifKind::Fine) && (now < m_notifFlashEnd);
        if (!fineActiveNow || triggeredKind == NotifKind::Fine) {
            m_activeNotifKind = triggeredKind;
            m_notifFlashStart = now;
            m_notifFlashEnd = now + std::chrono::milliseconds(triggeredDurMs);
        }
    }
    if (now >= m_notifFlashEnd) {
        m_activeNotifKind = NotifKind::None;
    }

    // Cancel sleep LED early if driver starts driving away
    if (veh.speedKmh > 5.0f && now < m_sleepFlashEnd) {
        m_sleepFlashEnd = std::chrono::steady_clock::time_point{};
    }

    // Track 2-blink speed limit crossing warning (with hysteresis + cooldown)
    const bool validLimit = veh.speedLimitKmh > 5.0f;
    if (cfg.enableSpeedLimitAlert && validLimit && veh.speedKmh > (veh.speedLimitKmh + 2.0f)) {
        if (!m_overSpeedLatched && now >= m_speedLimitCooldownEnd) {
            m_overSpeedLatched = true;
            m_speedLimitFlashStart = now;
            m_speedLimitFlashEnd = now + std::chrono::milliseconds(760);
            m_speedLimitCooldownEnd = now + std::chrono::seconds(10);
        }
    } else if (!validLimit || veh.speedKmh <= (veh.speedLimitKmh - 1.5f)) {
        m_overSpeedLatched = false;
    }

    const float sec = std::chrono::duration<float>(now.time_since_epoch()).count();

    if (cfg.enableLeds) {
        LedColorRgb col{};
        if (cfg.enableNotificationLeds && m_activeNotifKind != NotifKind::None && now < m_notifFlashEnd) {
            const float elapsed = std::chrono::duration<float>(now - m_notifFlashStart).count();
            col = EvaluateNotificationColor(m_activeNotifKind, elapsed, cfg.ledColors);
        } else if (now < m_sleepFlashEnd) {
            const float elapsed = std::chrono::duration<float>(now - m_sleepFlashStart).count();
            col = SleepBreathingPattern(elapsed, cfg.ledColors.sleep);
        } else if (veh.refueling) {
            col = RefuelWavePattern(sec, cfg.ledColors.refuel);
        } else if (cfg.enableSpeedLimitAlert && now < m_speedLimitFlashEnd) {
            const float elapsed = std::chrono::duration<float>(now - m_speedLimitFlashStart).count();
            col = SpeedLimitShortFlash(elapsed, cfg.ledColors.speedLimit);
        } else if (veh.blinkerLeftOn || veh.blinkerRightOn) {
            col = cfg.ledColors.blinker;
        } else {
            col = RpmBandColor(veh.rpm, cfg.ledColors);
        }

        ioOut.lightbar.r = static_cast<uint8_t>(col.r * bright);
        ioOut.lightbar.g = static_cast<uint8_t>(col.g * bright);
        ioOut.lightbar.b = static_cast<uint8_t>(col.b * bright);

        // 5-LED bottom fuel gauge (with gentle center glow during sleep)
        if (now < m_sleepFlashEnd) {
            const float elapsed = std::chrono::duration<float>(now - m_sleepFlashStart).count();
            const float phase = std::fmod(elapsed, 3.2f) / 3.2f;
            if (phase < 0.35f || phase > 0.65f) {
                ioOut.playerLeds.bitmask = DS5W_OSTATE_PLAYER_LED_MIDDLE;
            } else {
                ioOut.playerLeds.bitmask = DS5W_OSTATE_PLAYER_LED_MIDDLE_LEFT |
                                           DS5W_OSTATE_PLAYER_LED_MIDDLE |
                                           DS5W_OSTATE_PLAYER_LED_MIDDLE_RIGHT;
            }
        } else {
            const bool lowFuel = veh.fuelWarning || (veh.fuelRatio < 0.15f);
            uint8_t mask = 0;
            if (lowFuel && !veh.refueling) {
                if (std::fmod(sec * 2.5f, 1.0f) < 0.55f) {
                    mask = DS5W_OSTATE_PLAYER_LED_LEFT;
                }
            } else {
                mask |= DS5W_OSTATE_PLAYER_LED_LEFT;
                if (veh.fuelRatio >= 0.30f) mask |= DS5W_OSTATE_PLAYER_LED_MIDDLE_LEFT;
                if (veh.fuelRatio >= 0.50f) mask |= DS5W_OSTATE_PLAYER_LED_MIDDLE;
                if (veh.fuelRatio >= 0.70f) mask |= DS5W_OSTATE_PLAYER_LED_MIDDLE_RIGHT;
                if (veh.fuelRatio >= 0.85f) mask |= DS5W_OSTATE_PLAYER_LED_RIGHT;
            }
            ioOut.playerLeds.bitmask = mask;
        }
    } else {
        ioOut.lightbar = {0, 0, 0};
        ioOut.playerLeds.bitmask = 0;
    }

    // Microphone LED critical engine / coolant overheat warning
    if (cfg.enableMicWarnings && IsCriticalWarning(veh)) {
        const bool urgent = veh.waterTempWarning ||
                            veh.waterTemperatureC >= 108.0f ||
                            veh.oilPressureWarning ||
                            veh.airPressureEmergency ||
                            (veh.wearEngine >= 0.50f);
        if (urgent) {
            ioOut.microphoneLed = (std::fmod(sec * 4.0f, 1.0f) < 0.60f) ? DS5W::MicLed::ON : DS5W::MicLed::OFF;
        } else {
            ioOut.microphoneLed = DS5W::MicLed::ON;
        }
    } else {
        ioOut.microphoneLed = DS5W::MicLed::OFF;
    }
}

void LedEffect::ApplyPreview(float elapsedSec, const AppSettings& cfg, DS5W::DS5OutputState& ioOut) {
    const float bright = mathu::Slider01(cfg.lightbarBrightness);
    LedColorRgb col{};
    if (elapsedSec < 1.12f) {
        col = FineStrobeColor(elapsedSec, cfg.ledColors);
    } else if (elapsedSec < 1.75f) {
        col = TollgatePattern(elapsedSec - 1.12f, cfg.ledColors.tollgate);
    } else if (elapsedSec < 2.24f) {
        col = JobDeliveredPattern(elapsedSec - 1.75f, cfg.ledColors.jobDelivered);
    } else if (elapsedSec < 2.65f) {
        col = SpeedLimitShortFlash(elapsedSec - 2.24f, cfg.ledColors.speedLimit);
    } else if (elapsedSec < 3.05f) {
        col = cfg.ledColors.rpmLow;
    } else if (elapsedSec < 3.45f) {
        col = cfg.ledColors.rpmMid;
    } else if (elapsedSec < 3.85f) {
        col = cfg.ledColors.rpmHigh;
    } else {
        col = cfg.ledColors.rpmRedline;
    }

    ioOut.disableLeds = !cfg.enableLeds;
    ioOut.lightbar.r = static_cast<uint8_t>(col.r * bright);
    ioOut.lightbar.g = static_cast<uint8_t>(col.g * bright);
    ioOut.lightbar.b = static_cast<uint8_t>(col.b * bright);
    ioOut.microphoneLed = (std::fmod(elapsedSec * 4.0f, 1.0f) < 0.60f) ? DS5W::MicLed::ON : DS5W::MicLed::OFF;

    uint8_t mask = 0;
    if (elapsedSec < 0.7f) {
        mask = DS5W_OSTATE_PLAYER_LED_LEFT | DS5W_OSTATE_PLAYER_LED_MIDDLE_LEFT |
               DS5W_OSTATE_PLAYER_LED_MIDDLE | DS5W_OSTATE_PLAYER_LED_MIDDLE_RIGHT |
               DS5W_OSTATE_PLAYER_LED_RIGHT;
    } else if (elapsedSec < 1.4f) {
        mask = DS5W_OSTATE_PLAYER_LED_LEFT | DS5W_OSTATE_PLAYER_LED_MIDDLE_LEFT |
               DS5W_OSTATE_PLAYER_LED_MIDDLE | DS5W_OSTATE_PLAYER_LED_MIDDLE_RIGHT;
    } else if (elapsedSec < 2.1f) {
        mask = DS5W_OSTATE_PLAYER_LED_LEFT | DS5W_OSTATE_PLAYER_LED_MIDDLE_LEFT |
               DS5W_OSTATE_PLAYER_LED_MIDDLE;
    } else if (elapsedSec < 2.8f) {
        mask = DS5W_OSTATE_PLAYER_LED_LEFT | DS5W_OSTATE_PLAYER_LED_MIDDLE_LEFT;
    } else if (std::fmod(elapsedSec * 4.0f, 1.0f) < 0.55f) {
        mask = DS5W_OSTATE_PLAYER_LED_LEFT;
    }
    ioOut.playerLeds.bitmask = mask;
}

void LedEffect::ApplyRolePreview(LedColorRole role,
                                 float elapsedSec,
                                 bool solidDragPreview,
                                 const AppSettings& cfg,
                                 DS5W::DS5OutputState& ioOut) {
    const float bright = mathu::Slider01(cfg.lightbarBrightness);
    LedColorRgb col = GetLedColor(cfg.ledColors, role);

    if (!solidDragPreview) {
        switch (role) {
            case LedColorRole::Blinker:
                col = (std::fmod(std::max(0.0f, elapsedSec), 0.72f) < 0.36f) ? col : LedColorRgb{0, 0, 0};
                break;
            case LedColorRole::SpeedLimit:
                col = SpeedLimitShortFlash(elapsedSec, col);
                break;
            case LedColorRole::FinePrimary:
            case LedColorRole::FineSecondary:
                col = FineStrobeColor(elapsedSec, cfg.ledColors);
                break;
            case LedColorRole::Sleep:
                col = SleepBreathingPattern(elapsedSec, col);
                break;
            case LedColorRole::Refuel:
                col = RefuelWavePattern(elapsedSec, col);
                break;
            case LedColorRole::Tollgate:
                col = TollgatePattern(elapsedSec, col);
                break;
            case LedColorRole::FerryTrain:
                col = FerryTrainPattern(elapsedSec, col);
                break;
            case LedColorRole::JobDelivered:
                col = JobDeliveredPattern(elapsedSec, col);
                break;
            case LedColorRole::JobCancelled:
                col = JobCancelledPattern(elapsedSec, col);
                break;
            default:
                break;
        }
    }

    ioOut.disableLeds = !cfg.enableLeds;
    ioOut.lightbar.r = static_cast<uint8_t>(col.r * bright);
    ioOut.lightbar.g = static_cast<uint8_t>(col.g * bright);
    ioOut.lightbar.b = static_cast<uint8_t>(col.b * bright);
    ioOut.playerLeds.bitmask = DS5W_OSTATE_PLAYER_LED_LEFT | DS5W_OSTATE_PLAYER_LED_MIDDLE | DS5W_OSTATE_PLAYER_LED_RIGHT;
    ioOut.microphoneLed = DS5W::MicLed::OFF;
}
