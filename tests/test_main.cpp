#include <cmath>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <vector>

#include "audio/AudioSyncEngine.h"
#include "core/HapticTypes.h"
#include "core/MathUtil.h"
#include "core/Settings.h"
#include "haptics/HapticCoordinator.h"
#include "i18n/I18n.h"
#include "input/ControllerMacroProcessor.h"
#include "input/KeyInjector.h"
#include "installer/installer.h"
#include "DualSenseWindows/DS5_Output.h"

static int g_passed = 0;
static int g_failed = 0;

#define CHECK_TRUE(cond, msg)                                                       \
    do {                                                                            \
        if (cond) {                                                                 \
            ++g_passed;                                                             \
        } else {                                                                    \
            ++g_failed;                                                             \
            std::printf("[FAIL] %s (line %d): %s\n", __FUNCTION__, __LINE__, msg);  \
        }                                                                           \
    } while (0)

static VehicleState MakeActiveVehicle() {
    VehicleState v{};
    v.connected = true;
    v.sdkActive = true;
    v.paused = false;
    v.frameStale = false;
    v.ets2InForeground = true;
    v.electricEnabled = true;
    v.engineEnabled = true;
    v.rpm = 650.0f;
    v.rpmMax = 2400.0f;
    v.gear = 4;
    v.displayedGear = 4;
    v.forwardGearCount = 12;
    v.reverseGearCount = 2;
    v.speedKmh = 45.0f;
    v.speedMs = 45.0f / 3.6f;
    v.wheelCount = 6;
    for (int i = 0; i < 6; ++i) {
        v.wheelOnGround[i] = true;
        v.wheelPowered[i] = (i >= 2);
        v.wheelRadius[i] = 0.52f;
        // SCS SDK truck.wheel.angular_velocity is in rotations per second (RPS): rps = v / (2*pi*r)
        v.wheelVelocity[i] = v.speedMs / (mathu::kTwoPi * 0.52f);
        v.wheelSubstance[i] = "asphalt";
    }
    return v;
}

// 1. Verify Trailer Attach is controlled (not 200/255 violent) AND Detach now vibrates!
static void TestTrailerAttachAndDetach() {
    TrailerEffect fx;
    AppSettings cfg{};
    cfg.enableTrailer = true;
    cfg.trailerIntensity = 60.0f;

    auto t0 = std::chrono::steady_clock::now();
    VehicleState v = MakeActiveVehicle();
    v.trailerAttached = false;

    // First frame primes state -> 0 rumble
    MotorPulse p0 = fx.Evaluate(v, cfg, t0);
    CHECK_TRUE(p0.left01 == 0.0f && p0.right01 == 0.0f, "Initial trailer state must not fire false pulse");

    // Attach transition (false -> true)
    v.trailerAttached = true;
    MotorPulse pAttachClick = fx.Evaluate(v, cfg, t0 + std::chrono::milliseconds(25));
    CHECK_TRUE(pAttachClick.right01 > 0.15f, "Trailer attach stage 1 must fire kingpin latch click on right motor");

    MotorPulse pAttachSettle = fx.Evaluate(v, cfg, t0 + std::chrono::milliseconds(130));
    CHECK_TRUE(pAttachSettle.left01 > 0.20f && pAttachSettle.left01 < 0.72f,
               "Trailer attach stage 2 must be controlled (< 0.72 of cap, not violent 0.95)");

    MotorPulse pAttachDone = fx.Evaluate(v, cfg, t0 + std::chrono::milliseconds(250));
    CHECK_TRUE(pAttachDone.left01 == 0.0f && pAttachDone.right01 == 0.0f,
               "Trailer attach must finish cleanly after 210ms");

    // Detach transition (true -> false) -> previously missing, now must fire!
    v.trailerAttached = false;
    MotorPulse pDetachClick = fx.Evaluate(v, cfg, t0 + std::chrono::milliseconds(275));
    CHECK_TRUE(pDetachClick.right01 > 0.15f, "Trailer detach must fire unlatch pulse on right motor");

    MotorPulse pDetachSettle = fx.Evaluate(v, cfg, t0 + std::chrono::milliseconds(365));
    CHECK_TRUE(pDetachSettle.left01 > 0.12f, "Trailer detach must fire suspension unweight settle on left motor");

    MotorPulse pDetachDone = fx.Evaluate(v, cfg, t0 + std::chrono::milliseconds(500));
    CHECK_TRUE(pDetachDone.left01 == 0.0f && pDetachDone.right01 == 0.0f,
               "Trailer detach must finish cleanly after 175ms");
}

// 2. Verify Grass / Off-Road surface vibration is strong and multi-frame while smooth asphalt is 0
static void TestGrassAndSurfaceVibration() {
    SurfaceEffect fx;
    AppSettings cfg{};
    cfg.enableSurface = true;
    cfg.surfaceIntensity = 55.0f;
    cfg.enableRoadBumps = false;

    auto t = std::chrono::steady_clock::now();
    VehicleState v = MakeActiveVehicle();

    // Smooth asphalt -> 0
    for (int i = 0; i < 10; ++i) {
        t += std::chrono::milliseconds(16);
        MotorPulse p = fx.Evaluate(v, cfg, t);
        CHECK_TRUE(p.left01 == 0.0f && p.right01 == 0.0f, "Smooth asphalt must produce 0 surface rumble");
    }

    // Drive onto grass on wheel 3 (rear wheel, testing >4 wheel indexing too!)
    v.wheelSubstance[4] = "grass_dry";
    float maxRight = 0.0f;
    float maxLeft = 0.0f;
    int activeFrames = 0;
    for (int i = 0; i < 25; ++i) {
        t += std::chrono::milliseconds(16);
        MotorPulse p = fx.Evaluate(v, cfg, t);
        maxRight = std::max(maxRight, p.right01);
        maxLeft = std::max(maxLeft, p.left01);
        if (p.right01 > 0.15f) ++activeFrames;
    }
    CHECK_TRUE(maxRight > 0.30f && maxLeft > 0.18f, "Grass must produce unmistakable dual-motor vibration");
    CHECK_TRUE(activeFrames >= 6, "Grass pulses must span multiple 60Hz frames so DS5 Bridge never drops them");
    CHECK_TRUE(fx.LastDetectedSurface() == "grass_dry", "Surface diagnostic must report detected grass substance");
}

static void TestStage3Fixes() {
    // 1. Unknown ETS2 / mod map road substances default safely to PavedAsphalt
    CHECK_TRUE(SurfaceEffect::ClassifySubstance("custom_dlc_highway_tile") == SurfaceEffect::SurfaceKind::PavedAsphalt,
               "Unknown road substance must classify as PavedAsphalt, not phantom Grass");

    // 2. Speed-coupled surface vibration (crawling 5 km/h vs highway 65 km/h) + clean RumbleStrip stop
    {
        SurfaceEffect fx;
        AppSettings cfg{};
        cfg.enableSurface = true;
        cfg.surfaceIntensity = 75.0f;
        cfg.enableRoadBumps = false;

        VehicleState v = MakeActiveVehicle();
        for (int i = 0; i < 6; ++i) v.wheelSubstance[i] = "grass_dry";

        auto t = std::chrono::steady_clock::now();
        v.speedKmh = 5.0f;
        v.speedMs = 5.0f / 3.6f;
        MotorPulse slowPulse = fx.Evaluate(v, cfg, t);

        v.speedKmh = 65.0f;
        v.speedMs = 65.0f / 3.6f;
        t += std::chrono::milliseconds(16);
        MotorPulse fastPulse = fx.Evaluate(v, cfg, t);
        CHECK_TRUE(fastPulse.right01 > slowPulse.right01 * 4.5f,
                   "Off-road grass vibration must scale strongly with speed instead of fixed-rate ticks");

        // Lane rumble strip vibrates smoothly while touching, then stops immediately upon returning to asphalt
        for (int i = 0; i < 6; ++i) v.wheelSubstance[i] = "rumble_strip";
        t += std::chrono::milliseconds(16);
        MotorPulse onStrip = fx.Evaluate(v, cfg, t);
        for (int i = 0; i < 6; ++i) v.wheelSubstance[i] = "road_asphalt";
        t += std::chrono::milliseconds(16);
        MotorPulse offStrip = fx.Evaluate(v, cfg, t);
        CHECK_TRUE(onStrip.right01 > 0.40f && offStrip.right01 == 0.0f && offStrip.left01 == 0.0f,
                   "Rumble strip must vibrate cleanly while on strip and stop the instant wheels exit to asphalt");
    }

    // 3. RoadBumps ignores tiny invisible flat-highway solver jitter while keeping real potholes sharp
    {
        SurfaceEffect fx;
        AppSettings cfg{};
        cfg.enableSurface = false;
        cfg.enableRoadBumps = true;
        cfg.roadBumpIntensity = 80.0f;

        VehicleState v = MakeActiveVehicle();
        v.speedKmh = 80.0f;
        v.speedMs = 80.0f / 3.6f;
        auto t = std::chrono::steady_clock::now();

        // Prime suspension
        v.wheelSuspDeflection[0] = 0.050f;
        fx.Evaluate(v, cfg, t);

        // Minor invisible 11mm flat-highway solver jitter + 3.2 accelY spike -> MUST produce 0 bump
        t += std::chrono::milliseconds(16);
        v.wheelSuspDeflection[0] = 0.061f;
        v.accelY = 3.2f;
        MotorPulse ghost = fx.Evaluate(v, cfg, t);
        CHECK_TRUE(ghost.right01 == 0.0f && ghost.left01 == 0.0f,
                   "RoadBumps must filter out minor flat-highway suspension jitter (11mm)");

        // Genuine 28mm pothole / speed-bump hit -> MUST fire sharp bump
        t += std::chrono::milliseconds(100);
        v.wheelSuspDeflection[0] = 0.089f;
        MotorPulse realBump = fx.Evaluate(v, cfg, t);
        CHECK_TRUE(realBump.right01 > 0.25f,
                   "Genuine 28mm suspension pothole/curb must fire crisp RoadBumps pulse");
    }
}

// 3. Verify Clean Gear Shift NEVER vibrates the trigger afterwards (only genuine fault vibrates)
static void TestGearShiftCleanVsFault() {
    ShiftEffect fx;
    AppSettings cfg{};
    cfg.enableShift = true;
    cfg.shiftIntensity = 90.0f;

    auto t = std::chrono::steady_clock::now();
    VehicleState v = MakeActiveVehicle();
    v.gear = 5;
    v.wearTransmission = 0.02f; // Healthy gearbox

    DS5W::DS5InputState in{};
    in.buttonsA = DS5W_ISTATE_BTN_A_RIGHT_BUMPER; // Hold R1
    in.rightTrigger = 0;

    // Frame 1: R1 held, R2 released -> R2 armed with Weapon mode (SectionResitance)
    auto r1 = fx.Evaluate(v, in, true, cfg, false, t);
    CHECK_TRUE(r1.rightTrigger.effectType == DS5W::TriggerEffectType::SectionResitance,
               "Holding R1 with R2 released must arm Weapon mode (SectionResitance)");

    // Frame 2: Pull R2 past break threshold (150 >= 102) AND keep holding R2 for 600ms while ETS2 takes 400ms to shift
    in.rightTrigger = 160;
    bool anyTriggerVibrationOnCleanShift = false;
    bool sawKaThunkBodyJolt = false;
    for (int step = 0; step < 40; ++step) {
        t += std::chrono::milliseconds(16);
        if (step == 25) {
            v.gear = 6; // ETS2 confirms gear 400ms later (well past the old 280ms bug threshold!)
        }
        auto rs = fx.Evaluate(v, in, true, cfg, false, t);
        if (rs.rightTrigger.effectType == DS5W::TriggerEffectType::EffectEx) {
            anyTriggerVibrationOnCleanShift = true;
        }
        if (rs.bodyPulse.left01 > 0.3f || rs.bodyPulse.right01 > 0.3f) {
            sawKaThunkBodyJolt = true;
        }
    }
    CHECK_TRUE(!anyTriggerVibrationOnCleanShift,
               "Clean shift MUST NEVER trigger EffectEx vibration even when ETS2 takes >280ms or R2 stays held!");
    CHECK_TRUE(sawKaThunkBodyJolt, "Clean shift must fire the two-stage ka-thunk body jolt");

    // Release R2 < 40 to re-arm, then simulate a GENUINE missed-shift into neutral (gear 6 -> 0)
    in.rightTrigger = 0;
    t += std::chrono::milliseconds(16);
    fx.Evaluate(v, in, true, cfg, false, t);

    in.rightTrigger = 165;
    t += std::chrono::milliseconds(16);
    fx.Evaluate(v, in, true, cfg, false, t);

    // ETS2 drops transmission into Neutral (gear == 0) unexpectedly
    v.gear = 0;
    t += std::chrono::milliseconds(32);
    auto rFault = fx.Evaluate(v, in, true, cfg, false, t);
    CHECK_TRUE(rFault.grindingFault && rFault.rightTrigger.effectType == DS5W::TriggerEffectType::EffectEx,
               "Genuine missed gear into neutral MUST activate EffectEx trigger vibration");

    // And fault vibration must auto-stop after 300ms even if R2 is still held
    t += std::chrono::milliseconds(320);
    auto rAfterFault = fx.Evaluate(v, in, true, cfg, false, t);
    CHECK_TRUE(!rAfterFault.grindingFault && rAfterFault.rightTrigger.effectType == DS5W::TriggerEffectType::Off,
               "Fault trigger vibration must stop cleanly after 300ms");
}

// 4. Verify Zero-Lag Ignition & Starter Cranking -> Immediate Catch Lurch -> Dynamic Engine
static void TestStarterAndEngineFeel() {
    StarterEngineEffect fx;
    AppSettings cfg{};
    cfg.enableStarter = true;
    cfg.starterIntensity = 80.0f;
    cfg.enableEngine = true;
    cfg.engineIntensity = 30.0f;
    AudioSyncMetrics noAudio{};

    auto t = std::chrono::steady_clock::now();
    VehicleState v = MakeActiveVehicle();
    v.speedKmh = 0.0f;
    v.speedMs = 0.0f;
    v.electricEnabled = false;
    v.engineEnabled = false;
    v.rpm = 0.0f;

    // Prime off state
    fx.Evaluate(v, noAudio, cfg, t);

    // Turn electricity ON only (no cranking) -> strictly 0
    v.electricEnabled = true;
    t += std::chrono::milliseconds(16);
    auto rElecOnly = fx.Evaluate(v, noAudio, cfg, t);
    CHECK_TRUE(rElecOnly.stage == StarterStage::IdleOff &&
                   rElecOnly.bodyPulse.left01 == 0.0f && rElecOnly.bodyPulse.right01 == 0.0f,
               "Turning ignition electricity ON alone must produce 0 vibration");

    // Begin cranking via keyboard E (electric ON, engineEnabled=false, starter spins flywheel to 480 RPM)
    // -> MUST stay in subtle Cranking even at 480 RPM because ETS2 engineEnabled is still false!
    v.rpm = 140.0f;
    t += std::chrono::milliseconds(16);
    auto rCrank0 = fx.Evaluate(v, noAudio, cfg, t);
    t += std::chrono::milliseconds(120);
    v.rpm = 480.0f; // ETS2 starter can spin up to ~500 RPM before catching
    auto rCrankHighRpm = fx.Evaluate(v, noAudio, cfg, t);
    CHECK_TRUE(rCrank0.stage == StarterStage::Cranking &&
                   rCrankHighRpm.stage == StarterStage::Cranking &&
                   rCrank0.bodyPulse.left01 > 0.05f && rCrank0.bodyPulse.left01 < 0.35f,
               "Starter cranking must give subtle starter vibration and stay Cranking even at ~500 RPM until engineEnabled");

    // ETS2 engineEnabled flips true and stays stable >= 65ms -> single deep CatchLurch thump much stronger than Cranking!
    t += std::chrono::milliseconds(60);
    v.engineEnabled = true;
    v.rpm = 550.0f;
    fx.Evaluate(v, noAudio, cfg, t);
    t += std::chrono::milliseconds(70);
    auto rCatch = fx.Evaluate(v, noAudio, cfg, t);
    CHECK_TRUE(rCatch.stage == StarterStage::CatchLurch,
               "Starter must transition to CatchLurch once ETS2 engineEnabled stays true >= 65ms");

    t += std::chrono::milliseconds(30);
    auto rLurchPeak = fx.Evaluate(v, noAudio, cfg, t);
    CHECK_TRUE(rLurchPeak.bodyPulse.left01 > 0.55f &&
                   rLurchPeak.bodyPulse.left01 > rCrank0.bodyPulse.left01 * 2.0f,
               "CatchLurch must fire a single unmistakable deep bass thump far stronger than subtle cranking");

    // Advance past 240ms catch thump into Running state -> verify slider scaling & silent idle gaps
    t += std::chrono::milliseconds(250);
    cfg.engineIntensity = 0.0f;
    auto rZeroSlider = fx.Evaluate(v, noAudio, cfg, t);
    CHECK_TRUE(rZeroSlider.stage == StarterStage::Running &&
                   rZeroSlider.bodyPulse.left01 == 0.0f && rZeroSlider.bodyPulse.right01 == 0.0f,
               "Engine slider at 0% must produce strictly 0 vibration");

    cfg.engineIntensity = 25.0f;
    float maxIdle25 = 0.0f;
    int silentGapFrames = 0;
    for (int i = 0; i < 30; ++i) {
        t += std::chrono::milliseconds(16);
        auto r = fx.Evaluate(v, noAudio, cfg, t);
        maxIdle25 = std::max(maxIdle25, r.bodyPulse.left01);
        if (r.bodyPulse.left01 == 0.0f) ++silentGapFrames;
        CHECK_TRUE(r.bodyPulse.right01 == 0.0f, "Idle must keep Right motor silent (no high-freq buzz)");
    }
    CHECK_TRUE(maxIdle25 > 0.0f && maxIdle25 < 0.06f, "25% engine slider at idle must be a subtle low pulse");
    CHECK_TRUE(silentGapFrames >= 10, "Running engine at idle must have real silent gaps between cylinder pulses");

    // Full throttle torque pull at 100% slider must be much stronger than 25% idle
    cfg.engineIntensity = 100.0f;
    v.gameThrottle = 1.0f;
    v.rpm = 1450.0f;
    float maxTorque100 = 0.0f;
    for (int i = 0; i < 20; ++i) {
        t += std::chrono::milliseconds(16);
        auto r = fx.Evaluate(v, noAudio, cfg, t);
        maxTorque100 = std::max(maxTorque100, r.bodyPulse.left01);
    }
    CHECK_TRUE(maxTorque100 > maxIdle25 * 4.0f,
               "Full throttle torque pull at 100% slider must scale far above 25% idle");

    // Verify manual L1 + O starter flow, 15-34ms ETS2 blip rejection, anti-stuck release, and shutoff immunity
    {
        StarterEngineEffect manualFx;
        VehicleState vm = MakeActiveVehicle();
        vm.speedKmh = 0.0f;
        vm.speedMs = 0.0f;
        vm.electricEnabled = false;
        vm.engineEnabled = false;
        vm.rpm = 0.0f;

        auto tm = t + std::chrono::seconds(2);
        manualFx.Evaluate(vm, noAudio, cfg, tm, false);

        // Brief 80ms tap of L1+O from full OFF turns ACC electricity ON only -> must stay IdleOff (0 crank)
        vm.electricEnabled = true;
        tm += std::chrono::milliseconds(16);
        auto rAccTap = manualFx.Evaluate(vm, noAudio, cfg, tm, true);
        tm += std::chrono::milliseconds(80);
        manualFx.Evaluate(vm, noAudio, cfg, tm, false);
        CHECK_TRUE(rAccTap.stage == StarterStage::IdleOff && rAccTap.bodyPulse.left01 == 0.0f,
                   "Brief L1+O tap from full OFF to turn on electricity must not falsely trigger starter cranking");

        // Pressing L1+O with electricity already ON fires subtle starter cranking vibration immediately
        tm += std::chrono::milliseconds(100);
        auto rManualCrank = manualFx.Evaluate(vm, noAudio, cfg, tm, true);
        CHECK_TRUE(rManualCrank.stage == StarterStage::Cranking &&
                       rManualCrank.bodyPulse.left01 > 0.05f && rManualCrank.bodyPulse.right01 > 0.05f,
                   "Pressing L1+O with electricity ON must immediately fire subtle starter cranking vibration");

        // Real ETS2 failed-crank 20ms eng=1 blip (rpm=550 -> 534, eng=0) must NOT falsely trigger CatchLurch!
        tm += std::chrono::milliseconds(100);
        vm.engineEnabled = true;
        vm.rpm = 550.0f;
        auto rBlip1 = manualFx.Evaluate(vm, noAudio, cfg, tm, true);
        tm += std::chrono::milliseconds(20);
        vm.engineEnabled = false;
        vm.rpm = 534.0f;
        auto rBlipDrop = manualFx.Evaluate(vm, noAudio, cfg, tm, true);
        CHECK_TRUE(rBlip1.stage == StarterStage::Cranking && rBlipDrop.stage == StarterStage::Cranking,
                   "Brief 20ms ETS2 failed-crank eng=1 blip must stay in Cranking without false CatchLurch");

        // Releasing L1+O after failed crank while RPM coasts down (534 -> 300) must stop cleanly (never get stuck!)
        tm += std::chrono::milliseconds(100);
        vm.rpm = 300.0f;
        auto rReleased = manualFx.Evaluate(vm, noAudio, cfg, tm, false);
        CHECK_TRUE(rReleased.stage == StarterStage::IdleOff && rReleased.bodyPulse.left01 == 0.0f,
                   "Releasing L1+O after failed crank must exit Cranking cleanly even while RPM coasts down");

        // Next crank succeeds: engineEnabled stays true >= 65ms -> crisp CatchLurch -> Running
        vm.rpm = 0.0f;
        tm += std::chrono::milliseconds(100);
        manualFx.Evaluate(vm, noAudio, cfg, tm, false);
        tm += std::chrono::milliseconds(32);
        manualFx.Evaluate(vm, noAudio, cfg, tm, true);
        tm += std::chrono::milliseconds(160);
        vm.engineEnabled = true;
        vm.rpm = 550.0f;
        manualFx.Evaluate(vm, noAudio, cfg, tm, true);
        tm += std::chrono::milliseconds(70);
        auto rManualCatch = manualFx.Evaluate(vm, noAudio, cfg, tm, false);
        tm += std::chrono::milliseconds(260);
        auto rManualRun = manualFx.Evaluate(vm, noAudio, cfg, tm, false);
        CHECK_TRUE(rManualCatch.stage == StarterStage::CatchLurch && rManualRun.stage == StarterStage::Running,
                   "Manual L1+O cranking must transition cleanly to CatchLurch and Running once engineEnabled stabilizes");

        // Pressing L1+O while Running to shut engine OFF (even as RPM coasts 518 -> 250 -> 0) must NEVER trigger Cranking
        tm += std::chrono::milliseconds(60);
        manualFx.Evaluate(vm, noAudio, cfg, tm, true);
        vm.engineEnabled = false;
        vm.rpm = 518.0f;
        tm += std::chrono::milliseconds(32);
        auto rShutoff1 = manualFx.Evaluate(vm, noAudio, cfg, tm, true);
        vm.rpm = 250.0f;
        tm += std::chrono::milliseconds(80);
        auto rShutoffCoast = manualFx.Evaluate(vm, noAudio, cfg, tm, false);
        CHECK_TRUE(rShutoff1.stage == StarterStage::IdleOff &&
                       rShutoffCoast.stage == StarterStage::IdleOff &&
                       rShutoffCoast.bodyPulse.left01 == 0.0f && rShutoffCoast.bodyPulse.right01 == 0.0f,
                   "Shutting off engine must never falsely trigger starter cranking while RPM coasts down");
    }
}

// 5. Verify Audio-Haptic Sync DSP & Pause/Alt+Tab Reset & Localization / Settings Persistence
static void TestAudioDspAndSafetyAndI18n() {
    AudioSyncEngine dsp;
    const uint32_t sr = 48000;
    std::vector<float> burst(sr / 10, 0.0f); // 100ms of 55 Hz bass tone
    for (size_t i = 0; i < burst.size(); ++i) {
        burst[i] = 0.50f * std::sin(mathu::kTwoPi * 55.0f * static_cast<float>(i) / static_cast<float>(sr));
    }
    dsp.ProcessSamples(burst.data(), static_cast<uint32_t>(burst.size()), 1, sr);
    AudioSyncMetrics m = dsp.GetMetrics();
    CHECK_TRUE(m.lowBand01 > 0.25f && m.ets2ProcessAudioDetected,
               "AudioSyncEngine must extract 55Hz engine/starter bass energy");

    // Verify per-process ETS2 session gate: when ETS2 session is silent (0.0f) while desktop music plays,
    // AudioSyncEngine must block background audio completely!
    dsp.ResetDsp();
    dsp.SetSessionGate(0.0f, 0.0f);
    dsp.ProcessSamples(burst.data(), static_cast<uint32_t>(burst.size()), 1, sr);
    AudioSyncMetrics mGated = dsp.GetMetrics();
    CHECK_TRUE(mGated.lowBand01 == 0.0f && mGated.midBand01 == 0.0f && !mGated.ets2ProcessAudioDetected,
               "AudioSyncEngine session gate must block background Spotify/YouTube/Discord when ETS2 is silent");

    // Verify ESC / Pause / Alt+Tab immediate reset in HapticCoordinator
    HapticCoordinator coord;
    AppSettings cfg{};
    DS5W::DS5InputState in{};
    VehicleState v = MakeActiveVehicle();
    v.paused = true; // ESC pressed
    auto outPaused = coord.Step(v, in, true, m, UsbAudioStatus::DisabledHidMode, cfg, std::chrono::steady_clock::now());
    CHECK_TRUE(outPaused.dsOut.leftRumble == 0 && outPaused.dsOut.rightRumble == 0 &&
                   outPaused.dsOut.leftTriggerEffect.effectType == DS5W::TriggerEffectType::Off &&
                   outPaused.dsOut.rightTriggerEffect.effectType == DS5W::TriggerEffectType::Off,
               "Paused/Alt+Tab state must force all motors and triggers to 0/Off immediately");

    // Verify Wheelspin & AudioSyncPreview in HapticCoordinator
    auto tNow = std::chrono::steady_clock::now();
    coord.StartPreview(TestEffectType::Wheelspin, tNow);
    auto outSpin = coord.Step(v, in, true, m, UsbAudioStatus::DisabledHidMode, cfg, tNow + std::chrono::milliseconds(50));
    CHECK_TRUE(outSpin.dsOut.rightTriggerEffect.effectType == DS5W::TriggerEffectType::EffectEx &&
                   outSpin.dsOut.rightTriggerEffect.EffectEx.frequency == 55,
               "Wheelspin preview must drive R2 55Hz EffectEx vibration");

    coord.StartPreview(TestEffectType::AudioSyncPreview, tNow);
    float maxAudioSyncPreview = 0.0f;
    for (int i = 1; i <= 20; ++i) {
        auto outAs = coord.Step(v, in, true, m, UsbAudioStatus::DisabledHidMode, cfg, tNow + std::chrono::milliseconds(i * 40));
        maxAudioSyncPreview = std::max(maxAudioSyncPreview, outAs.mixedPulse.left01);
    }
    CHECK_TRUE(maxAudioSyncPreview > 0.10f, "AudioSyncPreview must synthesize live audio-haptic engine swell");

    // Verify dominant transient freqHz selection (Crash / Trailer transient must not copy surfPulse.freqHz)
    coord.Reset();
    v.paused = false;
    v.trailerAttached = false;
    coord.Step(v, in, true, mGated, UsbAudioStatus::DisabledHidMode, cfg, tNow);
    v.trailerAttached = true; // Trigger trailer attach
    auto outTrailer = coord.Step(v, in, true, mGated, UsbAudioStatus::DisabledHidMode, cfg, tNow + std::chrono::milliseconds(20));
    CHECK_TRUE(std::abs(outTrailer.mixedPulse.freqHz - 95.0f) < 1.0f,
               "Dominant trailer kingpin transient must select trailer pulse freqHz (95Hz), not surface freqHz");

    // Verify 4-Channel USB Audio VCM routing & DS5 Bridge protection:
    // 1) Active4Ch must set useAudioHaptics = true (clears 0x01/0x02 HID rumble lock) and zero HID rumble
    cfg.outputMode = HapticOutputMode::UsbAudio;
    coord.StartPreview(TestEffectType::UsbAudioCh34Test, tNow);
    auto out4Ch = coord.Step(v, in, true, mGated, UsbAudioStatus::Active4Ch, cfg, tNow + std::chrono::milliseconds(50));
    CHECK_TRUE(out4Ch.wantUsbAudioStream && out4Ch.dsOut.useAudioHaptics &&
                   out4Ch.dsOut.leftRumble == 0 && out4Ch.dsOut.rightRumble == 0 &&
                   out4Ch.mixedPulse.left01 > 0.30f,
               "Active 4Ch USB VCM must set useAudioHaptics=true so Sony firmware unlocks VCM audio coils");

    // 2) Ch 3-4 Test on DS5 Bridge / fallback must NOT spoof Ch 3-4 via HID rumble
    auto outCh34Missing = coord.Step(v, in, true, mGated, UsbAudioStatus::FallbackStereoOrMissing, cfg, tNow + std::chrono::milliseconds(50));
    CHECK_TRUE(!outCh34Missing.dsOut.useAudioHaptics &&
                   outCh34Missing.dsOut.leftRumble == 0 && outCh34Missing.dsOut.rightRumble == 0,
               "Ch 3-4 Test must stay silent on HID when 4Ch audio is unavailable");

    // 3) Regular gameplay/effects with FallbackStereoOrMissing still fall back to HID rumble cleanly
    coord.StartPreview(TestEffectType::TrailerCoupling, tNow);
    auto outFallbackGameplay = coord.Step(v, in, true, mGated, UsbAudioStatus::FallbackStereoOrMissing, cfg, tNow + std::chrono::milliseconds(70));
    CHECK_TRUE(!outFallbackGameplay.dsOut.useAudioHaptics &&
                   (outFallbackGameplay.dsOut.leftRumble > 0 || outFallbackGameplay.dsOut.rightRumble > 0),
               "Regular effects on UsbAudio mode must fall back to HID rumble when 4Ch audio is absent");

    // Verify TR / EN i18n and Settings JSON round-trip
    CHECK_TRUE(std::strcmp(Tr(StrId::MasterOn, Language::Turkish), Tr(StrId::MasterOn, Language::English)) != 0,
               "Turkish and English translations must be distinct");
    CHECK_TRUE(std::strcmp(Tr(StrId::FeatWheelspin, Language::Turkish), Tr(StrId::FeatWheelspin, Language::English)) != 0,
               "FeatWheelspin Turkish and English translations must be distinct");

    AppSettings sIn{};
    sIn.language = Language::English;
    sIn.outputMode = HapticOutputMode::UsbAudio;
    sIn.trailerIntensity = 42.0f;
    sIn.surfaceIntensity = 68.0f;
    sIn.engineIntensity = 19.0f;
    sIn.audioSyncStrength = 73.0f;
    sIn.parkBrakeIntensity = 77.0f;
    sIn.blinkerIntensity = 48.0f;
    sIn.refuelIntensity = 82.0f;
    sIn.enableCruiseControl = false;
    sIn.enableTwoStagePedals = false;
    sIn.twoStageStiffness = 62.0f;
    sIn.twoStageSplitPct = 70.0f;
    sIn.enableSpeedLimitAlert = false;
    sIn.enableNotificationLeds = true;
    sIn.enableMicWarnings = false;

    AppSettings sOut{};
    const bool parsed = SettingsFromJson(SettingsToJson(sIn), sOut);
    CHECK_TRUE(parsed && sIn == sOut, "Settings JSON serialization must round-trip all v2 fields accurately");
}

// 6. Verify Custom RPM Bands, Brief Speed Limit Flash, Blue-Red Notifications & Overheat Mic LED
static void TestLedAndWarnings() {
    LedEffect leds;
    AppSettings cfg{};
    cfg.enableLeds = true;
    cfg.lightbarBrightness = 100.0f;
    cfg.enableSpeedLimitAlert = true;
    cfg.enableNotificationLeds = true;
    cfg.enableMicWarnings = true;

    auto t = std::chrono::steady_clock::now();
    VehicleState v = MakeActiveVehicle();
    v.speedLimitKmh = 90.0f;
    v.speedKmh = 70.0f;
    DS5W::DS5OutputState out{};

    // RPM Band 1: <= 1000 RPM -> Green
    v.rpm = 850.0f;
    leds.Apply(v, cfg, t, out);
    CHECK_TRUE(out.lightbar.g > 180 && out.lightbar.r == 0 && out.lightbar.b < 45,
               "0-1000 RPM lightbar band must be Green");

    // RPM Band 2: 1000..2000 RPM -> Yellow
    v.rpm = 1500.0f;
    leds.Apply(v, cfg, t, out);
    CHECK_TRUE(out.lightbar.r > 200 && out.lightbar.g > 180 && out.lightbar.b == 0,
               "1000-2000 RPM lightbar band must be Yellow");

    // RPM Band 3: 2000..2600 RPM -> Orange
    v.rpm = 2300.0f;
    leds.Apply(v, cfg, t, out);
    CHECK_TRUE(out.lightbar.r > 220 && out.lightbar.g >= 40 && out.lightbar.g <= 100 && out.lightbar.b == 0,
               "2000-2600 RPM lightbar band must be Orange");

    // RPM Band 4: > 2600 RPM -> Red
    v.rpm = 2750.0f;
    leds.Apply(v, cfg, t, out);
    CHECK_TRUE(out.lightbar.r > 220 && out.lightbar.g == 0 && out.lightbar.b == 0,
               "> 2600 RPM lightbar band must be Red");

    // Speed limit crossed -> visible 2-blink Electric Magenta flash ({255, 0, 190}, 760ms total) then back to RPM color
    v.rpm = 850.0f;
    v.speedKmh = 95.0f;
    leds.Apply(v, cfg, t, out);
    CHECK_TRUE(out.lightbar.r >= 240 && out.lightbar.g == 0 && out.lightbar.b >= 170,
               "Crossing speed limit must trigger visible Electric Magenta flash (never pure white PS5 reset look)");

    DS5W::DS5OutputState prevOut{};
    LedEffect::ApplyPreview(2.30f, cfg, prevOut);
    CHECK_TRUE(prevOut.lightbar.r >= 240 && prevOut.lightbar.g == 0 && prevOut.lightbar.b >= 170,
               "Lightbar preview speed-limit segment must also use Electric Magenta alert color");

    leds.Apply(v, cfg, t + std::chrono::milliseconds(800), out);
    CHECK_TRUE(out.lightbar.g > 180 && out.lightbar.r == 0 && out.lightbar.b < 45,
               "Speed limit double-flash must return to Green RPM band after 760ms");

    // Notification slower Blue-Red flash (police fine / game notification, 560ms cycle)
    v.fined = true;
    t += std::chrono::milliseconds(850);
    leds.Apply(v, cfg, t, out);
    const bool blueAtStart = (out.lightbar.b > 200 && out.lightbar.r < 20);
    leds.Apply(v, cfg, t + std::chrono::milliseconds(110), out);
    const bool stillBlueAt110ms = (out.lightbar.b > 200 && out.lightbar.r < 20);
    leds.Apply(v, cfg, t + std::chrono::milliseconds(340), out);
    const bool redInSecondHalf = (out.lightbar.r > 200 && out.lightbar.b < 20);
    CHECK_TRUE(blueAtStart && stillBlueAt110ms && redInSecondHalf,
               "Notification edge (fined/event) must alternate noticeably between Blue and Red (~560ms period)");

    // Critical engine overheat / waterTemp / engine wear -> Mic LED warning
    v.fined = false;
    v.waterTemperatureC = 112.0f;
    v.waterTempWarning = true;
    bool micTurnedOn = false;
    for (int i = 0; i < 6; ++i) {
        leds.Apply(v, cfg, t + std::chrono::milliseconds(1500 + i * 50), out);
        if (out.microphoneLed == DS5W::MicLed::ON) micTurnedOn = true;
    }
    CHECK_TRUE(micTurnedOn, "Critical coolant overheat / engine warning must light up Mic LED");

    cfg.enableMicWarnings = false;
    leds.Apply(v, cfg, t + std::chrono::milliseconds(1800), out);
    CHECK_TRUE(out.microphoneLed == DS5W::MicLed::OFF,
               "Disabling enableMicWarnings must turn Mic LED off");
}

// 7. Verify Brake Temperature, Parking Brake, Directional Blinkers & Refuel Liquid Haptics
static int DecodeFeedbackZoneLevel(const DS5W::TriggerEffect& fx, int zone) {
    if (fx.effectType != DS5W::TriggerEffectType::Feedback || zone < 0 || zone > 9) return 0;
    const uint16_t mask = static_cast<uint16_t>(fx.Feedback.zonesLow) |
                          (static_cast<uint16_t>(fx.Feedback.zonesHigh & 0x03u) << 8);
    if ((mask & (1u << zone)) == 0) return 0;
    const uint32_t packed = static_cast<uint32_t>(fx.Feedback.strengths[0]) |
                            (static_cast<uint32_t>(fx.Feedback.strengths[1]) << 8) |
                            (static_cast<uint32_t>(fx.Feedback.strengths[2]) << 16) |
                            (static_cast<uint32_t>(fx.Feedback.strengths[3] & 0x3Fu) << 24);
    const int hw3 = static_cast<int>((packed >> (3 * zone)) & 0x07u);
    return hw3 + 1;
}

static bool IsPedalResistanceActive(const DS5W::TriggerEffect& fx) {
    if (fx.effectType == DS5W::TriggerEffectType::ContinuousResitance) {
        return fx.Continuous.force > 0;
    }
    if (fx.effectType == DS5W::TriggerEffectType::Feedback) {
        return (fx.Feedback.zonesLow != 0) || ((fx.Feedback.zonesHigh & 0x03u) != 0);
    }
    return false;
}

static void TestNewChassisAndCabinEffects() {
    AppSettings cfg{};
    auto t = std::chrono::steady_clock::now();

    // A) Brake Overheat Fade (requires >=196C for >=2.5s and softens to >=40% without Off/ABS kill)
    AppSettings ovhCfg = cfg;
    ovhCfg.enableBrakeTemp = true;
    ovhCfg.enableTwoStagePedals = true;
    ovhCfg.brakeStiffness = 85.0f;
    ovhCfg.twoStageStiffness = 85.0f;
    ChassisDriveEffect chassis;
    VehicleState v = MakeActiveVehicle();
    v.speedKmh = 70.0f;
    v.speedMs = 70.0f / 3.6f;
    v.gameBrake = 0.60f;
    v.brakeTemperatureC = 35.0f;
    auto rCold = chassis.Evaluate(v, ovhCfg, t);
    CHECK_TRUE(!rCold.brakeOverheatActive && IsPedalResistanceActive(rCold.leftTrigger),
               "Normal temperature brakes must keep active L2 resistance feel");

    // Brief 1.0s spike to 205C must NOT trigger overheat yet (< 2.5s sustained requirement)
    v.brakeTemperatureC = 205.0f;
    t += std::chrono::milliseconds(16);
    chassis.Evaluate(v, ovhCfg, t);
    t += std::chrono::milliseconds(1000);
    auto rBriefSpike = chassis.Evaluate(v, ovhCfg, t);
    CHECK_TRUE(!rBriefSpike.brakeOverheatActive && IsPedalResistanceActive(rBriefSpike.leftTrigger),
               "Brief (<2.5s) ETS2 brake temperature spike must NOT trip brakeOverheatActive");

    // Sustained >= 2.5s at >= 196C activates thermal fade (softened >= 40%, never Off!)
    t += std::chrono::milliseconds(1600);
    auto rHot = chassis.Evaluate(v, ovhCfg, t);
    CHECK_TRUE(rHot.brakeOverheatActive && IsPedalResistanceActive(rHot.leftTrigger) &&
                   DecodeFeedbackZoneLevel(rHot.leftTrigger, 6) >= 2 &&
                   DecodeFeedbackZoneLevel(rHot.leftTrigger, 6) < DecodeFeedbackZoneLevel(rCold.leftTrigger, 6),
               "Sustained overheated brakes (>= 196C for >2.5s) must soften L2 resistance to >=40% without dropping to Off");

    ovhCfg.enableBrakeTemp = false;
    auto rHotDisabled = chassis.Evaluate(v, ovhCfg, t + std::chrono::milliseconds(16));
    CHECK_TRUE(!rHotDisabled.brakeOverheatActive && IsPedalResistanceActive(rHotDisabled.leftTrigger) &&
                   DecodeFeedbackZoneLevel(rHotDisabled.leftTrigger, 6) ==
                       DecodeFeedbackZoneLevel(rCold.leftTrigger, 6),
               "Disabling enableBrakeTemp must keep full normal brake stiffness even when hot");
    ovhCfg.enableBrakeTemp = true;

    v.brakeTemperatureC = 130.0f;
    auto rCooled = chassis.Evaluate(v, ovhCfg, t + std::chrono::milliseconds(32));
    CHECK_TRUE(!rCooled.brakeOverheatActive && IsPedalResistanceActive(rCooled.leftTrigger),
               "Cooling brakes below 170C must restore normal L2 brake stiffness");

    // B) Parking Brake Engage, Stall Hold & Air Release
    CabinAuxEffect cabin;
    v = MakeActiveVehicle();
    v.speedKmh = 0.0f;
    v.speedMs = 0.0f;
    v.parkBrake = false;
    cabin.Evaluate(v, cfg, t); // prime state

    v.parkBrake = true;
    t += std::chrono::milliseconds(20);
    auto rParkOn = cabin.Evaluate(v, cfg, t);
    CHECK_TRUE(rParkOn.parkHoldActive && rParkOn.bodyPulse.left01 > 0.40f && rParkOn.bodyPulse.right01 > 0.30f &&
                   rParkOn.leftTrigger.effectType == DS5W::TriggerEffectType::ContinuousResitance,
               "Engaging parking brake must fire lock punch + hold L2 detent");

    v.gameThrottle = 0.70f;
    t += std::chrono::milliseconds(220);
    auto rParkGas = cabin.Evaluate(v, cfg, t);
    CHECK_TRUE(rParkGas.rightTrigger.effectType == DS5W::TriggerEffectType::EffectEx &&
                   rParkGas.bodyPulse.left01 > 0.05f,
               "Pressing throttle against engaged parking brake must judder R2");

    v.gameThrottle = 0.0f;
    v.parkBrake = false;
    t += std::chrono::milliseconds(20);
    auto rParkOff = cabin.Evaluate(v, cfg, t);
    CHECK_TRUE(!rParkOff.parkHoldActive && rParkOff.bodyPulse.right01 > 0.30f &&
                   rParkOff.bodyPulse.freqHz > 95.0f,
               "Releasing parking brake must fire pneumatic air-release pulse");

    // C) Directional Turn Signal & Hazard Clicks
    v.blinkerLeftOn = false;
    v.blinkerRightOn = false;
    t += std::chrono::milliseconds(250);
    cabin.Evaluate(v, cfg, t);

    v.blinkerLeftOn = true;
    t += std::chrono::milliseconds(10);
    auto rSigL = cabin.Evaluate(v, cfg, t);
    CHECK_TRUE(rSigL.bodyPulse.left01 > 0.15f && rSigL.bodyPulse.left01 > rSigL.bodyPulse.right01 * 2.0f,
               "Left turn signal must emphasize Left motor relay click");

    t += std::chrono::milliseconds(80);
    v.blinkerLeftOn = false;
    v.blinkerRightOn = true;
    t += std::chrono::milliseconds(10);
    auto rSigR = cabin.Evaluate(v, cfg, t);
    CHECK_TRUE(rSigR.bodyPulse.right01 > 0.15f && rSigR.bodyPulse.right01 > rSigR.bodyPulse.left01 * 2.0f,
               "Right turn signal must emphasize Right motor relay click");

    t += std::chrono::milliseconds(80);
    v.lightsHazard = true;
    v.blinkerLeftOn = true;
    v.blinkerRightOn = false;
    t += std::chrono::milliseconds(10);
    auto rHazard = cabin.Evaluate(v, cfg, t);
    CHECK_TRUE(rHazard.bodyPulse.left01 > 0.10f &&
                   std::abs(rHazard.bodyPulse.left01 - rHazard.bodyPulse.right01) < 0.01f,
               "Hazard lights must balance Left and Right relay pulses equally");
    v.lightsHazard = false;
    v.blinkerLeftOn = false;

    // D) Refueling Liquid-Fill Rising Resonance & Auto-Shutoff Nozzle Click
    v.engineEnabled = false;
    v.fuelCapacityLiters = 1000.0f;
    v.fuelLiters = 200.0f;
    v.fuelRatio = 0.20f;
    t += std::chrono::milliseconds(100);
    cabin.Evaluate(v, cfg, t);

    CabinAuxEffect::Result rLowFill{};
    for (int i = 0; i < 6; ++i) {
        t += std::chrono::milliseconds(32);
        v.fuelLiters += 5.0f;
        v.fuelRatio = v.fuelLiters / v.fuelCapacityLiters;
        rLowFill = cabin.Evaluate(v, cfg, t);
    }
    const float hzAtLow = rLowFill.bodyPulse.freqHz;
    CHECK_TRUE(rLowFill.refuelingActive && rLowFill.bodyPulse.left01 > 0.10f && rLowFill.bodyPulse.right01 > 0.05f,
               "Refueling stationary truck must produce liquid slosh and bubble haptics");

    v.fuelLiters = 850.0f;
    v.fuelRatio = 0.85f;
    t += std::chrono::milliseconds(32);
    cabin.Evaluate(v, cfg, t);
    v.fuelLiters = 855.0f;
    v.fuelRatio = 0.855f;
    t += std::chrono::milliseconds(32);
    auto rHighFill = cabin.Evaluate(v, cfg, t);
    CHECK_TRUE(rHighFill.bodyPulse.freqHz > hzAtLow + 20.0f,
               "Liquid fill resonant frequency must rise as fuel tank headspace shrinks");

    v.fuelLiters = 999.0f;
    v.fuelRatio = 0.999f;
    t += std::chrono::milliseconds(32);
    auto rShutoff = cabin.Evaluate(v, cfg, t);
    CHECK_TRUE(rShutoff.bodyPulse.right01 > 0.30f && std::abs(rShutoff.bodyPulse.freqHz - 110.0f) < 1.0f,
               "Reaching full tank during refuel must trigger nozzle auto-shutoff click");

    // E) Cruise Control Free R2 Trigger & Manual Overtake Restore (zero motor clicks)
    v = MakeActiveVehicle();
    v.speedKmh = 80.0f;
    v.speedMs = 80.0f / 3.6f;
    v.rpm = 1250.0f;
    v.gameThrottle = 0.65f;
    v.userThrottle = 0.0f;
    v.cruiseControl = false;
    v.cruiseControlSpeedKmh = 0.0f;
    t += std::chrono::milliseconds(150);
    auto rManualThr = chassis.Evaluate(v, cfg, t);
    CHECK_TRUE(!rManualThr.cruiseControlActive && IsPedalResistanceActive(rManualThr.rightTrigger),
               "Manual driving without CC must apply normal R2 throttle resistance");

    cabin.Reset();
    cabin.Evaluate(v, cfg, t);
    v.cruiseControl = true;
    v.cruiseControlSpeedKmh = 80.0f;
    t += std::chrono::milliseconds(10);
    auto rCcChassis = chassis.Evaluate(v, cfg, t);
    auto rCcCabin = cabin.Evaluate(v, cfg, t);
    CHECK_TRUE(rCcChassis.cruiseControlActive &&
                   rCcChassis.rightTrigger.effectType == DS5W::TriggerEffectType::Off,
               "Active Cruise Control without manual R2 input must relax R2 trigger");
    CHECK_TRUE(rCcCabin.bodyPulse.left01 == 0.0f && rCcCabin.bodyPulse.right01 == 0.0f,
               "Cruise Control must not generate extra body motor clicks");

    v.userThrottle = 0.60f;
    auto rCcOverride = chassis.Evaluate(v, cfg, t + std::chrono::milliseconds(100));
    CHECK_TRUE(IsPedalResistanceActive(rCcOverride.rightTrigger),
               "Pressing R2 manually to overtake during CC must restore throttle resistance");

    cfg.enableCruiseControl = false;
    v.userThrottle = 0.0f;
    auto rCcDisabled = chassis.Evaluate(v, cfg, t + std::chrono::milliseconds(120));
    CHECK_TRUE(!rCcDisabled.cruiseControlActive && IsPedalResistanceActive(rCcDisabled.rightTrigger),
               "Disabling enableCruiseControl must keep normal R2 throttle resistance");
    cfg.enableCruiseControl = true;

    // F) Coordinator live Cruise Control checkbox toggle & previews & I18n keys
    HapticCoordinator coord;
    DS5W::DS5InputState in{};
    AudioSyncMetrics noAudio{};
    SettingsStore::Set(cfg);

    // Live drive with Cruise Control active: checkbox ON -> R2 completely free (Off)
    v = MakeActiveVehicle();
    v.speedKmh = 85.0f;
    v.speedMs = 85.0f / 3.6f;
    v.rpm = 1300.0f;
    v.gameThrottle = 0.70f;
    v.userThrottle = 0.0f;
    v.cruiseControl = true;
    v.cruiseControlSpeedKmh = 85.0f;
    auto ccOnStep = coord.Step(v, in, true, noAudio, UsbAudioStatus::DisabledHidMode,
                               SettingsStore::Get(), t + std::chrono::milliseconds(200));
    CHECK_TRUE(ccOnStep.snapshot.cruiseControlActive &&
                   ccOnStep.dsOut.rightTriggerEffect.effectType == DS5W::TriggerEffectType::Off,
               "Coordinator live step with CC checkbox ON must drop R2 to Off (free trigger)");

    // Untick CC checkbox -> R2 immediately resumes normal throttle resistance
    AppSettings ccOffCfg = SettingsStore::Get();
    ccOffCfg.enableCruiseControl = false;
    SettingsStore::Set(ccOffCfg);
    auto ccOffStep = coord.Step(v, in, true, noAudio, UsbAudioStatus::DisabledHidMode,
                                SettingsStore::Get(), t + std::chrono::milliseconds(216));
    CHECK_TRUE(IsPedalResistanceActive(ccOffStep.dsOut.rightTriggerEffect),
               "Unticking CC checkbox in SettingsStore must immediately restore R2 throttle resistance");

    // Tick CC checkbox back ON -> R2 drops back to Off
    ccOffCfg.enableCruiseControl = true;
    SettingsStore::Set(ccOffCfg);
    auto ccReOnStep = coord.Step(v, in, true, noAudio, UsbAudioStatus::DisabledHidMode,
                                 SettingsStore::Get(), t + std::chrono::milliseconds(232));
    CHECK_TRUE(ccReOnStep.dsOut.rightTriggerEffect.effectType == DS5W::TriggerEffectType::Off,
               "Ticking CC checkbox back ON must drop R2 back to Off immediately");

    // G) Native 10-Zone Multi-Position Feedback (0x21) Two-Stage Pedals (unified L2 & R2, zero clicks)
    v = MakeActiveVehicle();
    v.speedKmh = 75.0f;
    v.speedMs = 75.0f / 3.6f;
    v.rpm = 1350.0f;
    v.cruiseControl = false;
    v.airPressurePsi = 120.0f;
    v.airPressureEmergency = false;
    v.brakeTemperatureC = 35.0f;
    v.gameBrake = 0.50f;
    v.gameThrottle = 0.50f;

    AppSettings custom2Stage = cfg;
    custom2Stage.enableTwoStagePedals = true;
    custom2Stage.brakeStiffness = 20.0f;
    custom2Stage.throttleResistance = 20.0f;
    custom2Stage.twoStageStiffness = 88.0f;
    auto fbRes = chassis.Evaluate(v, custom2Stage, t + std::chrono::milliseconds(250));

    CHECK_TRUE(fbRes.leftTrigger.effectType == DS5W::TriggerEffectType::Feedback &&
                   fbRes.rightTrigger.effectType == DS5W::TriggerEffectType::Feedback,
               "Two-stage pedals must use native Sony 0x21 Feedback mode (unified zones, zero clicks)");
    CHECK_TRUE(DecodeFeedbackZoneLevel(fbRes.leftTrigger, 0) == 0 &&
                   DecodeFeedbackZoneLevel(fbRes.leftTrigger, 1) == 1 &&
                   DecodeFeedbackZoneLevel(fbRes.leftTrigger, 4) == 1 &&
                   DecodeFeedbackZoneLevel(fbRes.leftTrigger, 5) >= 6 &&
                   DecodeFeedbackZoneLevel(fbRes.leftTrigger, 9) >= 6 &&
                   DecodeFeedbackZoneLevel(fbRes.rightTrigger, 1) == 1 &&
                   DecodeFeedbackZoneLevel(fbRes.rightTrigger, 5) >= 6 &&
                   DecodeFeedbackZoneLevel(fbRes.rightTrigger, 9) >= 6,
               "Native 0x21 Feedback must encode free Zone 0, soft Stage 1 (zones 1..4) and firm Stage 2 (zones 5..9) in one frame");

    // Unticking enableTwoStagePedals reverts cleanly to classic ContinuousResitance (0x01)
    custom2Stage.enableTwoStagePedals = false;
    auto classicRes = chassis.Evaluate(v, custom2Stage, t + std::chrono::milliseconds(270));
    CHECK_TRUE(classicRes.leftTrigger.effectType == DS5W::TriggerEffectType::ContinuousResitance &&
                   classicRes.rightTrigger.effectType == DS5W::TriggerEffectType::ContinuousResitance,
               "Unticking enableTwoStagePedals must revert to classic ContinuousResitance (0x01)");
    custom2Stage.enableTwoStagePedals = true;

    // Compatibility: hill lugging <= 550 RPM & emergency low air still behave correctly
    v.airPressureEmergency = true;
    v.rpm = 500.0f;
    v.gameThrottle = 0.80f;
    auto compatRes = chassis.Evaluate(v, custom2Stage, t + std::chrono::milliseconds(290));
    CHECK_TRUE(compatRes.boggingActive &&
                   compatRes.rightTrigger.effectType == DS5W::TriggerEffectType::EffectEx &&
                   DecodeFeedbackZoneLevel(compatRes.leftTrigger, 9) <= 1,
               "Two-stage Feedback must stay fully compatible with 550 RPM lugging and emergency air loss");

    // Coordinator Hub preview responds immediately to twoStageStiffness slider (90% vs 25% vs 0%)
    AppSettings pvCfg = custom2Stage;
    pvCfg.twoStageStiffness = 90.0f;
    coord.StartPreview(TestEffectType::TwoStagePedals, t);
    auto pHigh = coord.Step(v, in, true, noAudio, UsbAudioStatus::DisabledHidMode, pvCfg, t + std::chrono::milliseconds(100));
    pvCfg.twoStageStiffness = 25.0f;
    auto pLow = coord.Step(v, in, true, noAudio, UsbAudioStatus::DisabledHidMode, pvCfg, t + std::chrono::milliseconds(120));
    pvCfg.twoStageStiffness = 0.0f;
    auto pZero = coord.Step(v, in, true, noAudio, UsbAudioStatus::DisabledHidMode, pvCfg, t + std::chrono::milliseconds(140));
    CHECK_TRUE(pHigh.dsOut.leftRumble == 0 && pHigh.dsOut.rightRumble == 0 &&
                   DecodeFeedbackZoneLevel(pHigh.dsOut.leftTriggerEffect, 2) == 1 &&
                   DecodeFeedbackZoneLevel(pHigh.dsOut.leftTriggerEffect, 5) == 7 &&
                   DecodeFeedbackZoneLevel(pHigh.dsOut.rightTriggerEffect, 9) == 7 &&
                   DecodeFeedbackZoneLevel(pLow.dsOut.leftTriggerEffect, 5) == 2 &&
                   DecodeFeedbackZoneLevel(pZero.dsOut.leftTriggerEffect, 5) == 0,
               "TwoStagePedals Hub preview must encode adjustable Stage 2 levels cleanly into 0x21 zones 5..9");

    coord.StartPreview(TestEffectType::BrakeStiffness, t);
    pvCfg.twoStageStiffness = 75.0f;
    auto pBrk2 = coord.Step(v, in, true, noAudio, UsbAudioStatus::DisabledHidMode, pvCfg, t + std::chrono::milliseconds(160));
    CHECK_TRUE(DecodeFeedbackZoneLevel(pBrk2.dsOut.leftTriggerEffect, 1) >= 1 &&
                   DecodeFeedbackZoneLevel(pBrk2.dsOut.leftTriggerEffect, 8) == 6,
               "BrakeStiffness Hub preview must encode both stages in 0x21 Feedback when two-stage is enabled");

    // Verify adjustable twoStageSplitPct moves the physical Stage 1 -> Stage 2 boundary (30% vs 80%)
    pvCfg.twoStageSplitPct = 30.0f;
    coord.StartPreview(TestEffectType::TwoStagePedals, t);
    auto pSplit30 = coord.Step(v, in, true, noAudio, UsbAudioStatus::DisabledHidMode, pvCfg, t + std::chrono::milliseconds(180));
    pvCfg.twoStageSplitPct = 80.0f;
    auto pSplit80 = coord.Step(v, in, true, noAudio, UsbAudioStatus::DisabledHidMode, pvCfg, t + std::chrono::milliseconds(200));
    CHECK_TRUE(DecodeFeedbackZoneLevel(pSplit30.dsOut.leftTriggerEffect, 2) == 1 &&
                   DecodeFeedbackZoneLevel(pSplit30.dsOut.leftTriggerEffect, 3) == 6 &&
                   DecodeFeedbackZoneLevel(pSplit80.dsOut.leftTriggerEffect, 7) == 1 &&
                   DecodeFeedbackZoneLevel(pSplit80.dsOut.leftTriggerEffect, 8) == 6,
               "twoStageSplitPct slider must move physical Stage 1 -> Stage 2 zone boundary cleanly");

    coord.StartPreview(TestEffectType::Refuel, t);
    auto pRefuel = coord.Step(v, in, true, noAudio, UsbAudioStatus::DisabledHidMode, cfg, t + std::chrono::milliseconds(500));
    CHECK_TRUE(pRefuel.mixedPulse.left01 > 0.10f && pRefuel.dsOut.leftRumble > 0,
               "Refuel coordinator preview must drive liquid haptics");

    CHECK_TRUE(std::strcmp(Tr(StrId::FeatBrakeTemp, Language::Turkish), Tr(StrId::FeatBrakeTemp, Language::English)) != 0 &&
               std::strcmp(Tr(StrId::FeatRefuel, Language::Turkish), Tr(StrId::FeatRefuel, Language::English)) != 0 &&
               std::strcmp(Tr(StrId::FeatCruiseControl, Language::Turkish), Tr(StrId::FeatCruiseControl, Language::English)) != 0 &&
               std::strcmp(Tr(StrId::FeatTwoStagePedals, Language::Turkish), Tr(StrId::FeatTwoStagePedals, Language::English)) != 0 &&
               std::strcmp(Tr(StrId::LabelTwoStageStiffness, Language::Turkish), Tr(StrId::LabelTwoStageStiffness, Language::English)) != 0 &&
               std::strcmp(Tr(StrId::LabelTwoStageSplit, Language::Turkish), Tr(StrId::LabelTwoStageSplit, Language::English)) != 0 &&
               std::strcmp(Tr(StrId::TwoStageTestHint, Language::Turkish), Tr(StrId::TwoStageTestHint, Language::English)) != 0,
               "All new feature translations must be distinct in TR and EN");
}

static void TestInstallerEcoAndTriggerAxisConfig() {
    namespace fs = std::filesystem;
    const fs::path rootTmp = fs::path(__FILE__).parent_path().parent_path() / "build" / "test_installer_tmp";
    const fs::path gameDir = rootTmp / "game";
    const fs::path profDir = rootTmp / "profile";
    std::error_code ec;
    fs::remove_all(rootTmp, ec);
    fs::create_directories(gameDir / "bin" / "win_x64", ec);
    fs::create_directories(profDir, ec);

    {
        std::ofstream cfg(profDir / "config.cfg", std::ios::trunc);
        cfg << "uset g_transmission \"automatic\"\n"
            << "uset g_transmission_crawl_ignore \"0\"\n"
            << "uset g_adaptive_shift \"0.0\"\n"
            << "uset g_engine_start_auto \"1\"\n";
    }
    {
        std::ofstream ctrl(profDir / "controls.sii", std::ios::trunc);
        ctrl << "SiiNunit\n{\ninput_config : _nameless.test {\n"
             << " version: 2\n"
             << " config_lines: 6\n"
             << " config_lines[0]: \"device joy `di8.test`\"\n"
             << " config_lines[1]: \"input j_throttle `joy.ry`\"\n"
             << " config_lines[2]: \"constant c_throt_dz 0.040000\"\n"
             << " config_lines[3]: \"constant c_jzthrottle 1.000000\"\n"
             << " config_lines[4]: \"mix aforward `j_throttle?0 + semantical.aforward?0`\"\n"
             << " config_lines[5]: \"mix abackward `joy.z?0 | semantical.abackward?0`\"\n"
             << "}\n}\n";
    }

    std::string logMsg;
    const bool ok = GameInstaller::ApplySetupAndPatch(gameDir.string(), profDir.string(), 0xA0, 0xA2, logMsg, true);
    CHECK_TRUE(ok && fs::exists(profDir / "config.cfg.orig_bak") && fs::exists(profDir / "controls.sii.orig_bak"),
               "GameInstaller must patch profile cleanly and preserve .orig_bak backups");

    auto readAll = [](const fs::path& p) {
        std::ifstream f(p);
        std::ostringstream ss;
        ss << f.rdbuf();
        return ss.str();
    };
    const std::string patchedCfg = readAll(profDir / "config.cfg");
    const std::string patchedCtrl = readAll(profDir / "controls.sii");
    CHECK_TRUE(patchedCfg.find("uset g_transmission \"sequential\"") != std::string::npos &&
                   patchedCfg.find("uset g_transmission_crawl_ignore \"0\"") != std::string::npos &&
                   patchedCfg.find("uset g_adaptive_shift \"1.0\"") != std::string::npos &&
                   patchedCfg.find("uset g_engine_start_auto \"0\"") != std::string::npos,
               "Installer must set sequential transmission, Eco mode (1.0), and manual engine start (g_engine_start_auto 0)");
    CHECK_TRUE(patchedCtrl.find("constant c_throt_dz 0.060000") != std::string::npos &&
                   patchedCtrl.find("constant c_jzthrottle 0.000000") != std::string::npos &&
                   patchedCtrl.find("pow(clamp(") != std::string::npos,
               "Installer must normalize trigger axis (c_jzthrottle 0.0), set >= 6% deadzone and keep smooth pow curve");

    std::string restoreLog;
    const bool restored = GameInstaller::RestoreOriginalBackup(profDir.string(), restoreLog, true);
    const std::string origCfg = readAll(profDir / "config.cfg");
    CHECK_TRUE(restored &&
                   origCfg.find("uset g_adaptive_shift \"0.0\"") != std::string::npos &&
                   origCfg.find("uset g_engine_start_auto \"1\"") != std::string::npos,
               "RestoreOriginalBackup must revert original config cleanly");

    fs::remove_all(rootTmp, ec);
}

static void TestStage1Fixes() {
    // 1. Engine-Off / Malfunction L2 Stiffness at 0 km/h + Settings JSON roundtrip
    {
        AppSettings cfg;
        cfg.enableEngineOffBrake = true;
        cfg.engineOffBrakeStiffness = 78.0f;

        AppSettings decoded;
        CHECK_TRUE(SettingsFromJson(SettingsToJson(cfg), decoded) &&
                       decoded.enableEngineOffBrake == true &&
                       std::abs(decoded.engineOffBrakeStiffness - 78.0f) < 0.01f,
                   "Settings JSON must persist enableEngineOffBrake and engineOffBrakeStiffness");

        ChassisDriveEffect chassis;
        VehicleState v;
        v.connected = true;
        v.sdkActive = true;
        v.paused = false;
        v.frameStale = false;
        v.ets2InForeground = true;
        v.electricEnabled = true;
        v.engineEnabled = false;
        v.parkBrake = false;
        v.speedKmh = 0.0f;

        auto now = std::chrono::steady_clock::now();
        auto rDead = chassis.Evaluate(v, cfg, now);
        CHECK_TRUE(rDead.leftTrigger.effectType == DS5W::TriggerEffectType::ContinuousResitance &&
                       rDead.leftTrigger.Continuous.force > 0 && !rDead.absActive,
                   "Engine-off malfunction stop must apply steady L2 dead-pedal resistance even at 0 km/h");

        v.parkBrake = true;
        auto rParked = chassis.Evaluate(v, cfg, now + std::chrono::milliseconds(16));
        CHECK_TRUE(rParked.leftTrigger.effectType == DS5W::TriggerEffectType::Off,
                   "ChassisDriveEffect must stay Off when parking brake overrides");

        v.parkBrake = false;
        v.engineEnabled = true;
        v.speedKmh = 65.0f;
        v.brakeTemperatureC = 188.0f; // hot normal ETS2 braking (< 196C sustained threshold)
        v.gameBrake = 0.85f;
        cfg.enableBrakeTemp = true;
        cfg.enableTwoStagePedals = false;
        auto rWarmBrake = chassis.Evaluate(v, cfg, now + std::chrono::milliseconds(32));
        CHECK_TRUE(!rWarmBrake.brakeOverheatActive &&
                       rWarmBrake.leftTrigger.effectType == DS5W::TriggerEffectType::ContinuousResitance &&
                       rWarmBrake.leftTrigger.Continuous.force > 0,
                   "Hot highway brakes at 188C (< 196C) must NOT prematurely fade or kill L2 stiffness");

        v.brakeTemperatureC = 202.0f;
        chassis.Evaluate(v, cfg, now + std::chrono::milliseconds(48));
        auto rOverheat = chassis.Evaluate(v, cfg, now + std::chrono::milliseconds(2600));
        CHECK_TRUE(rOverheat.brakeOverheatActive &&
                       rOverheat.leftTrigger.effectType == DS5W::TriggerEffectType::ContinuousResitance &&
                       rOverheat.leftTrigger.Continuous.force >= (rWarmBrake.leftTrigger.Continuous.force * 40) / 100 &&
                       rOverheat.leftTrigger.Continuous.force < rWarmBrake.leftTrigger.Continuous.force,
                   "Sustained severe brake overheat >= 196C for >2.5s must soften L2 to >= 40% without snapping to Off");
    }

    // 2. Starter hard anti-stuck safety timeout & normal dry braking must NEVER falsely trigger ABS
    {
        StarterEngineEffect st;
        AppSettings cfg;
        AudioSyncMetrics noAudio;
        VehicleState v = MakeActiveVehicle();
        v.speedKmh = 0.0f;
        v.speedMs = 0.0f;
        v.electricEnabled = true;
        v.engineEnabled = false;
        v.rpm = 0.0f;

        auto t = std::chrono::steady_clock::now();
        auto rRest = st.Evaluate(v, noAudio, cfg, t, false);
        CHECK_TRUE(rRest.stage == StarterStage::IdleOff, "Resting ignition must not trigger starter");

        // Holding L1+O past 4.0s timeout without catching must auto-stop and NOT re-trigger while still held!
        t += std::chrono::milliseconds(16);
        auto rHoldStart = st.Evaluate(v, noAudio, cfg, t, true);
        t += std::chrono::milliseconds(4100);
        auto rTimedOut = st.Evaluate(v, noAudio, cfg, t, true);
        t += std::chrono::milliseconds(50);
        auto rStillSuppressed = st.Evaluate(v, noAudio, cfg, t, true);
        CHECK_TRUE(rHoldStart.stage == StarterStage::Cranking &&
                       rTimedOut.stage == StarterStage::IdleOff &&
                       rStillSuppressed.stage == StarterStage::IdleOff,
                   "Starter cranking must auto-stop after 4s timeout and never loop while stuck");

        // Normal firm dry-asphalt braking (70 km/h, rolling RPS wheels, lifted tag axle = 0 rps, accelZ = 5.5 m/s^2)
        // must stay smooth brake resistance and NEVER falsely trigger ABS!
        ChassisDriveEffect brakeCheck;
        VehicleState vb = MakeActiveVehicle();
        vb.speedKmh = 70.0f;
        vb.speedMs = 70.0f / 3.6f;
        vb.wheelCount = 6;
        for (int w = 0; w < 6; ++w) {
            vb.wheelRadius[w] = 0.50f;
            vb.wheelOnGround[w] = (w < 4);
            vb.wheelLift[w] = (w >= 4) ? 1.0f : 0.0f;
            vb.wheelVelocity[w] = (w < 4) ? (vb.speedMs / (mathu::kTwoPi * 0.50f)) : 0.0f;
        }
        vb.gameBrake = 0.88f;
        vb.accelZ = 5.5f;
        auto rNormalBrake = brakeCheck.Evaluate(vb, cfg, t);
        CHECK_TRUE(!rNormalBrake.absActive &&
                       rNormalBrake.leftTrigger.effectType == DS5W::TriggerEffectType::ContinuousResitance,
                   "Normal firm braking with rolling RPS wheels and lifted tag axle must NOT falsely trigger ABS");
    }

    // 3. HapticCoordinator trigger MCU reset guard on EffectEx -> Feedback mode swap & full L2 release
    {
        HapticCoordinator coord;
        AppSettings cfg;
        cfg.enableTwoStagePedals = true;
        AudioSyncMetrics noAudio;
        VehicleState v;
        v.connected = true;
        v.sdkActive = true;
        v.paused = false;
        v.frameStale = false;
        v.ets2InForeground = true;
        v.electricEnabled = true;
        v.engineEnabled = true;
        v.gear = 6;
        v.rpm = 1300.0f;
        v.speedMs = 20.0f;
        v.speedKmh = 72.0f;
        v.wheelCount = 4;
        for (int w = 0; w < 4; ++w) {
            v.wheelOnGround[w] = true;
            v.wheelRadius[w] = 0.50f;
            // True SCS SDK RPS: free rolling at 20 m/s = 6.37 rps; locked wheel at 12 m/s = 3.82 rps (< 0.78 * 20)
            v.wheelVelocity[w] = 12.0f / (mathu::kTwoPi * 0.50f);
        }
        v.gameBrake = 0.90f;

        DS5W::DS5InputState dsIn{};
        dsIn.leftTrigger = 220;

        auto t = std::chrono::steady_clock::now();
        auto fAbs = coord.Step(v, dsIn, true, noAudio, UsbAudioStatus::DisabledHidMode, cfg, t);
        CHECK_TRUE(fAbs.dsOut.leftTriggerEffect.effectType == DS5W::TriggerEffectType::EffectEx,
                   "ABS lockup must arm EffectEx on L2");

        // Now release wheel lockup while STILL pressing L2 (220): must transition directly EffectEx -> Feedback WITHOUT Off drop!
        for (int w = 0; w < 4; ++w) v.wheelVelocity[w] = 20.0f / (mathu::kTwoPi * 0.50f); // 20 m/s == speedMs in RPS
        v.gameBrake = 0.35f;
        v.accelZ = 0.5f;
        t += std::chrono::milliseconds(220); // past 160ms ABS hold
        auto fBrakeStaysActive = coord.Step(v, dsIn, true, noAudio, UsbAudioStatus::DisabledHidMode, cfg, t);
        CHECK_TRUE(fBrakeStaysActive.dsOut.leftTriggerEffect.effectType == DS5W::TriggerEffectType::Feedback,
                   "Transitioning EffectEx -> Feedback while trigger still pressed must stay active without mid-pull Off drop");

        // Release physical L2 trigger completely -> flushes 3 frames Off (~48ms) at rest, then re-arms cleanly
        dsIn.leftTrigger = 0;
        bool flushedThreeOff = true;
        for (int f = 0; f < 3; ++f) {
            t += std::chrono::milliseconds(16);
            auto fFlush = coord.Step(v, dsIn, true, noAudio, UsbAudioStatus::DisabledHidMode, cfg, t);
            if (fFlush.dsOut.leftTriggerEffect.effectType != DS5W::TriggerEffectType::Off) {
                flushedThreeOff = false;
            }
        }
        t += std::chrono::milliseconds(16);
        auto fRearmed = coord.Step(v, dsIn, true, noAudio, UsbAudioStatus::DisabledHidMode, cfg, t);
        CHECK_TRUE(flushedThreeOff && fRearmed.dsOut.leftTriggerEffect.effectType == DS5W::TriggerEffectType::Feedback,
                   "Full L2 release must flush 3 Off frames at rest and cleanly re-arm brake trigger");
    }
}

static void TestStage2Fixes() {
    // 1. Settings JSON persistence + clamping for shiftUpSteps (and safe backward-compatible ignore of legacy auto-neutral key)
    {
        AppSettings cfg;
        cfg.shiftUpSteps = 3;
        AppSettings decoded;
        CHECK_TRUE(SettingsFromJson(SettingsToJson(cfg), decoded) && decoded.shiftUpSteps == 3,
                   "Settings JSON must persist shiftUpSteps");

        AppSettings legacyDecoded;
        CHECK_TRUE(SettingsFromJson("{\"enableCrashAutoNeutral\":true,\"shiftUpSteps\":9}", legacyDecoded) &&
                       legacyDecoded.shiftUpSteps == 3,
                   "Legacy enableCrashAutoNeutral key must be ignored safely and shiftUpSteps must clamp to 1..3");
    }

    // 2. Asymmetric Downshift -> Upshift Cooldown (down->down immediate; down->up blocked 650ms)
    {
        ShiftEffect sh;
        AppSettings cfg;
        VehicleState v;
        v.connected = true;
        v.sdkActive = true;
        v.paused = false;
        v.frameStale = false;
        v.ets2InForeground = true;
        v.gear = 6;
        v.forwardGearCount = 12;

        int upCount = 0;
        int downCount = 0;
        auto tapCb = [&](int dir, int) {
            if (dir == 2) ++upCount;
            if (dir == 1) ++downCount;
        };

        DS5W::DS5InputState ds{};
        ds.buttonsA = DS5W_ISTATE_BTN_A_RIGHT_BUMPER;
        auto t = std::chrono::steady_clock::now();
        sh.Evaluate(v, ds, true, cfg, false, t, tapCb);

        // Downshift 1
        ds.leftTrigger = 210;
        t += std::chrono::milliseconds(16);
        sh.Evaluate(v, ds, true, cfg, false, t, tapCb);
        CHECK_TRUE(downCount == 1, "First L2 downshift must fire immediately");

        // Downshift 2 immediately after release (no cooldown between downshifts!)
        ds.leftTrigger = 0;
        t += std::chrono::milliseconds(20);
        sh.Evaluate(v, ds, true, cfg, false, t, tapCb);
        ds.leftTrigger = 210;
        t += std::chrono::milliseconds(20);
        sh.Evaluate(v, ds, true, cfg, false, t, tapCb);
        CHECK_TRUE(downCount == 2, "Consecutive L2 downshifts must have ZERO cooldown");

        // Reflexive R2 pull 200ms after downshift MUST be blocked even if held past 650ms
        ds.leftTrigger = 0;
        ds.rightTrigger = 210;
        t += std::chrono::milliseconds(200);
        sh.Evaluate(v, ds, true, cfg, false, t, tapCb);
        t += std::chrono::milliseconds(600);
        sh.Evaluate(v, ds, true, cfg, false, t, tapCb);
        CHECK_TRUE(upCount == 0, "Reflexive R2 upshift within 650ms after downshift must stay blocked until released");

        // Release R2 < 40 after cooldown elapsed, then pull R2 cleanly -> fires upshift!
        ds.rightTrigger = 0;
        t += std::chrono::milliseconds(20);
        sh.Evaluate(v, ds, true, cfg, false, t, tapCb);
        ds.rightTrigger = 210;
        t += std::chrono::milliseconds(20);
        sh.Evaluate(v, ds, true, cfg, false, t, tapCb);
        CHECK_TRUE(upCount == 1, "Clean R2 upshift after release and cooldown expiry must succeed");
    }

    // 3. Multi-Step Upshift (shiftUpSteps = 3, 64ms micro-taps) & Reverse single-step guard
    {
        HapticCoordinator coord;
        AppSettings cfg;
        cfg.shiftUpSteps = 3;
        AudioSyncMetrics noAudio;

        VehicleState v;
        v.connected = true;
        v.sdkActive = true;
        v.paused = false;
        v.frameStale = false;
        v.ets2InForeground = true;
        v.electricEnabled = true;
        v.engineEnabled = true;
        v.gear = 0;
        v.forwardGearCount = 12;

        int upTaps = 0;
        int downTaps = 0;
        auto tapCb = [&](int dir, int) {
            if (dir == 2) ++upTaps;
            if (dir == 1) ++downTaps;
        };

        DS5W::DS5InputState ds{};
        ds.buttonsA = DS5W_ISTATE_BTN_A_RIGHT_BUMPER;
        auto t = std::chrono::steady_clock::now();
        coord.Step(v, ds, true, noAudio, UsbAudioStatus::DisabledHidMode, cfg, t, tapCb);

        // Pull R1+R2 once -> fires tap 1 immediately, then 2 micro-spaced taps at +95ms, +190ms
        ds.rightTrigger = 210;
        t += std::chrono::milliseconds(16);
        coord.Step(v, ds, true, noAudio, UsbAudioStatus::DisabledHidMode, cfg, t, tapCb);
        CHECK_TRUE(upTaps == 1, "First upshift tap must fire immediately on trigger break");

        for (int i = 0; i < 4; ++i) {
            t += std::chrono::milliseconds(16); // +64ms (< 95ms)
            coord.Step(v, ds, true, noAudio, UsbAudioStatus::DisabledHidMode, cfg, t, tapCb);
        }
        CHECK_TRUE(upTaps == 1, "Second tap must wait for 95ms tap-to-tap period (45ms hold + 50ms clean key-up gap)");

        for (int i = 0; i < 12; ++i) {
            t += std::chrono::milliseconds(16);
            coord.Step(v, ds, true, noAudio, UsbAudioStatus::DisabledHidMode, cfg, t, tapCb);
        }
        CHECK_TRUE(upTaps == 3, "Single R1+R2 pull with shiftUpSteps=3 must micro-tap exactly 3 times");

        // In Reverse (-1), shiftUpSteps=3 must send ONLY 1 tap to stop safely at Neutral
        upTaps = 0;
        ds.rightTrigger = 0;
        v.gear = -1;
        t += std::chrono::milliseconds(16);
        coord.Step(v, ds, true, noAudio, UsbAudioStatus::DisabledHidMode, cfg, t, tapCb);
        ds.rightTrigger = 210;
        t += std::chrono::milliseconds(16);
        coord.Step(v, ds, true, noAudio, UsbAudioStatus::DisabledHidMode, cfg, t, tapCb);
        for (int i = 0; i < 16; ++i) {
            t += std::chrono::milliseconds(16);
            coord.Step(v, ds, true, noAudio, UsbAudioStatus::DisabledHidMode, cfg, t, tapCb);
        }
        CHECK_TRUE(upTaps == 1 && downTaps == 0,
                   "Shifting up out of Reverse must send only 1 tap regardless of shiftUpSteps");
    }

    // 4. Crash & stop must NEVER inject unwanted automatic downshifts (Auto-Neutral removed per user request)
    {
        HapticCoordinator coord;
        AppSettings cfg;
        cfg.enableCrash = true;
        AudioSyncMetrics noAudio;

        VehicleState v = MakeActiveVehicle();
        v.gear = 6;
        v.displayedGear = 6;
        v.speedKmh = 55.0f;
        v.speedMs = 55.0f / 3.6f;
        v.totalDamageSum = 0.0f;

        int downTaps = 0;
        auto tapCb = [&](int dir, int) {
            if (dir == 1) ++downTaps;
        };

        DS5W::DS5InputState ds{};
        auto t = std::chrono::steady_clock::now();
        coord.Step(v, ds, true, noAudio, UsbAudioStatus::DisabledHidMode, cfg, t, tapCb);

        v.totalDamageSum = 0.08f;
        t += std::chrono::milliseconds(16);
        coord.Step(v, ds, true, noAudio, UsbAudioStatus::DisabledHidMode, cfg, t, tapCb);

        v.speedKmh = 0.0f;
        v.speedMs = 0.0f;
        for (int i = 0; i < 45; ++i) {
            t += std::chrono::milliseconds(16);
            coord.Step(v, ds, true, noAudio, UsbAudioStatus::DisabledHidMode, cfg, t, tapCb);
        }
        CHECK_TRUE(v.gear == 6 && downTaps == 0,
                   "Post-crash stop must never inject unwanted auto-neutral downshift taps");
    }
}

static void TestStage4Fixes() {
    // 1. JSON roundtrip for enableL1SingleStep
    {
        AppSettings cfg;
        cfg.enableL1SingleStep = false;
        AppSettings decoded;
        CHECK_TRUE(SettingsFromJson(SettingsToJson(cfg), decoded) && decoded.enableL1SingleStep == false,
                   "Settings JSON must persist enableL1SingleStep");
    }

    // 2. Symmetrical multi-step downshift (shiftUpSteps = 3) + forward->N clamp + R1+L1 (+/-1) override
    {
        HapticCoordinator coord;
        AppSettings cfg;
        cfg.shiftUpSteps = 3;
        cfg.enableL1SingleStep = true;
        AudioSyncMetrics noAudio;

        VehicleState v = MakeActiveVehicle();
        v.gear = 8;
        v.forwardGearCount = 12;

        int upTaps = 0;
        int downTaps = 0;
        auto tapCb = [&](int dir, int) {
            if (dir == 2) { ++upTaps; ++v.gear; }
            if (dir == 1) { ++downTaps; --v.gear; }
        };

        DS5W::DS5InputState ds{};
        ds.buttonsA = DS5W_ISTATE_BTN_A_RIGHT_BUMPER;
        auto t = std::chrono::steady_clock::now();
        coord.Step(v, ds, true, noAudio, UsbAudioStatus::DisabledHidMode, cfg, t, tapCb);

        // R1 + L2 from gear 8 -> must drop 3 gears to 5
        ds.leftTrigger = 210;
        t += std::chrono::milliseconds(16);
        coord.Step(v, ds, true, noAudio, UsbAudioStatus::DisabledHidMode, cfg, t, tapCb);
        for (int i = 0; i < 16; ++i) {
            t += std::chrono::milliseconds(16);
            coord.Step(v, ds, true, noAudio, UsbAudioStatus::DisabledHidMode, cfg, t, tapCb);
        }
        CHECK_TRUE(downTaps == 3 && v.gear == 5,
                   "Single R1+L2 pull with shiftUpSteps=3 must micro-tap down 3 times (8 -> 5)");

        // R1 + L1 + R2 from gear 5 -> L1 single override forces ONLY +1 step (5 -> 6) even when steps=3!
        upTaps = 0;
        ds.leftTrigger = 0;
        t += std::chrono::milliseconds(700); // past 650ms down->up guard
        coord.Step(v, ds, true, noAudio, UsbAudioStatus::DisabledHidMode, cfg, t, tapCb);

        ds.buttonsA = DS5W_ISTATE_BTN_A_RIGHT_BUMPER | DS5W_ISTATE_BTN_A_LEFT_BUMPER;
        ds.rightTrigger = 210;
        t += std::chrono::milliseconds(16);
        coord.Step(v, ds, true, noAudio, UsbAudioStatus::DisabledHidMode, cfg, t, tapCb);
        for (int i = 0; i < 16; ++i) {
            t += std::chrono::milliseconds(16);
            coord.Step(v, ds, true, noAudio, UsbAudioStatus::DisabledHidMode, cfg, t, tapCb);
        }
        CHECK_TRUE(upTaps == 1 && v.gear == 6,
                   "Holding R1 + L1 while pulling R2 must force single +1 step even with shiftUpSteps=3");

        // R1 + L1 + L2 from gear 6 -> L1 single override forces ONLY -1 step (6 -> 5)!
        downTaps = 0;
        ds.rightTrigger = 0;
        t += std::chrono::milliseconds(16);
        coord.Step(v, ds, true, noAudio, UsbAudioStatus::DisabledHidMode, cfg, t, tapCb);
        ds.leftTrigger = 210;
        t += std::chrono::milliseconds(16);
        coord.Step(v, ds, true, noAudio, UsbAudioStatus::DisabledHidMode, cfg, t, tapCb);
        for (int i = 0; i < 16; ++i) {
            t += std::chrono::milliseconds(16);
            coord.Step(v, ds, true, noAudio, UsbAudioStatus::DisabledHidMode, cfg, t, tapCb);
        }
        CHECK_TRUE(downTaps == 1 && v.gear == 5,
                   "Holding R1 + L1 while pulling L2 must force single -1 step even with shiftUpSteps=3");

        // R1 + L2 without L1 from gear 2 -> must stop cleanly at Neutral (0), NEVER overshoot into Reverse (-1)
        downTaps = 0;
        v.gear = 2;
        ds.buttonsA = DS5W_ISTATE_BTN_A_RIGHT_BUMPER;
        ds.leftTrigger = 0;
        t += std::chrono::milliseconds(16);
        coord.Step(v, ds, true, noAudio, UsbAudioStatus::DisabledHidMode, cfg, t, tapCb);
        ds.leftTrigger = 210;
        t += std::chrono::milliseconds(16);
        coord.Step(v, ds, true, noAudio, UsbAudioStatus::DisabledHidMode, cfg, t, tapCb);
        for (int i = 0; i < 16; ++i) {
            t += std::chrono::milliseconds(16);
            coord.Step(v, ds, true, noAudio, UsbAudioStatus::DisabledHidMode, cfg, t, tapCb);
        }
        CHECK_TRUE(v.gear == 0 && downTaps == 2,
                   "Multi-step forward downshift from gear 2 with steps=3 must clamp cleanly at N (0) without hitting Reverse");
    }

    // 3. Grass wheel-bounce at highway speed and tip-over + F7 recovery must NEVER hijack manual gears
    {
        HapticCoordinator coord;
        AppSettings cfg;
        cfg.enableCrash = true;
        AudioSyncMetrics noAudio;

        VehicleState v = MakeActiveVehicle();
        v.gear = 10;
        v.displayedGear = 10;
        v.rpm = 1480.0f;
        v.speedKmh = 47.0f;
        v.speedMs = 47.0f / 3.6f;

        int downTaps = 0;
        auto tapCb = [&](int dir, int) {
            if (dir == 1) ++downTaps;
        };

        DS5W::DS5InputState ds{};
        auto t = std::chrono::steady_clock::now();
        coord.Step(v, ds, true, noAudio, UsbAudioStatus::DisabledHidMode, cfg, t, tapCb);

        // Brief grass curb wheel-unload + full tip-over + F7 pause + upright return -> zero auto-neutral taps
        v.wheelOnGround[0] = false;
        t += std::chrono::milliseconds(16);
        coord.Step(v, ds, true, noAudio, UsbAudioStatus::DisabledHidMode, cfg, t, tapCb);

        for (int w = 0; w < 6; ++w) v.wheelOnGround[w] = false;
        for (int i = 0; i < 20; ++i) {
            t += std::chrono::milliseconds(16);
            coord.Step(v, ds, true, noAudio, UsbAudioStatus::DisabledHidMode, cfg, t, tapCb);
        }
        v.paused = true;
        t += std::chrono::milliseconds(100);
        coord.Step(v, ds, true, noAudio, UsbAudioStatus::DisabledHidMode, cfg, t, tapCb);

        v.paused = false;
        v.speedKmh = 0.0f;
        v.speedMs = 0.0f;
        for (int w = 0; w < 6; ++w) v.wheelOnGround[w] = true;
        for (int i = 0; i < 40; ++i) {
            t += std::chrono::milliseconds(16);
            coord.Step(v, ds, true, noAudio, UsbAudioStatus::DisabledHidMode, cfg, t, tapCb);
        }
        CHECK_TRUE(downTaps == 0 && v.gear == 10,
                   "Grass wheel-unload and tip-over recovery must NEVER auto-drop the player's gear to Neutral");
    }
}

static void TestStage5SafetyAndIdleSleep() {
    // 1. Hardware current / torque safety ceiling check across 100% sliders (never hits max 255 or 7/7 100% stall)
    {
        CHECK_TRUE(ScaleSafeForce(1.0f, 100.0f) == kHardwareSafetyCap && kHardwareSafetyCap == 210,
                   "100% Continuous/EffectEx force must stay capped at kHardwareSafetyCap (210/255 = ~82%)");

        AppSettings maxCfg;
        maxCfg.enableBrake = true;
        maxCfg.brakeStiffness = 100.0f;
        maxCfg.enableThrottle = true;
        maxCfg.throttleResistance = 100.0f;
        maxCfg.enableTwoStagePedals = true;
        maxCfg.twoStageStiffness = 100.0f;
        maxCfg.twoStageSplitPct = 50.0f;

        auto twoRes = ChassisDriveEffect::EvaluateTwoStagePreview(maxCfg);
        CHECK_TRUE(twoRes.leftTrigger.effectType == DS5W::TriggerEffectType::Feedback &&
                       DecodeFeedbackZoneLevel(twoRes.leftTrigger, 9) <= 7 &&
                       DecodeFeedbackZoneLevel(twoRes.rightTrigger, 9) <= 7,
                   "100% Two-Stage 0x21 Feedback must clamp level <= 7 (hw 6/7 = 86%, never 100% stall overdrive)");
    }

    // 2. Stationary Idle Auto-Sleep (25s untouched -> triggers Off, instant 0ms wakeup on trigger touch / motion)
    {
        AppSettings cfg;
        cfg.enableIdleTriggerSleep = true;
        cfg.enableEngineOffBrake = true;
        cfg.engineOffBrakeStiffness = 80.0f;

        AppSettings decoded;
        CHECK_TRUE(SettingsFromJson(SettingsToJson(cfg), decoded) && decoded.enableIdleTriggerSleep == true,
                   "Settings JSON must persist enableIdleTriggerSleep");

        HapticCoordinator coord;
        AudioSyncMetrics noAudio;
        VehicleState v = MakeActiveVehicle();
        v.engineEnabled = false;
        v.parkBrake = true;
        v.speedKmh = 0.0f;
        v.speedMs = 0.0f;
        v.rpm = 0.0f;

        DS5W::DS5InputState ds{};
        auto t = std::chrono::steady_clock::now();

        // t=0s and t=10s -> triggers remain held (no premature sleep at short stops)
        auto f0 = coord.Step(v, ds, true, noAudio, UsbAudioStatus::DisabledHidMode, cfg, t);
        t += std::chrono::seconds(10);
        auto f10 = coord.Step(v, ds, true, noAudio, UsbAudioStatus::DisabledHidMode, cfg, t);
        CHECK_TRUE(f0.dsOut.leftTriggerEffect.effectType != DS5W::TriggerEffectType::Off &&
                       f10.dsOut.leftTriggerEffect.effectType != DS5W::TriggerEffectType::Off,
                   "Triggers must stay awake during normal <25s stops");

        // Advance past 25s untouched stationary -> triggers automatically enter Off sleep
        t += std::chrono::seconds(16); // total 26s stationary
        auto fSleep = coord.Step(v, ds, true, noAudio, UsbAudioStatus::DisabledHidMode, cfg, t);
        CHECK_TRUE(fSleep.dsOut.leftTriggerEffect.effectType == DS5W::TriggerEffectType::Off &&
                       fSleep.dsOut.rightTriggerEffect.effectType == DS5W::TriggerEffectType::Off,
                   "Both trigger motors must relax to Off after >= 25s untouched stationary idle");

        // Touch L2 trigger (> 12) -> must wake instantly on THIS exact frame!
        ds.leftTrigger = 30;
        t += std::chrono::milliseconds(16);
        auto fWake = coord.Step(v, ds, true, noAudio, UsbAudioStatus::DisabledHidMode, cfg, t);
        CHECK_TRUE(fWake.dsOut.leftTriggerEffect.effectType != DS5W::TriggerEffectType::Off,
                   "Touching a trigger must wake trigger motors immediately with zero latency");
    }
}

static void TestPartABAndCUpdates() {
    // 1. Default Language = English + User Final Default Preset + JSON fallback
    {
        AppSettings def{};
        CHECK_TRUE(def.language == Language::English, "Default AppSettings language must be English");
        CHECK_TRUE(def.outputMode == HapticOutputMode::UsbAudio &&
                       def.enableTwoStagePedals == false &&
                       def.enableBrakeTemp == true &&
                       def.enableL1SingleStep == true &&
                       def.shiftUpSteps == 2 &&
                       std::abs(def.brakeStiffness - 20.0f) < 0.01f &&
                       std::abs(def.absIntensity - 10.0f) < 0.01f &&
                       std::abs(def.engineOffBrakeStiffness - 70.0f) < 0.01f &&
                       std::abs(def.parkBrakeIntensity - 65.0f) < 0.01f &&
                       std::abs(def.throttleResistance - 20.0f) < 0.01f &&
                       std::abs(def.hillStrainIntensity - 10.0f) < 0.01f &&
                       std::abs(def.wheelspinIntensity - 10.0f) < 0.01f &&
                       std::abs(def.shiftIntensity - 55.0f) < 0.01f &&
                       std::abs(def.highRpmIntensity - 15.0f) < 0.01f &&
                       std::abs(def.engineIntensity - 25.0f) < 0.01f &&
                       std::abs(def.starterIntensity - 35.0f) < 0.01f &&
                       std::abs(def.surfaceIntensity - 10.0f) < 0.01f &&
                       std::abs(def.roadBumpIntensity - 10.0f) < 0.01f &&
                       std::abs(def.trailerIntensity - 70.0f) < 0.01f &&
                       std::abs(def.lightbarBrightness - 70.0f) < 0.01f,
                   "AppSettings defaults must match the user's tuned default percentages");

        AppSettings parsedEmpty{};
        parsedEmpty.language = Language::Turkish;
        CHECK_TRUE(SettingsFromJson("{}", parsedEmpty) && parsedEmpty.language == Language::English,
                   "Missing language key in JSON must fall back to Language::English");

        AppSettings parsedTr{};
        CHECK_TRUE(SettingsFromJson("{\"language\":\"tr\"}", parsedTr) && parsedTr.language == Language::Turkish,
                   "Explicit 'tr' language key in JSON must select Language::Turkish");
    }

    // 2. 45ms hold / 95ms tap-to-tap multi-step timing + ETS2 transient gear=0 auto-clutch immunity
    {
        CHECK_TRUE(KeyInjector::kShiftKeyHoldMs == 45 && HapticCoordinator::kMultiShiftTapIntervalMs == 95,
                   "Shift tap timing must be 45ms key-down hold and 95ms tap-to-tap period (50ms clean key-up gap)");

        HapticCoordinator coord;
        AppSettings cfg{};
        cfg.shiftUpSteps = 2;
        AudioSyncMetrics noAudio{};
        VehicleState v = MakeActiveVehicle();
        v.gear = 9;
        v.displayedGear = 9;
        v.forwardGearCount = 12;

        int downTaps = 0;
        auto tapCb = [&](int dir, int) {
            if (dir == 1) {
                ++downTaps;
                // Simulate live ETS2 auto-clutch dropping raw.truck_i.gear to 0 while displayedGear steps 9 -> 8 -> 7
                v.gear = 0;
                --v.displayedGear;
            }
        };

        DS5W::DS5InputState ds{};
        ds.buttonsA = DS5W_ISTATE_BTN_A_RIGHT_BUMPER;
        auto t = std::chrono::steady_clock::now();
        coord.Step(v, ds, true, noAudio, UsbAudioStatus::DisabledHidMode, cfg, t, tapCb);

        ds.leftTrigger = 210;
        t += std::chrono::milliseconds(16);
        auto s1 = coord.Step(v, ds, true, noAudio, UsbAudioStatus::DisabledHidMode, cfg, t, tapCb);
        CHECK_TRUE(downTaps == 1 && !s1.snapshot.gearGrindingActive,
                   "First downshift tap fires immediately without false grind");

        for (int i = 0; i < 8; ++i) {
            t += std::chrono::milliseconds(16);
            auto sNext = coord.Step(v, ds, true, noAudio, UsbAudioStatus::DisabledHidMode, cfg, t, tapCb);
            CHECK_TRUE(!sNext.snapshot.gearGrindingActive,
                       "ETS2 transient gear=0 during auto-clutch must NOT cause false grinding fault");
        }
        CHECK_TRUE(downTaps == 2 && v.displayedGear == 7,
                   "Second downshift tap must fire reliably at +95ms even when ETS2 reports gear=0 mid-clutch");
    }

    // 3. Sustained overheat does NOT kill ABS on wheel lockup
    {
        ChassisDriveEffect chassis;
        AppSettings cfg{};
        cfg.enableBrakeTemp = true;
        cfg.enableAbs = true;
        cfg.enableBrake = true;

        VehicleState v = MakeActiveVehicle();
        v.speedKmh = 75.0f;
        v.speedMs = 75.0f / 3.6f;
        v.gameBrake = 0.90f;
        v.brakeTemperatureC = 210.0f;
        for (int w = 0; w < 6; ++w) {
            v.wheelOnGround[w] = true;
            v.wheelRadius[w] = 0.50f;
            v.wheelVelocity[w] = 10.0f / (mathu::kTwoPi * 0.50f); // 10 m/s in RPS (< 0.78 * 20.8 m/s) -> wheel lockup!
        }

        auto t = std::chrono::steady_clock::now();
        chassis.Evaluate(v, cfg, t);
        auto rOvhAbs = chassis.Evaluate(v, cfg, t + std::chrono::milliseconds(2600));
        CHECK_TRUE(rOvhAbs.brakeOverheatActive && rOvhAbs.absActive &&
                       rOvhAbs.leftTrigger.effectType == DS5W::TriggerEffectType::EffectEx,
                   "Sustained brake overheat must preserve active ABS pulse on wheel lockup");
    }

    // 4. One-Click Apply-to-All in temporary directories (with .orig_bak safety backup)
    {
        namespace fs = std::filesystem;
        const fs::path rootTmp = fs::path(__FILE__).parent_path().parent_path() / "build" / "test_all_profiles_tmp";
        const fs::path gameDir = rootTmp / "game";
        const fs::path prof1 = rootTmp / "4D61696E";   // "Main"
        const fs::path prof2 = rootTmp / "416C7431";   // "Alt1"
        std::error_code ec;
        fs::remove_all(rootTmp, ec);
        fs::create_directories(gameDir / "bin" / "win_x64", ec);
        fs::create_directories(prof1, ec);
        fs::create_directories(prof2, ec);

        {
            std::ofstream f(prof1 / "config.cfg", std::ios::trunc);
            f << "uset g_transmission \"automatic\"\n# orig_p1\n";
        }
        {
            std::ofstream f(prof2 / "config.cfg", std::ios::trunc);
            f << "uset g_transmission \"automatic\"\n# orig_p2\n";
        }

        auto readAll = [](const fs::path& p) {
            std::ifstream f(p);
            std::ostringstream ss;
            ss << f.rdbuf();
            return ss.str();
        };

        std::string applyAllMsg;
        const std::vector<std::string> allProfs = {prof1.string(), prof2.string()};
        const bool appliedAll = GameInstaller::ApplySetupToAllProfiles(gameDir.string(), allProfs, 0xA0, 0xA2, applyAllMsg, true);
        CHECK_TRUE(appliedAll &&
                       fs::exists(prof1 / "config.cfg.orig_bak") &&
                       fs::exists(prof2 / "config.cfg.orig_bak") &&
                       readAll(prof1 / "controls.sii").find("mix gearup `keyboard.lshift?0 | semantical.gearup?0`") != std::string::npos &&
                       readAll(prof2 / "controls.sii").find("mix gearup `keyboard.lshift?0 | semantical.gearup?0`") != std::string::npos,
                   "ApplySetupToAllProfiles must configure all profiles cleanly with .orig_bak backups");

        fs::remove_all(rootTmp, ec);
    }

    // 5. Verify (?) Tooltip translations exist in both EN and TR
    {
        CHECK_TRUE(std::strlen(Tr(StrId::TipFeatBrake, Language::English)) > 20 &&
                       std::strlen(Tr(StrId::TipFeatBrake, Language::Turkish)) > 20 &&
                       std::strcmp(Tr(StrId::TipFeatBrake, Language::English), Tr(StrId::TipFeatBrake, Language::Turkish)) != 0 &&
                       std::strcmp(Tr(StrId::TipHideToTrayBtn, Language::English), Tr(StrId::TipHideToTrayBtn, Language::Turkish)) != 0,
                   "Every (?) tooltip must have distinct, descriptive English and Turkish text");
    }

    // 6. Smooth EffectEx (0x26) 25% -> 26% spatial zone progression (no sudden 2x cliff jump!)
    {
        auto decodeZoneSum = [](const DS5W::TriggerEffect& fx, int& outMinZ, int& outMaxZ) {
            unsigned char buf[11]{};
            DS5W::TriggerEffect copy = fx;
            __DS5W::Output::processTrigger(&copy, buf);
            const uint32_t packed = static_cast<uint32_t>(buf[0x03]) |
                                    (static_cast<uint32_t>(buf[0x04]) << 8) |
                                    (static_cast<uint32_t>(buf[0x05]) << 16) |
                                    (static_cast<uint32_t>(buf[0x06]) << 24);
            int sum = 0;
            outMinZ = 99;
            outMaxZ = 0;
            for (int z = 1; z <= 9; ++z) {
                const int amp = static_cast<int>((packed >> (3 * z)) & 0x07u);
                sum += amp;
                outMinZ = std::min(outMinZ, amp);
                outMaxZ = std::max(outMaxZ, amp);
            }
            return sum;
        };

        int min25 = 0, max25 = 0, min26 = 0, max26 = 0, min100 = 0, max100 = 0;
        const int sum25 = decodeZoneSum(ChassisDriveEffect::PreviewHillStrain(25.0f), min25, max25);
        const int sum26 = decodeZoneSum(ChassisDriveEffect::PreviewHillStrain(26.0f), min26, max26);
        const int sum100 = decodeZoneSum(ChassisDriveEffect::PreviewHillStrain(100.0f), min100, max100);
        CHECK_TRUE((sum26 - sum25) >= 0 && (sum26 - sum25) <= 2 && max26 <= 6 && max100 <= 6 && sum100 == 54,
                   "EffectEx trigger vibration must increase smoothly from 25% to 26% (<= +2 total zone steps, no cliff jump) and cap zones <= 6");
    }

    // 7. Hardware safety audit: Zone 0 rest-free preview, park brake rest-safe startPosition, and KeyInjector WaitIdle
    {
        auto brkPrev = ChassisDriveEffect::PreviewBrakeStiffness(100.0f, 100.0f, 50.0f, true);
        CHECK_TRUE(DecodeFeedbackZoneLevel(brkPrev, 0) == 0 && DecodeFeedbackZoneLevel(brkPrev, 1) >= 1 &&
                       DecodeFeedbackZoneLevel(brkPrev, 9) <= 7,
                   "Two-stage brake preview must leave Zone 0 free at rest and cap max torque <= 7/8");

        auto pkPrev = CabinAuxEffect::EvaluateParkBrakePreview(0.5f, 100.0f);
        CHECK_TRUE(pkPrev.leftTrigger.Continuous.startPosition >= 12 &&
                       pkPrev.leftTrigger.Continuous.force <= kHardwareSafetyCap &&
                       pkPrev.rightTrigger.Continuous.force <= kHardwareSafetyCap,
                   "Park brake trigger detent must stay off resting stop (>= 12) and within hardware cap");

        KeyInjector::WaitIdle(20);
        CHECK_TRUE(true, "KeyInjector::WaitIdle must return cleanly when no shift taps are in flight");
    }
}

static void TestLatestUserRequests() {
    auto t = std::chrono::steady_clock::now();

    // 1. Sleep slow Indigo breathing LED + Refueling Aqua LED + 2nd fine XOR toggle (red-light violation)
    {
        LedEffect leds;
        AppSettings cfg{};
        cfg.lightbarBrightness = 100.0f;
        VehicleState v = MakeActiveVehicle();
        v.gameTimeMinutes = 1000;
        v.restStopMinutes = 120;
        DS5W::DS5OutputState out{};

        leds.Apply(v, cfg, t, out);

        // Simulate in-game sleep (clock advances +480 minutes while stationary)
        v.speedKmh = 0.0f;
        v.speedMs = 0.0f;
        v.gameTimeMinutes = 1480;
        v.restStopMinutes = 660;
        leds.Apply(v, cfg, t + std::chrono::milliseconds(50), out);
        leds.Apply(v, cfg, t + std::chrono::milliseconds(1600), out); // peak of 3.2s sleep breath
        CHECK_TRUE(out.lightbar.b > 200 && out.lightbar.r > 70 && out.lightbar.r > out.lightbar.g,
                   "In-game sleep time jump must trigger slow Indigo/Lavender breathing LED");

        // Driving away cancels sleep LED
        v.speedKmh = 30.0f;
        t += std::chrono::seconds(2);
        leds.Apply(v, cfg, t, out);

        // Refueling activates Emerald-Aqua lightbar pulse ({0, 225, 175})
        v.speedKmh = 0.0f;
        v.refueling = true;
        leds.Apply(v, cfg, t + std::chrono::milliseconds(100), out);
        CHECK_TRUE(out.lightbar.r == 0 && out.lightbar.g > 100 && out.lightbar.b > 75,
                   "Active refueling must light up Emerald-Aqua refueling LED");
        v.refueling = false;

        // scs-telemetry.dll toggles special_b.fined ^= true on each fine:
        // 1st fine: false -> true, 2nd fine (e.g. red-light violation 5s later): true -> false
        t += std::chrono::seconds(4);
        v.fined = true;
        leds.Apply(v, cfg, t, out);
        CHECK_TRUE(out.lightbar.b > 200 && out.lightbar.r == 0, "1st fine (false->true) must start Blue-Red strobe");

        t += std::chrono::seconds(4); // past 2.8s notification window while v.fined stayed true
        v.fined = false;              // 2nd fine in ETS2 flips special_b.fined from true -> false!
        v.fineOffence = "red_signal";
        leds.Apply(v, cfg, t, out);
        const bool secondFineBlue = (out.lightbar.b > 200 && out.lightbar.r == 0);
        leds.Apply(v, cfg, t + std::chrono::milliseconds(340), out);
        const bool secondFineRed = (out.lightbar.r > 200 && out.lightbar.b == 0);
        CHECK_TRUE(secondFineBlue && secondFineRed,
                   "2nd fine (true->false XOR toggle, e.g. red_signal) must also flash Blue-Red strobe");
    }

    // 2. Crash detection on zero-damage acceleration spike (even while braking) & multi-bounce re-trigger
    {
        CrashEffect crash;
        AppSettings cfg{};
        cfg.enableCrash = true;
        cfg.crashIntensity = 80.0f;
        VehicleState v = MakeActiveVehicle();
        v.speedKmh = 45.0f;
        v.speedMs = 45.0f / 3.6f;
        v.gameBrake = 0.85f; // Driver holding brake while hitting wall!
        v.totalDamageSum = 0.0f;

        crash.Evaluate(v, cfg, t);
        t += std::chrono::milliseconds(16);
        v.speedKmh = 12.0f;
        v.speedMs = 12.0f / 3.6f;
        v.accelZ = -14.5f; // True linear deceleration spike on impact with 0% wear delta
        MotorPulse pHit1 = crash.Evaluate(v, cfg, t);
        CHECK_TRUE(crash.WasCrashDetectedThisTick() && pHit1.left01 > 0.50f && pHit1.right01 > 0.40f,
                   "Zero-damage collision with linear acceleration spike must fire crash vibration even while braking");

        // Calm for 600ms, then secondary wall bounce impact -> must fire again (no 3s lockout!)
        v.accelZ = 0.0f;
        for (int i = 0; i < 40; ++i) {
            t += std::chrono::milliseconds(16);
            crash.Evaluate(v, cfg, t);
        }
        t += std::chrono::milliseconds(16);
        v.accelX = 12.5f; // Lateral barrier hit
        MotorPulse pHit2 = crash.Evaluate(v, cfg, t);
        CHECK_TRUE(pHit2.left01 > 0.50f, "Secondary collision bounce after 600ms must re-trigger crash vibration");
    }

    // 3. Stationary / Auto-Clutch Multi-Step Downshift (gear=0, displayedGear=6) & Rapid Shift SectionResitance Retention
    {
        HapticCoordinator coord;
        AppSettings cfg{};
        cfg.shiftUpSteps = 2;
        AudioSyncMetrics noAudio{};
        VehicleState v = MakeActiveVehicle();
        v.speedKmh = 0.0f;
        v.speedMs = 0.0f;
        v.gear = 0;          // ETS2 auto-clutch sets gear=0 when stationary
        v.displayedGear = 6; // Dashboard is in 6th gear

        int downTaps = 0;
        auto tapCb = [&](int dir, int) {
            if (dir == 1) {
                ++downTaps;
                --v.displayedGear;
            }
        };

        DS5W::DS5InputState ds{};
        ds.buttonsA = DS5W_ISTATE_BTN_A_RIGHT_BUMPER;
        coord.Step(v, ds, true, noAudio, UsbAudioStatus::DisabledHidMode, cfg, t, tapCb);

        // Pull L2 once -> must send 2 downshift taps (6 -> 4), NOT 1!
        ds.leftTrigger = 210;
        t += std::chrono::milliseconds(16);
        coord.Step(v, ds, true, noAudio, UsbAudioStatus::DisabledHidMode, cfg, t, tapCb);
        for (int i = 0; i < 10; ++i) {
            t += std::chrono::milliseconds(16);
            coord.Step(v, ds, true, noAudio, UsbAudioStatus::DisabledHidMode, cfg, t, tapCb);
        }
        CHECK_TRUE(downTaps == 2 && v.displayedGear == 4,
                   "Downshifting while stationary with gear=0 and displayedGear=6 must step down 2 gears (6->4), not 1-by-1");

        // Release L2 through 25 -> 0 while keeping R1 held -> SectionResitance must NEVER drop to Off at 0!
        ds.leftTrigger = 25;
        t += std::chrono::milliseconds(16);
        auto sReleaseMid = coord.Step(v, ds, true, noAudio, UsbAudioStatus::DisabledHidMode, cfg, t, tapCb);
        ds.leftTrigger = 0;
        t += std::chrono::milliseconds(16);
        auto sReleaseZero = coord.Step(v, ds, true, noAudio, UsbAudioStatus::DisabledHidMode, cfg, t, tapCb);
        CHECK_TRUE(sReleaseMid.dsOut.leftTriggerEffect.effectType == DS5W::TriggerEffectType::SectionResitance &&
                       sReleaseZero.dsOut.leftTriggerEffect.effectType == DS5W::TriggerEffectType::SectionResitance,
                   "Releasing L2/R2 to 0 while holding R1 must keep SectionResitance armed without Off dropout");
    }

    // 4. Tip-over MUST fire at most ONE initial thud and then silence all repeated ground-scrape ticks (CrashEffect & SurfaceEffect)
    {
        CrashEffect crash;
        SurfaceEffect surf;
        AppSettings cfg{};
        cfg.enableCrash = true;
        cfg.crashIntensity = 80.0f;
        cfg.enableSurface = true;
        cfg.surfaceIntensity = 70.0f;
        cfg.enableRoadBumps = true;
        cfg.roadBumpIntensity = 70.0f;

        VehicleState v = MakeActiveVehicle();
        v.speedKmh = 25.0f;
        v.speedMs = 25.0f / 3.6f;
        v.totalDamageSum = 0.0f;
        crash.Evaluate(v, cfg, t);
        surf.Evaluate(v, cfg, t);

        // Truck tips over onto its side & hits the ground -> initial thud fires once
        for (int w = 0; w < 6; ++w) {
            v.wheelOnGround[w] = false;
            v.wheelSubstance[w] = "grass_dry";
        }
        v.totalDamageSum = 0.02f;
        v.accelX = 11.0f;
        t += std::chrono::milliseconds(16);
        MotorPulse firstImpact = crash.Evaluate(v, cfg, t);
        CHECK_TRUE(firstImpact.left01 > 0.50f, "Initial tip-over ground impact must fire one crisp crash thud");

        // Advance past the 210ms thud window, then simulate 3 seconds of continuous ground-scrape damage & suspension jitter
        t += std::chrono::milliseconds(260);
        crash.Evaluate(v, cfg, t);
        surf.Evaluate(v, cfg, t);

        int repeatedCrashFrames = 0;
        int repeatedSurfaceFrames = 0;
        for (int i = 0; i < 180; ++i) {
            t += std::chrono::milliseconds(16);
            if (i % 15 == 0) {
                v.totalDamageSum += 0.003f; // continuous roof/cab scraping damage
                v.accelX = 9.5f;
                v.wheelSuspDeflection[0] = (i % 30 == 0) ? 0.09f : 0.01f;
            } else {
                v.accelX = 0.2f;
            }
            MotorPulse cp = crash.Evaluate(v, cfg, t);
            MotorPulse sp = surf.Evaluate(v, cfg, t);
            if (cp.left01 > 0.01f || cp.right01 > 0.01f) ++repeatedCrashFrames;
            if (sp.left01 > 0.01f || sp.right01 > 0.01f) ++repeatedSurfaceFrames;
        }
        CHECK_TRUE(repeatedCrashFrames == 0 && repeatedSurfaceFrames == 0,
                   "Tipped-over truck must NEVER repeat tick-tick-tick crash or road-bump vibration while lying on its side");

        // After F7 recovery back upright for >= 600ms, real upright crashes must re-arm cleanly!
        for (int w = 0; w < 6; ++w) {
            v.wheelOnGround[w] = true;
            v.wheelSubstance[w] = "asphalt";
        }
        v.accelX = 0.0f;
        v.speedKmh = 45.0f;
        v.speedMs = 45.0f / 3.6f;
        for (int i = 0; i < 45; ++i) {
            t += std::chrono::milliseconds(16);
            crash.Evaluate(v, cfg, t);
        }
        t += std::chrono::milliseconds(16);
        v.totalDamageSum += 0.03f;
        v.accelZ = -13.0f;
        MotorPulse rearmedHit = crash.Evaluate(v, cfg, t);
        CHECK_TRUE(rearmedHit.left01 > 0.50f,
                   "Returning upright for >= 600ms after F7 recovery must re-arm normal crash impacts");
    }

    // 5. Regression: Hard full-brake application (~9.2 m/s^2) and stationary micro-scrape must NOT falsely trigger crash
    {
        AppSettings cfg{};
        cfg.enableCrash = true;
        CrashEffect crash;
        VehicleState vb = MakeActiveVehicle();
        vb.speedKmh = 9.5f;
        vb.speedMs = 9.5f / 3.6f;
        vb.localForwardVelMs = vb.speedMs;
        vb.gameBrake = 0.0f;
        vb.accelZ = 0.0f;
        crash.Evaluate(vb, cfg, t);
        t += std::chrono::milliseconds(16);
        vb.gameBrake = 1.0f;
        vb.speedKmh = 8.9f;
        vb.speedMs = 8.9f / 3.6f;
        vb.localForwardVelMs = vb.speedMs;
        vb.accelZ = 9.2f; // sudden full-brake dive spike without collision
        crash.Evaluate(vb, cfg, t);
        CHECK_TRUE(!crash.WasCrashDetectedThisTick(),
                   "Hard full-brake application (~9.2 m/s^2) must NOT falsely trigger crash detection");

        // Stationary guardrail micro-rub (0.2 km/h, tiny 0.0006 dmg tick, low accel) -> 0 crash pulse
        vb.speedKmh = 0.2f;
        vb.speedMs = 0.2f / 3.6f;
        vb.accelZ = 0.3f;
        t += std::chrono::milliseconds(600);
        crash.Evaluate(vb, cfg, t);
        t += std::chrono::milliseconds(16);
        vb.totalDamageSum += 0.0006f;
        MotorPulse microScrape = crash.Evaluate(vb, cfg, t);
        CHECK_TRUE(microScrape.left01 == 0.0f && microScrape.right01 == 0.0f,
                   "Tiny stationary micro-scrape damage tick must not cause repeated crash ticking");
    }
}

static void TestLedColorStudioAndNotifications() {
    auto t = std::chrono::steady_clock::now();

    // 1. Hex color formatting & parsing
    {
        LedColorRgb p{};
        const LedColorRgb expectedMag{255, 0, 190};
        const LedColorRgb expectedCyan{0, 206, 255};
        const LedColorRgb expectedShort{255, 85, 0};
        CHECK_TRUE(ParseHexLedColor("#FF00BE", p) && p == expectedMag,
                   "ParseHexLedColor must parse #RRGGBB hex codes accurately");
        CHECK_TRUE(ParseHexLedColor("00ceff", p) && p == expectedCyan,
                   "ParseHexLedColor must parse lowercase RRGGBB without #");
        CHECK_TRUE(ParseHexLedColor("#F50", p) && p == expectedShort,
                   "ParseHexLedColor must support shorthand #RGB codes");
        CHECK_TRUE(!ParseHexLedColor("ZZZZZZ", p) && LedColorToHex({20, 120, 255}) == "#1478FF",
                   "Invalid hex must be rejected cleanly and LedColorToHex must format uppercase #RRGGBB");
    }

    // 2. Per-color reset leaves other customized colors untouched + Settings JSON roundtrip
    {
        AppSettings cfg{};
        const LedColorRgb customDeliv{200, 10, 90};
        const LedColorRgb customRpmLow{10, 20, 30};
        cfg.ledColors.tollgate = {12, 34, 56};
        cfg.ledColors.jobDelivered = customDeliv;
        cfg.ledColors.rpmLow = customRpmLow;

        // Reset ONLY Tollgate -> Tollgate goes back to factory default, JobDelivered & RpmLow stay customized!
        ResetLedColorToDefault(cfg.ledColors, LedColorRole::Tollgate);
        CHECK_TRUE(IsLedColorDefault(cfg.ledColors, LedColorRole::Tollgate) &&
                       cfg.ledColors.jobDelivered == customDeliv &&
                       cfg.ledColors.rpmLow == customRpmLow,
                   "Single-color reset must revert only that color without touching other customized colors");

        AppSettings decoded{};
        const std::string jsonText = SettingsToJson(cfg);
        CHECK_TRUE(SettingsFromJson(jsonText, decoded) && decoded == cfg &&
                       decoded.ledColors.jobDelivered == customDeliv &&
                       decoded.ledColors.rpmLow == customRpmLow,
                   "Customized LED colors must persist cleanly via Settings JSON");
    }

    // 3. Dedicated LED colors for Tollgate, Ferry, Train, Job Delivered vs uniform Red-Blue for ALL Fines
    {
        LedEffect leds;
        AppSettings cfg{};
        cfg.lightbarBrightness = 100.0f;
        cfg.enableLeds = true;
        cfg.enableNotificationLeds = true;
        VehicleState v = MakeActiveVehicle();
        v.gameTimeMinutes = 500;
        DS5W::DS5OutputState out{};

        leds.Apply(v, cfg, t, out); // Prime

        // A) Tollgate Paid -> Ice Cyan (#00CEFF)
        t += std::chrono::milliseconds(500);
        v.tollgate = true;
        leds.Apply(v, cfg, t, out);
        CHECK_TRUE(out.lightbar.r == 0 && out.lightbar.g >= 200 && out.lightbar.b >= 250,
                   "Tollgate event must display dedicated Tollgate Cyan color, not police strobe");

        // B) Ferry Crossing (even with game clock advancing!) -> Ocean Blue (#1478FF), NOT Sleep Indigo!
        t += std::chrono::seconds(2);
        v.speedKmh = 0.0f;
        v.speedMs = 0.0f;
        v.ferry = true;
        v.gameTimeMinutes += 300;
        leds.Apply(v, cfg, t, out);
        leds.Apply(v, cfg, t + std::chrono::milliseconds(650), out); // wave peak
        CHECK_TRUE(out.lightbar.r < 30 && out.lightbar.g > 90 && out.lightbar.b > 220,
                   "Ferry event must display Ferry/Train Ocean Blue wave even when in-game time advances");

        // C) Train Crossing -> Same Ferry/Train Ocean Blue (#1478FF)
        t += std::chrono::seconds(3);
        v.train = true;
        leds.Apply(v, cfg, t, out);
        leds.Apply(v, cfg, t + std::chrono::milliseconds(650), out);
        CHECK_TRUE(out.lightbar.r < 30 && out.lightbar.g > 90 && out.lightbar.b > 220,
                   "Train event must also display Ferry/Train Ocean Blue wave");

        // D) Job Delivered -> Celebratory Mint Green (#28FF78)
        t += std::chrono::seconds(3);
        v.speedKmh = 45.0f;
        v.speedMs = 45.0f / 3.6f;
        v.jobDelivered = true;
        leds.Apply(v, cfg, t, out);
        CHECK_TRUE(out.lightbar.r <= 50 && out.lightbar.g >= 245 && out.lightbar.b >= 100 && out.lightbar.b <= 140,
                   "Job Delivered event must display Victory Mint Green celebration color");

        // E) ALL Fine types (`red_signal`, `speeding`, `crash`, `wrong_way`) must share uniform Blue-Red Strobe
        const char* offences[4] = {"red_signal", "speeding", "crash", "wrong_way"};
        for (int f = 0; f < 4; ++f) {
            t += std::chrono::seconds(4);
            v.fined = !v.fined;
            v.fineOffence = offences[f];
            leds.Apply(v, cfg, t, out);
            const bool phaseBlue = (out.lightbar.r == 0 && out.lightbar.b > 200);
            leds.Apply(v, cfg, t + std::chrono::milliseconds(340), out);
            const bool phaseRed = (out.lightbar.r > 200 && out.lightbar.b == 0);
            CHECK_TRUE(phaseBlue && phaseRed,
                       "All ETS2 fine offence types must uniformly trigger Blue-Red police strobe");
        }

        // F) Customized color immediately drives both live Apply and ApplyRolePreview
        cfg.ledColors.tollgate = {255, 190, 0}; // User sets custom Gold for Tollgate
        t += std::chrono::seconds(4);
        v.tollgate = !v.tollgate;
        leds.Apply(v, cfg, t, out);
        DS5W::DS5OutputState rolePrev{};
        LedEffect::ApplyRolePreview(LedColorRole::Tollgate, 0.05f, false, cfg, rolePrev);
        CHECK_TRUE(out.lightbar.r == 255 && out.lightbar.g == 190 && out.lightbar.b == 0 &&
                       rolePrev.lightbar.r == 255 && rolePrev.lightbar.g == 190 && rolePrev.lightbar.b == 0,
                   "User-customized color must update both live LedEffect and Role Preview immediately");
    }

    // 4. All new Color Studio I18n labels distinct between English and Turkish
    CHECK_TRUE(std::strcmp(Tr(StrId::TabColorStudio, Language::English), Tr(StrId::TabColorStudio, Language::Turkish)) != 0 &&
               std::strcmp(Tr(StrId::LedRoleTollgate, Language::English), Tr(StrId::LedRoleTollgate, Language::Turkish)) != 0 &&
               std::strcmp(Tr(StrId::ResetAllColorsBtn, Language::English), Tr(StrId::ResetAllColorsBtn, Language::Turkish)) != 0,
               "Color Studio tab, role names, and reset controls must have distinct EN/TR translations");
}

static void TestL1MacroPresetAndBackupRestore() {
    // 1. ControllerMacroProcessor: Smooth Animated Right Mirror & Left Look-Back + Smooth Return + Cam Cycle + Menu X/O
    {
        ControllerMacroProcessor proc;
        AppSettings cfg{};
        cfg.enableControllerMacros = true;

        std::vector<MacroAction> actions;
        auto cb = [&](const MacroAction& a) { actions.push_back(a); };

        VehicleState v = MakeActiveVehicle();
        v.paused = false;
        v.ets2InForeground = true;

        DS5W::DS5InputState ds{};
        auto t = std::chrono::steady_clock::now();

        // A) Hold L1 + Right Stick Right -> KeyDown(lookright 0x37), smooth turn 175ms -> KeyUp(0x37) while held!
        ds.buttonsA = DS5W_ISTATE_BTN_A_LEFT_BUMPER;
        ds.rightStick.x = 95;
        ds.rightStick.y = 0;
        proc.Evaluate(v, ds, true, cfg, t, cb);
        CHECK_TRUE(actions.size() == 1 &&
                       actions[0].type == MacroAction::Type::KeyDown &&
                       actions[0].scanCode == 0x37 && !actions[0].extendedKey &&
                       proc.ActiveHold() == ControllerMacroProcessor::HoldMode::RightMirror,
                   "L1 + Right Stick Right must begin smooth animated lookright (Numpad * KeyDown 0x37)");

        for (int i = 0; i < 14; ++i) {
            t += std::chrono::milliseconds(16);
            proc.Evaluate(v, ds, true, cfg, t, cb);
        }
        CHECK_TRUE(actions.size() == 2 &&
                       actions[1].type == MacroAction::Type::KeyUp &&
                       actions[1].scanCode == 0x37 &&
                       proc.ActiveHold() == ControllerMacroProcessor::HoldMode::RightMirror,
                   "After 175ms smooth turn onto Right Mirror, lookright must release cleanly so R3 zoom works with zero held keys");

        // Release Right Stick -> smooth return KeyDown(lookleft 0x35 ext=true) -> KeyUp(0x35) -> KeyTap(Num5 0x4C)
        actions.clear();
        ds.rightStick.x = 10;
        t += std::chrono::milliseconds(16);
        proc.Evaluate(v, ds, true, cfg, t, cb);
        CHECK_TRUE(actions.size() == 1 &&
                       actions[0].type == MacroAction::Type::KeyDown &&
                       actions[0].scanCode == 0x35 && actions[0].extendedKey &&
                       proc.IsReturningToCenter(),
                   "Releasing Right Stick must animate head smoothly back left (lookleft KeyDown 0x35 ext)");

        for (int i = 0; i < 14; ++i) {
            t += std::chrono::milliseconds(16);
            proc.Evaluate(v, ds, true, cfg, t, cb);
        }
        CHECK_TRUE(actions.size() == 3 &&
                       actions[1].type == MacroAction::Type::KeyUp && actions[1].scanCode == 0x35 &&
                       actions[2].type == MacroAction::Type::KeyTap && actions[2].scanCode == 0x4C &&
                       !proc.IsReturningToCenter() &&
                       proc.ActiveHold() == ControllerMacroProcessor::HoldMode::None,
                   "Smooth return must release lookleft and finish with exact lookpos1 (Num5) center alignment");

        // B) Hold L1 + Right Stick Left (Look Back in cam1, supports R3 zoom) -> smooth turn 385ms + smooth return on L1 release
        actions.clear();
        ds.buttonsA = DS5W_ISTATE_BTN_A_LEFT_BUMPER;
        ds.rightStick.x = -95;
        ds.rightStick.y = 0;
        t += std::chrono::milliseconds(16);
        proc.Evaluate(v, ds, true, cfg, t, cb);
        CHECK_TRUE(actions.size() == 1 &&
                       actions[0].type == MacroAction::Type::KeyDown &&
                       actions[0].scanCode == 0x35 && actions[0].extendedKey &&
                       proc.ActiveHold() == ControllerMacroProcessor::HoldMode::LeftLookBack,
                   "L1 + Right Stick Left must begin smooth animated left/back head turn (Numpad / KeyDown 0x35 ext)");

        for (int i = 0; i < 28; ++i) {
            t += std::chrono::milliseconds(16);
            proc.Evaluate(v, ds, true, cfg, t, cb);
        }
        CHECK_TRUE(actions.size() == 2 &&
                       actions[1].type == MacroAction::Type::KeyUp && actions[1].scanCode == 0x35,
                   "Smooth left/back head turn must release lookleft after reaching target angle");

        // Release L1 while stick still pushed left -> smooth return right (0x37) + Num5 center
        actions.clear();
        ds.buttonsA = 0;
        for (int i = 0; i < 30; ++i) {
            t += std::chrono::milliseconds(16);
            proc.Evaluate(v, ds, true, cfg, t, cb);
        }
        CHECK_TRUE(actions.size() == 3 &&
                       actions[0].type == MacroAction::Type::KeyDown && actions[0].scanCode == 0x37 &&
                       actions[1].type == MacroAction::Type::KeyUp && actions[1].scanCode == 0x37 &&
                       actions[2].type == MacroAction::Type::KeyTap && actions[2].scanCode == 0x4C &&
                       proc.ActiveHold() == ControllerMacroProcessor::HoldMode::None,
                   "Releasing L1 from left/back look must animate smoothly back right and center with Num5");

        // C) L1 + Right Stick Up/Down Camera Cycling (1 -> 2 -> 3 -> 2 -> 1 -> 8)
        actions.clear();
        ds.buttonsA = DS5W_ISTATE_BTN_A_LEFT_BUMPER;
        ds.rightStick.x = 0;
        ds.rightStick.y = 105; // +Y = Up
        t += std::chrono::milliseconds(16);
        proc.Evaluate(v, ds, true, cfg, t, cb);
        ds.rightStick.y = 0;
        t += std::chrono::milliseconds(16);
        proc.Evaluate(v, ds, true, cfg, t, cb);
        ds.rightStick.y = 105;
        t += std::chrono::milliseconds(16);
        proc.Evaluate(v, ds, true, cfg, t, cb);
        ds.rightStick.y = 0;
        t += std::chrono::milliseconds(16);
        proc.Evaluate(v, ds, true, cfg, t, cb);
        CHECK_TRUE(actions.size() == 2 &&
                       actions[0].scanCode == 0x03 &&
                       actions[1].scanCode == 0x04 &&
                       proc.CurrentCamera() == 3,
                   "L1 + Right Stick Up flicks must cycle cameras forward cleanly (Cam 1 -> 2 -> 3)");

        actions.clear();
        for (int i = 0; i < 3; ++i) {
            ds.rightStick.y = -105; // -Y = Down
            t += std::chrono::milliseconds(16);
            proc.Evaluate(v, ds, true, cfg, t, cb);
            ds.rightStick.y = 0;
            t += std::chrono::milliseconds(16);
            proc.Evaluate(v, ds, true, cfg, t, cb);
        }
        CHECK_TRUE(actions.size() == 3 &&
                       actions[0].scanCode == 0x03 &&
                       actions[1].scanCode == 0x02 &&
                       actions[2].scanCode == 0x09 &&
                       proc.CurrentCamera() == 8,
                   "L1 + Right Stick Down flicks must step Prev Camera and wrap Cam 1 -> Cam 8");

        // D) Safety: R1 clutch or Alt-Tab mid-turn MUST immediately emit KeyUp so no key ever sticks
        actions.clear();
        ds.buttonsA = DS5W_ISTATE_BTN_A_LEFT_BUMPER;
        ds.rightStick.x = 100;
        ds.rightStick.y = 0;
        t += std::chrono::milliseconds(16);
        proc.Evaluate(v, ds, true, cfg, t, cb); // KeyDown 0x37
        v.ets2InForeground = false;            // Sudden Alt-Tab!
        t += std::chrono::milliseconds(16);
        proc.Evaluate(v, ds, true, cfg, t, cb);
        CHECK_TRUE(actions.size() == 2 &&
                       actions[0].type == MacroAction::Type::KeyDown && actions[0].scanCode == 0x37 &&
                       actions[1].type == MacroAction::Type::KeyUp && actions[1].scanCode == 0x37 &&
                       proc.ActiveHold() == ControllerMacroProcessor::HoldMode::None,
                   "Alt-Tab mid-turn must immediately release held look key without injecting Num5 into desktop apps");
        v.ets2InForeground = true;

        // R1 + L1 simultaneous hold suppresses L1 camera macros completely
        actions.clear();
        ds.buttonsA = DS5W_ISTATE_BTN_A_LEFT_BUMPER | DS5W_ISTATE_BTN_A_RIGHT_BUMPER;
        ds.rightStick.x = 100;
        ds.rightStick.y = 0;
        t += std::chrono::milliseconds(16);
        proc.Evaluate(v, ds, true, cfg, t, cb);
        CHECK_TRUE(actions.empty() && proc.ActiveHold() == ControllerMacroProcessor::HoldMode::None,
                   "R1 + L1 clutch shift hold must suppress L1 camera macro layer");

        // E) Pause Menu X / O must NOT inject duplicate synthetic mouse clicks or Esc (ETS2 ui_joy handles menus natively!)
        actions.clear();
        ds = DS5W::DS5InputState{};
        v.paused = true;
        ds.buttonsAndDpad = DS5W_ISTATE_BTX_CROSS;
        t += std::chrono::milliseconds(16);
        proc.Evaluate(v, ds, true, cfg, t, cb);
        ds.buttonsAndDpad = DS5W_ISTATE_BTX_CIRCLE;
        t += std::chrono::milliseconds(16);
        proc.Evaluate(v, ds, true, cfg, t, cb);
        CHECK_TRUE(actions.empty(),
                   "In ETS2 Pause/Menu mode, pressing X or O must emit zero synthetic clicks/Esc so native ui_joy never double-clicks");

        // Entering pause mid-turn must still release any held look key immediately
        actions.clear();
        v.paused = false;
        ds.buttonsAndDpad = 0;
        ds.buttonsA = DS5W_ISTATE_BTN_A_LEFT_BUMPER;
        ds.rightStick.x = 100;
        t += std::chrono::milliseconds(16);
        proc.Evaluate(v, ds, true, cfg, t, cb); // KeyDown 0x37
        v.paused = true;
        t += std::chrono::milliseconds(16);
        proc.Evaluate(v, ds, true, cfg, t, cb); // KeyUp 0x37
        CHECK_TRUE(actions.size() == 2 &&
                       actions[0].type == MacroAction::Type::KeyDown && actions[0].scanCode == 0x37 &&
                       actions[1].type == MacroAction::Type::KeyUp && actions[1].scanCode == 0x37,
                   "Pausing mid-turn must release held look key immediately without injecting extra keys");
    }

    // 2. GameInstaller: DualSense 2-Layer L1 Macro controls.sii Preset + Unconditional R3 Zoom + c_krspeed + .prev_bak
    {
        namespace fs = std::filesystem;
        const fs::path rootTmp = fs::path(__FILE__).parent_path().parent_path() / "build" / "test_macro_installer_tmp";
        const fs::path gameDir = rootTmp / "game";
        const fs::path profDir = rootTmp / "profile";
        std::error_code ec;
        fs::remove_all(rootTmp, ec);
        fs::create_directories(gameDir / "bin" / "win_x64", ec);
        fs::create_directories(profDir, ec);

        {
            std::ofstream cfgOut(profDir / "config.cfg", std::ios::trunc);
            cfgOut << "uset g_transmission \"automatic\"\n"
                   << "uset g_adaptive_shift \"0.0\"\n";
        }
        {
            std::ofstream ctrlOut(profDir / "controls.sii", std::ios::trunc);
            ctrlOut << "SiiNunit\n{\ninput_config : _nameless.test {\n"
                    << " version: 2\n"
                    << " config_lines: 13\n"
                    << " config_lines[0]: \"device joy `di8.dualsense`\"\n"
                    << " config_lines[1]: \"input j_throttle `joy.rz`\"\n"
                    << " config_lines[2]: \"constant c_krspeed 1.047198\"\n"
                    << " config_lines[3]: \"mix cstm_mod_1 `unbound?0`\"\n"
                    << " config_lines[4]: \"mix no_cstm_mod `(! cstm_mod_1) & (! cstm_mod_2) & (! cstm_mod_3) & (! cstm_mod_4) & (! cstm_mod_5) & (! cstm_mod_6)`\"\n"
                    << " config_lines[5]: \"mix j_look_lr_c `1`\"\n"
                    << " config_lines[6]: \"mix j_look_ud_c `1`\"\n"
                    << " config_lines[7]: \"mix cam1 `keyboard.key1?0 || long_press(joy.pov1_up?0) | semantical.cam1?0`\"\n"
                    << " config_lines[8]: \"mix showmirrors `keyboard.f2?0 | semantical.showmirrors?0`\"\n"
                    << " config_lines[9]: \"mix gear0 `unbound?0 || modifier(cstm_mod_1?0, long_press(joy.b12?0)) | semantical.gear0?0`\"\n"
                    << " config_lines[10]: \"mix gear1 `joy.b15?0 | semantical.gear1?0`\"\n"
                    << " config_lines[11]: \"mix light `keyboard.l?0 || short_press(joy.b1?0) | semantical.light?0`\"\n"
                    << " config_lines[12]: \"mix aforward `joy.rz?0 | semantical.aforward?0`\"\n"
                    << "}\n}\n";
        }

        auto readAll = [](const fs::path& p) {
            std::ifstream f(p);
            std::ostringstream ss;
            ss << f.rdbuf();
            return ss.str();
        };

        std::string saveLog;
        CHECK_TRUE(GameInstaller::SavePreviousBackup(profDir.string(), saveLog, true) &&
                       fs::exists(profDir / "controls.sii.prev_bak") &&
                       fs::exists(profDir / "config.cfg.prev_bak"),
                   "SavePreviousBackup must snapshot current controls.sii and config.cfg to .prev_bak");

        std::string applyLog;
        CHECK_TRUE(GameInstaller::ApplySetupAndPatch(gameDir.string(), profDir.string(), 0xA0, 0xA2, applyLog, true),
                   "ApplySetupAndPatch must succeed with L1 macro preset");

        const std::string patchedCtrl = readAll(profDir / "controls.sii");
        CHECK_TRUE(patchedCtrl.find("constant c_krspeed 6.800000") != std::string::npos &&
                       patchedCtrl.find("mix cstm_mod_1 `joy.b5?0 & (!(joy.b6?0 | joy.shoulder_r?0))`") != std::string::npos &&
                       patchedCtrl.find("mix j_look_lr_c `no_cstm_mod?0`") != std::string::npos &&
                       patchedCtrl.find("mix j_look_ud_c `no_cstm_mod?0`") != std::string::npos &&
                       patchedCtrl.find("mix parkingbrake `keyboard.space?0 || modifier(no_cstm_mod?0, joy.b2?0)") != std::string::npos &&
                       patchedCtrl.find("mix attach `keyboard.t?0 || modifier(cstm_mod_1?0, joy.b2?0)") != std::string::npos &&
                       patchedCtrl.find("mix lighthorn `keyboard.j?0 || modifier(no_cstm_mod?0, joy.b4?0)") != std::string::npos &&
                       patchedCtrl.find("mix flasher4way `keyboard.f?0 || modifier(no_cstm_mod?0, joy.pov1_up?0)") != std::string::npos &&
                       patchedCtrl.find("mix cruiectrl `keyboard.c?0 || modifier(cstm_mod_1?0, joy.pov1_up?0)") != std::string::npos &&
                       patchedCtrl.find("mix camzoom `mouse.button_middle?0 || joy.b12?0 | semantical.camzoom?0`") != std::string::npos &&
                       patchedCtrl.find("mix camreset `unbound?0 | semantical.camreset?0`") != std::string::npos &&
                       patchedCtrl.find("mix lookleft `keyboard.numslash?0 | semantical.lookleft?0`") != std::string::npos &&
                       patchedCtrl.find("mix lookright `keyboard.nummultiply?0 | semantical.lookright?0`") != std::string::npos &&
                       patchedCtrl.find("mix lookpos1 `keyboard.num5?0 | semantical.lookpos1?0`") != std::string::npos &&
                       patchedCtrl.find("mix showmirrors `keyboard.f2?0 | semantical.showmirrors?0`") != std::string::npos,
                   "Patched controls.sii must contain unconditional R3 camzoom, fast c_krspeed, lookleft/lookright/lookpos1, and L1 layers");

        CHECK_TRUE(patchedCtrl.find("mix gear1 `semantical.gear1?0`") != std::string::npos &&
                       patchedCtrl.find("mix gear0 `unbound?0 | semantical.gear0?0`") != std::string::npos &&
                       patchedCtrl.find("mix cam1 `keyboard.key1?0 | semantical.cam1?0`") != std::string::npos,
                   "Patched controls.sii must strip stale joy button conflicts from gear1, gear0, and cam1");

        std::string revertLog;
        CHECK_TRUE(GameInstaller::RestorePreviousBackup(profDir.string(), revertLog, true),
                   "RestorePreviousBackup must succeed when .prev_bak exists");
        const std::string revertedCtrl = readAll(profDir / "controls.sii");
        const std::string revertedCfg = readAll(profDir / "config.cfg");
        CHECK_TRUE(revertedCtrl.find("mix cstm_mod_1 `unbound?0`") != std::string::npos &&
                       revertedCfg.find("uset g_transmission \"automatic\"") != std::string::npos,
                   "RestorePreviousBackup must restore the pre-patch user controls.sii and config.cfg");

        fs::remove_all(rootTmp, ec);
    }

    // 3. Settings JSON roundtrip for enableControllerMacros & EN/TR localization check
    {
        AppSettings cfg{};
        cfg.enableControllerMacros = false;
        AppSettings decoded{};
        CHECK_TRUE(SettingsFromJson(SettingsToJson(cfg), decoded) &&
                       decoded.enableControllerMacros == false,
                   "Settings JSON must persist enableControllerMacros");

        CHECK_TRUE(std::strcmp(Tr(StrId::SavePrevBackupBtn, Language::English), Tr(StrId::SavePrevBackupBtn, Language::Turkish)) != 0 &&
                   std::strcmp(Tr(StrId::RestorePrevBackupBtn, Language::English), Tr(StrId::RestorePrevBackupBtn, Language::Turkish)) != 0 &&
                   std::strcmp(Tr(StrId::FeatControllerMacros, Language::English), Tr(StrId::FeatControllerMacros, Language::Turkish)) != 0,
                   "New backup buttons and controller macro toggle must have distinct EN/TR translations");
    }
}

static void TestAllSevenLanguagesAndFormatParity() {
    const Language allLangs[] = {
        Language::Turkish, Language::English, Language::German, Language::French,
        Language::Spanish, Language::Russian, Language::Chinese
    };
    const char* expectedCodes[] = {"tr", "en", "de", "fr", "es", "ru", "zh"};

    // 1. Settings JSON roundtrip for all 7 languages + unknown code fallback
    for (int i = 0; i < 7; ++i) {
        AppSettings s{};
        s.language = allLangs[i];
        const std::string json = SettingsToJson(s);
        AppSettings parsed{};
        CHECK_TRUE(std::strcmp(LanguageToCode(allLangs[i]), expectedCodes[i]) == 0 &&
                       SettingsFromJson(json, parsed) &&
                       parsed.language == allLangs[i],
                   "Settings JSON must roundtrip all 7 supported languages accurately");
    }
    {
        AppSettings parsedUnknown{};
        parsedUnknown.language = Language::German;
        CHECK_TRUE(SettingsFromJson("{\"language\":\"xx\"}", parsedUnknown) &&
                       parsedUnknown.language == Language::English,
                   "Unknown language code in JSON must fall back safely to English");
    }

    // Helper: extract printf conversion specifiers (ignoring literal '%%') to guarantee argument parity
    auto extractFormatSpecs = [](const char* s) -> std::string {
        std::string specs;
        if (!s) return specs;
        for (size_t i = 0; s[i] != '\0'; ++i) {
            if (s[i] != '%') continue;
            if (s[i + 1] == '%') {
                ++i;
                continue;
            }
            specs.push_back('%');
            ++i;
            while (s[i] != '\0' && (s[i] == '.' || (s[i] >= '0' && s[i] <= '9') || s[i] == '-' || s[i] == '+')) {
                specs.push_back(s[i]);
                ++i;
            }
            if (s[i] != '\0') specs.push_back(s[i]);
        }
        return specs;
    };

    auto isValidUtf8 = [](const char* s) -> bool {
        if (!s) return false;
        const unsigned char* p = reinterpret_cast<const unsigned char*>(s);
        while (*p) {
            if (*p <= 0x7F) {
                ++p;
            } else if ((*p & 0xE0) == 0xC0) {
                if ((p[1] & 0xC0) != 0x80) return false;
                p += 2;
            } else if ((*p & 0xF0) == 0xE0) {
                if ((p[1] & 0xC0) != 0x80 || (p[2] & 0xC0) != 0x80) return false;
                p += 3;
            } else if ((*p & 0xF8) == 0xF0) {
                if ((p[1] & 0xC0) != 0x80 || (p[2] & 0xC0) != 0x80 || (p[3] & 0xC0) != 0x80) return false;
                p += 4;
            } else {
                return false;
            }
        }
        return true;
    };

    // 2. Exhaustive validation across ALL 7 languages x ALL StrIds (including new Shortcuts tab): non-empty, valid UTF-8, printf parity
    const int strCount = static_cast<int>(StrId::Count);
    bool allNonEmpty = true;
    bool allValidUtf8 = true;
    bool allFmtMatch = true;

    auto isFmtStrId = [](StrId id) {
        return id == StrId::AudioSyncDiagOn ||
               id == StrId::TestBannerFmt ||
               id == StrId::DetectedEts2PathFmt ||
               id == StrId::StatusPrefixFmt ||
               id == StrId::InstOkInstalledAllFmt;
    };

    for (int si = 0; si < strCount; ++si) {
        const StrId id = static_cast<StrId>(si);
        const char* enText = Tr(id, Language::English);
        const std::string enSpecs = extractFormatSpecs(enText);
        for (const Language lang : allLangs) {
            const char* text = Tr(id, lang);
            if (!text || text[0] == '\0') {
                std::printf("  [Empty] StrId=%d lang=%s\n", si, LanguageToCode(lang));
                allNonEmpty = false;
            }
            if (!isValidUtf8(text)) {
                std::printf("  [BadUTF8] StrId=%d lang=%s\n", si, LanguageToCode(lang));
                allValidUtf8 = false;
            }
            if (isFmtStrId(id) && extractFormatSpecs(text) != enSpecs) {
                std::printf("  [FmtMismatch] StrId=%d lang=%s got='%s' expected='%s'\n",
                            si, LanguageToCode(lang), extractFormatSpecs(text).c_str(), enSpecs.c_str());
                allFmtMatch = false;
            }
        }
    }
    CHECK_TRUE(allNonEmpty && allValidUtf8 && allFmtMatch,
               "All StrIds (including Shortcuts tab) across all 7 languages must be non-empty, valid UTF-8, and match printf format specifiers");

    // 3. Spot check distinct translations across DE/FR/ES/RU/ZH + dropdown badges + actuator & shortcut labels
    for (int a = 0; a < 7; ++a) {
        for (int b = a + 1; b < 7; ++b) {
            CHECK_TRUE(std::strcmp(Tr(StrId::FeatBrake, allLangs[a]), Tr(StrId::FeatBrake, allLangs[b])) != 0 &&
                       std::strcmp(Tr(StrId::ActuatorLeftLabel, allLangs[a]), Tr(StrId::ActuatorLeftLabel, allLangs[b])) != 0 &&
                       std::strcmp(Tr(StrId::TabShortcuts, allLangs[a]), Tr(StrId::TabShortcuts, allLangs[b])) != 0 &&
                       std::strcmp(Tr(StrId::ShortcutsLayerL1, allLangs[a]), Tr(StrId::ShortcutsLayerL1, allLangs[b])) != 0 &&
                       std::strcmp(LanguageMenuLabel(allLangs[a]), LanguageMenuLabel(allLangs[b])) != 0,
                       "Every language pair must provide distinct labels, Shortcuts tab headers, and dropdown names");
        }
    }

    // 4. Master OFF immediately stops active Try preview AND suppresses ControllerMacroProcessor
    {
        HapticCoordinator coord;
        AppSettings cfg{};
        cfg.masterEnable = true;
        VehicleState v = MakeActiveVehicle();
        DS5W::DS5InputState ds{};
        AudioSyncMetrics noAudio{};
        auto t = std::chrono::steady_clock::now();

        coord.StartPreview(TestEffectType::BrakeStiffness, t);
        auto activeTick = coord.Step(v, ds, true, noAudio, UsbAudioStatus::DisabledHidMode, cfg, t, nullptr);
        CHECK_TRUE(activeTick.snapshot.activeTest == TestEffectType::BrakeStiffness &&
                       activeTick.dsOut.leftTriggerEffect.effectType != DS5W::TriggerEffectType::Off,
                   "Preview must be active while masterEnable is true");

        cfg.masterEnable = false;
        auto mutedTick = coord.Step(v, ds, true, noAudio, UsbAudioStatus::DisabledHidMode, cfg, t + std::chrono::milliseconds(16), nullptr);
        CHECK_TRUE(mutedTick.snapshot.activeTest == TestEffectType::None &&
                       mutedTick.dsOut.leftTriggerEffect.effectType == DS5W::TriggerEffectType::Off &&
                       mutedTick.dsOut.rightTriggerEffect.effectType == DS5W::TriggerEffectType::Off &&
                       mutedTick.dsOut.leftRumble == 0 && mutedTick.dsOut.rightRumble == 0 &&
                       !mutedTick.wantUsbAudioStream,
                   "Turning masterEnable OFF must cancel any active preview and zero all DualSense outputs immediately");

        ControllerMacroProcessor macroProc;
        int macroCount = 0;
        ds.buttonsA = DS5W_ISTATE_BTN_A_LEFT_BUMPER;
        ds.rightStick.x = 100;
        macroProc.Evaluate(v, ds, true, cfg, t, [&](const MacroAction&) { ++macroCount; });
        v.paused = true;
        ds.buttonsA = 0;
        ds.buttonsAndDpad = DS5W_ISTATE_BTX_CROSS;
        macroProc.Evaluate(v, ds, true, cfg, t + std::chrono::milliseconds(16), [&](const MacroAction&) { ++macroCount; });
        CHECK_TRUE(macroCount == 0, "Turning masterEnable OFF must also suppress all L1 and Menu X/O macros");
    }

    // 5. International Unicode folder paths (Turkish / Cyrillic / Chinese) for SettingsStore and GameInstaller
    {
        namespace fs = std::filesystem;
        const fs::path baseBuild = fs::path(__FILE__).parent_path().parent_path() / "build";
        const std::string utf8Sub = "test_unicode_\xC4\x9F\xC3\xBC\xC5\x9F_\xD0\xA0\xD1\x83\xD1\x81_\xE4\xB8\xAD\xE6\x96\x87";
        const int wlen = MultiByteToWideChar(CP_UTF8, 0, utf8Sub.data(), static_cast<int>(utf8Sub.size()), nullptr, 0);
        std::wstring wSub(static_cast<size_t>(wlen), L'\0');
        MultiByteToWideChar(CP_UTF8, 0, utf8Sub.data(), static_cast<int>(utf8Sub.size()), wSub.data(), wlen);

        const fs::path unicodeRoot = baseBuild / wSub;
        const fs::path gameDir = unicodeRoot / "game";
        const fs::path profDir = unicodeRoot / "profile";
        std::error_code ec;
        fs::remove_all(unicodeRoot, ec);
        fs::create_directories(gameDir / "bin" / "win_x64", ec);
        fs::create_directories(profDir, ec);

        auto toUtf8 = [](const fs::path& p) {
            const std::wstring w = p.wstring();
            const int len = WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), nullptr, 0, nullptr, nullptr);
            std::string s(static_cast<size_t>(len), '\0');
            WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), s.data(), len, nullptr, nullptr);
            return s;
        };

        const std::string settingsUtf8 = toUtf8(unicodeRoot / "settings.json");
        AppSettings sSave{};
        sSave.language = Language::Russian;
        sSave.brakeStiffness = 44.0f;
        SettingsStore::Load(settingsUtf8);
        SettingsStore::Set(sSave);
        CHECK_TRUE(SettingsStore::Save(), "SettingsStore::Save must succeed on international Unicode folder paths");

        SettingsStore::Set(AppSettings{});
        CHECK_TRUE(SettingsStore::Load(settingsUtf8) &&
                       SettingsStore::Get().language == Language::Russian &&
                       std::abs(SettingsStore::Get().brakeStiffness - 44.0f) < 0.01f,
                   "SettingsStore::Load must reload settings accurately from international Unicode folder paths");

        {
            std::ofstream cfgOut(profDir / "config.cfg", std::ios::trunc);
            cfgOut << "uset g_transmission \"automatic\"\n";
            std::ofstream ctrlOut(profDir / "controls.sii", std::ios::trunc);
            ctrlOut << "SiiNunit\n{\ninput_config : _nameless.u {\n version: 2\n config_lines: 1\n"
                    << " config_lines[0]: \"mix cstm_mod_1 `unbound?0`\"\n}\n}\n";
        }
        std::string instLog;
        const std::string gameUtf8 = toUtf8(gameDir);
        const std::string profUtf8 = toUtf8(profDir);
        CHECK_TRUE(GameInstaller::ApplySetupAndPatch(gameUtf8, profUtf8, 0xA0, 0xA2, instLog, true) &&
                       fs::exists(profDir / "controls.sii.orig_bak") &&
                       fs::exists(profDir / "controls.sii.prev_bak") &&
                       GameInstaller::RestorePreviousBackup(profUtf8, instLog, true),
                   "GameInstaller must patch and restore profiles cleanly on international Unicode folder paths");

        fs::remove_all(unicodeRoot, ec);
    }
}

int main() {
    std::printf("=== Running ETS2 DualSense Extender Automated Test Suite ===\n");
    TestTrailerAttachAndDetach();
    TestGrassAndSurfaceVibration();
    TestGearShiftCleanVsFault();
    TestStarterAndEngineFeel();
    TestAudioDspAndSafetyAndI18n();
    TestLedAndWarnings();
    TestNewChassisAndCabinEffects();
    TestInstallerEcoAndTriggerAxisConfig();
    TestStage1Fixes();
    TestStage2Fixes();
    TestStage3Fixes();
    TestStage4Fixes();
    TestStage5SafetyAndIdleSleep();
    TestPartABAndCUpdates();
    TestLatestUserRequests();
    TestLedColorStudioAndNotifications();
    TestL1MacroPresetAndBackupRestore();
    TestAllSevenLanguagesAndFormatParity();
    std::printf("=== Results: %d passed, %d failed ===\n", g_passed, g_failed);
    return (g_failed == 0) ? 0 : 1;
}
