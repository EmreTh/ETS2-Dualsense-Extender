#include "i18n/I18n.h"
#include "i18n/I18nLocales.h"

namespace {
struct LanguageUiMeta {
    Language lang;
    const char* shortBadge;
    const char* menuLabel;
};

constexpr LanguageUiMeta kLanguageMeta[] = {
    {Language::English, "ENG", "ENG  (English)"},
    {Language::Turkish, "TR",  "TR   (Türkçe)"},
    {Language::German,  "DE",  "DE   (Deutsch)"},
    {Language::French,  "FR",  "FR   (Français)"},
    {Language::Spanish, "ES",  "ES   (Español)"},
    {Language::Russian, "RU",  "RU   (Русский)"},
    {Language::Chinese, "ZH",  "ZH   (简体中文)"},
};

const char* TrEnTr(StrId id, bool en) {
    switch (id) {
        case StrId::WindowTitle:
            return en ? "ETS2 DualSense Extender"
                      : "ETS2 DualSense Extender";
        case StrId::TelemetryActive:
            return en ? "ETS2 Active" : "ETS2 Aktif";
        case StrId::TelemetryWaiting:
            return en ? "Waiting ETS2" : "ETS2 Bekleniyor";
        case StrId::ControllerConnected:
            return en ? "DualSense Ready" : "DualSense Hazır";
        case StrId::ControllerDisconnected:
            return en ? "Controller Offline" : "Kontrolcü Yok";
        case StrId::MasterOn:
            return en ? "HAPTICS ON" : "HAPTİK AÇIK";
        case StrId::MasterOff:
            return en ? "PAUSED" : "DURAKLATILDI";
        case StrId::OutputModeLabel:
            return en ? "Output Mode:" : "Çıkış Modu:";
        case StrId::OutputModeHid:
            return en ? "Smart HID (USB & DS5 Bridge Wireless)" : "Akıllı HID (USB ve DS5 Bridge Kablosuz)";
        case StrId::OutputModeUsbAudio:
            return en ? "USB Audio Ch 3-4 VCM (Cable HD)" : "USB Ses Kanal 3-4 VCM (Kablo HD)";
        case StrId::UsbAudioTestBtn:
            return en ? "Test Ch 3-4" : "Ch 3-4 Test";
        case StrId::UsbAudioStatusHid:
            return en ? "HID Mode" : "HID Modu";
        case StrId::UsbAudioStatus4Ch:
            return en ? "4Ch VCM Audio" : "4-Kanal VCM Ses";
        case StrId::UsbAudioStatusFallback:
            return en ? "HID Fallback" : "HID Yedek";

        case StrId::R1Held:
            return en ? "HELD" : "BASILI";
        case StrId::R1Free:
            return en ? "Free" : "Serbest";
        case StrId::TrailerAttached:
            return en ? "Attached" : "Takılı";
        case StrId::TrailerDetached:
            return en ? "Detached" : "Ayrık";

        case StrId::HideToTrayBtn:
            return en ? "To Tray" : "Tepsiye Al";
        case StrId::TrayMenuRestore:
            return en ? "Show / Restore Window" : "Pencereyi Göster";
        case StrId::TrayMenuMasterOn:
            return en ? "Master Haptics: ON (Click to Turn OFF)" : "Ana Haptik: AÇIK (Kapatmak İçin Tıkla)";
        case StrId::TrayMenuMasterOff:
            return en ? "Master Haptics: OFF (Click to Turn ON)" : "Ana Haptik: KAPALI (Açmak İçin Tıkla)";
        case StrId::TrayMenuExit:
            return en ? "Exit Completely" : "Tamamen Çıkış";

        case StrId::AudioSyncDiagOn:
            return en ? "Audio Sync: ACTIVE (Bass %.0f%% | Texture %.0f%%)"
                      : "Ses Senkronu: AKTİF (Bas %%%.0f | Doku %%%.0f)";
        case StrId::AudioSyncDiagOff:
            return en ? "Audio Sync: Standby" : "Ses Senkronu: Beklemede";
        case StrId::TestBannerFmt:
            return en ? "PREVIEW ACTIVE (%.1fs)  %s" : "ÖNİZLEME AKTİF (%.1f sn)  %s";
        case StrId::GearShiftTestHint:
            return en ? "- Hold R1 and pull R2 (Up) or L2 (Down) past the break wall"
                      : "- R1 basılı tutarak R2 (Vites+) veya L2 (Vites-) kırılma duvarını test edin";
        case StrId::TwoStageTestHint:
            return en ? "- Squeeze L2/R2 slowly 0%->100% to feel the Stage 2 split"
                      : "- L2/R2 tetiklerini %0->%100 sıkarak 2. kademe geçişini hissedin";

        case StrId::ResetDefaultsBtn:
            return en ? "Reset to Defaults" : "Varsayılana Sıfırla";
        case StrId::TryBtn:
            return en ? "Try" : "Dene";

        // Tabs & Cards
        case StrId::TabTriggers:
            return en ? "Triggers & Pedals" : "Tetikler ve Pedallar";
        case StrId::TabShifterEngine:
            return en ? "Shifter & Engine" : "Vites ve Motor";
        case StrId::TabRoadCabinAudio:
            return en ? "Road, Cabin & Audio" : "Yol, Kabin ve Ses";
        case StrId::TabLeds:
            return en ? "LEDs & Alerts" : "LED ve Uyarılar";
        case StrId::TabColorStudio:
            return en ? "Color Studio" : "Renk Stüdyosu";
        case StrId::TabSetup:
            return en ? "ETS2 Setup" : "ETS2 Kurulum";
        case StrId::TabShortcuts:
            return en ? "Shortcuts" : "Kısayollar";

        case StrId::CardBrakingSafety:
            return en ? "Braking & Trigger Safety (L2)" : "Fren Sistemi ve Güvenlik (L2)";
        case StrId::CardThrottleTraction:
            return en ? "Throttle & Traction (R2)" : "Gaz ve Çekiş Fiziği (R2)";
        case StrId::CardTwoStage:
            return en ? "Two-Stage Progressive Pedals (L2 / R2)" : "İki Kademeli Hassas Pedallar (L2 / R2)";
        case StrId::CardSequentialShifter:
            return en ? "Sequential Clutch Shifting (R1 + R2 / L2)" : "Sıralı Debriyaj Vites Sistemi (R1 + R2 / L2)";
        case StrId::CardEngineStarter:
            return en ? "Engine, Starter & Rev Limiter" : "Motor, Marş ve Devir Kesici";
        case StrId::CardRoadChassis:
            return en ? "Road Surface & Chassis Physics" : "Yol Zemini ve Şasi Fiziği";
        case StrId::CardCabinAux:
            return en ? "Cabin Relays & Refueling" : "Kabin Röleleri ve Yakıt Dolumu";
        case StrId::CardAudioOutput:
            return en ? "Controller Output & WASAPI Audio Sync" : "Çıkış Modu ve WASAPI Ses Senkronu";
        case StrId::CardLedsAlerts:
            return en ? "DualSense Lightbar, Fuel Gauge & Warning LEDs" : "DualSense Lightbar, Yakıt ve Uyarı LED'leri";
        case StrId::CardColorPaletteList:
            return en ? "DualSense Lightbar Color Map" : "DualSense Lightbar Renk Haritası";
        case StrId::CardColorEditor:
            return en ? "Square Color Picker & Code Input" : "Kare Renk Seçici ve Renk Kodu";
        case StrId::CardInstaller:
            return en ? "Safe ETS2 Plugin & Profile Configurator" : "Güvenli ETS2 Eklenti ve Profil Yapılandırıcı";

        // Features
        case StrId::FeatBrake:
            return en ? "Brake Resistance (L2)" : "Fren Direnci (L2)";
        case StrId::FeatAbs:
            return en ? "ABS Pedal Pulse (L2)" : "ABS Vuruntusu (L2)";
        case StrId::FeatAirPressure:
            return en ? "Air Brake Pressure Scaling (L2)" : "Havalı Fren Basıncı Etkisi (L2)";
        case StrId::FeatBrakeTemp:
            return en ? "Brake Overheat Fade (Sustained >= 196C Softens L2)"
                      : "Fren Isınma Yumuşaması (Sürekli >= 196C'de L2 Yumuşar)";
        case StrId::FeatEngineOffBrake:
            return en ? "Engine-Off / Dead-Pedal Stiffness (L2)" : "Motor Kapalı / Arızada L2 Sertliği";
        case StrId::FeatIdleTriggerSleep:
            return en ? "Idle Auto-Sleep (Relax L2/R2 After 25s Stationary)"
                      : "Sabit Beklemede Motor Dinlendirme (25 sn)";
        case StrId::FeatParkBrake:
            return en ? "Parking Brake Lock & Air Release" : "El Freni Kilidi ve Havalı Bırakma";
        case StrId::FeatThrottle:
            return en ? "Progressive Throttle Feel (R2)" : "Kademeli Gaz Pedal Hissi (R2)";
        case StrId::FeatCruiseControl:
            return en ? "Cruise Control: Free R2 Trigger" : "Hız Sabitleyicide Gaz Tetiği Boşta Kalır (R2)";
        case StrId::FeatTwoStagePedals:
            return en ? "Enable Two-Stage Pedals (Native 10-Zone 0x21)"
                      : "İki Kademeli Pedalları Aç (10 Bölgeli 0x21)";
        case StrId::LabelTwoStageStiffness:
            return en ? "2nd-Stage Stiffness" : "2. Kademe Sertliği";
        case StrId::LabelTwoStageSplit:
            return en ? "2nd-Stage Split Point" : "2. Kademe Geçiş Noktası";
        case StrId::FeatHillStrain:
            return en ? "Hill-Climb Lugging <= 550 RPM (R2)" : "Yokuş Zorlanması <= 550 RPM (R2)";
        case StrId::FeatWheelspin:
            return en ? "Wheelspin / Traction Loss (R2)" : "Patinaj / Çekiş Kaybı Uyarısı (R2)";
        case StrId::FeatClutchShift:
            return en ? "R1 + R2/L2 Clutch Shifting & Fault Detection" : "R1 + R2/L2 Debriyaj Vitesi ve Arıza Algılama";
        case StrId::FeatL1SingleStep:
            return en ? "Hold R1 + L1: Force 1-Step Shift (±1, Keeps L1 Macro)"
                      : "R1 + L1 Basılıyken Tek Vites (±1, L1 Makrosunu Bozmaz)";
        case StrId::FeatControllerMacros:
            return en ? "L1 + Right Stick Animated Mirrors & Camera Cycle"
                      : "L1 + Sağ Analog Animasyonlu Ayna ve Kamera Geçişi";
        case StrId::LabelShiftUpSteps:
            return en ? "Shift Gears / Pull (R2+ / L2-):" : "Her Çekişte Vites Adedi (R2+ / L2-):";
        case StrId::FeatSurface:
            return en ? "Grass, Gravel & Rumble Strip Texture" : "Çimen, Mıcır ve Şerit Çizgisi Titreşimi";
        case StrId::FeatRoadBumps:
            return en ? "Road Expansion Joints & Suspension Bumps" : "Asfalt Ek Yerleri ve Süspansiyon Darbesi";
        case StrId::FeatTrailer:
            return en ? "Trailer Attach & Detach Fifth-Wheel Lock" : "Dorse Takma ve Bırakma (Beşinci Teker Kilidi)";
        case StrId::FeatEngineHum:
            return en ? "Dynamic Engine Torque & Idle Pulse" : "Dinamik Motor Tork ve Rölanti Hissi";
        case StrId::FeatHighRpm:
            return en ? "High-RPM Rev Limiter >= 2600 RPM" : "Yüksek Devir Kesici >= 2600 RPM";
        case StrId::FeatStarter:
            return en ? "Starter Cranking & Catch Lurch" : "Marş Basma ve Motor Yakalama Sarsıntısı";
        case StrId::FeatCrash:
            return en ? "Single-Shot Collision Impact" : "Tek Vuruşlu Kaza Darbesi";
        case StrId::FeatBlinker:
            return en ? "Turn Signal & Hazard Directional Click (L/R)" : "Sinyal ve Dörtlü Röle Hissi (Sol/Sağ Yönlü)";
        case StrId::FeatRefuel:
            return en ? "Refueling Liquid-Fill Haptics & Aqua LED" : "Yakıt Dolumu Titreşimi ve Su Yeşili LED";
        case StrId::FeatAudioSync:
            return en ? "Real-Time Game Audio-Haptic Sync (WASAPI)" : "Gerçek Zamanlı Ses-Haptik Senkronu (WASAPI)";
        case StrId::FeatLeds:
            return en ? "RPM Lightbar, Sleep Breathing & 5-LED Fuel Gauge" : "Devir, Uyku Nefes ve Yakıt Dolum LED'leri";
        case StrId::FeatSpeedLimitAlert:
            return en ? "Speed Limit Double Lightbar Flash" : "Hız Sınırında Çift Lightbar Uyarısı";
        case StrId::FeatNotificationLeds:
            return en ? "Event & Fine LEDs (Toll, Ferry, Delivery, Fines)" : "Olay ve Ceza LED'leri (Gişe, Feribot, Teslim, Ceza)";
        case StrId::FeatMicWarnings:
            return en ? "Critical Engine / Overheat Mic LED" : "Kritik Motor / Hararet Mic LED Uyarısı";

        // Installer
        case StrId::RescanBtn:
            return en ? "Rescan" : "Yeniden Tara";
        case StrId::DetectedEts2PathFmt:
            return en ? "Detected ETS2 Path: %s" : "Algılanan ETS2 Dizini: %s";
        case StrId::PathNotFound:
            return en ? "[Not Found - Check Steam Library]" : "[Bulunamadı - Steam Kütüphanesi]";
        case StrId::TargetProfileLabel:
            return en ? "Target Profile:" : "Hedef Profil:";
        case StrId::ProfileNotFound:
            return en ? "No profile found (Documents\\Euro Truck Simulator 2)"
                      : "Profil bulunamadı (Belgeler\\Euro Truck Simulator 2)";
        case StrId::Ets2RunningWarning:
            return en ? "WARNING: eurotrucks2.exe is running! Close ETS2 before installing or restoring backups."
                      : "UYARI: eurotrucks2.exe şu anda çalışıyor! Kurulum veya yedek geri yükleme için önce ETS2'yi kapatın.";
        case StrId::InstallAndPatchBtn:
            return en ? "Apply DualSense Preset" : "DualSense Ayarını Uygula";
        case StrId::SavePrevBackupBtn:
            return en ? "Save Current (.prev_bak)" : "Önceki Ayarı Kaydet";
        case StrId::InstallAllProfilesBtn:
            return en ? "Apply Preset to ALL Profiles" : "TÜM Profillere Uygula (Yedekli)";
        case StrId::RestorePrevBackupBtn:
            return en ? "Revert Saved (.prev_bak)" : "Öncekiye Dön (.prev_bak)";
        case StrId::RestoreBackupBtn:
            return en ? "Restore Original (.orig_bak)" : "Orijinale Dön (.orig_bak)";
        case StrId::StatusPrefixFmt:
            return en ? "Status: %s" : "Durum: %s";
        case StrId::InstallerReadyMsg:
            return en ? "Ready. Select a profile to configure or restore."
                      : "Hazır. Yapılandırmak veya yedeğe dönmek için bir profil seçin.";

        case StrId::ProfileTypeLocal:
            return en ? "Local Profile" : "Yerel Profil";
        case StrId::ProfileTypeSteam:
            return en ? "Steam Profile" : "Steam Profil";
        case StrId::InstErrRunning:
            return en ? "[ERROR] eurotrucks2.exe is currently running! Please close the game first."
                      : "[HATA] eurotrucks2.exe şu anda çalışıyor! Lütfen önce oyunu kapatın.";
        case StrId::InstErrNoPath:
            return en ? "[ERROR] ETS2 installation path not found or not selected."
                      : "[HATA] ETS2 kurulum dizini bulunamadı veya seçilmedi.";
        case StrId::InstOkDllCopied:
            return en ? "[OK] scs-telemetry.dll copied.\n"
                      : "[OK] scs-telemetry.dll kopyalandı.\n";
        case StrId::InstWarnNoDll:
            return en ? "[WARN] scs-telemetry.dll not found, configuring profile only.\n"
                      : "[UYARI] scs-telemetry.dll bulunamadı, yalnızca profil yapılandırılıyor.\n";
        case StrId::InstInfoPluginOnly:
            return en ? "[INFO] No profile folder selected; only plugin DLL installed."
                      : "[BİLGİ] Profil klasörü seçilmedi; yalnızca eklenti DLL kuruldu.";
        case StrId::InstOkOrigBakCfg:
            return en ? "[OK] Permanent original backup created: config.cfg.orig_bak\n"
                      : "[OK] Kalıcı orijinal yedek oluşturuldu: config.cfg.orig_bak\n";
        case StrId::InstOkBakCfg:
            return en ? "[OK] config.cfg.bak backup created.\n"
                      : "[OK] config.cfg.bak yedeği oluşturuldu.\n";
        case StrId::InstOkOrigBakCtrl:
            return en ? "[OK] Permanent original backup created: controls.sii.orig_bak\n"
                      : "[OK] Kalıcı orijinal yedek oluşturuldu: controls.sii.orig_bak\n";
        case StrId::InstOkBakCtrl:
            return en ? "[OK] controls.sii.bak backup created.\n"
                      : "[OK] controls.sii.bak yedeği oluşturuldu.\n";
        case StrId::InstOkCfgSequential:
            return en ? "[OK] config.cfg -> sequential shifting & Eco mode (g_adaptive_shift \"1.0\") configured.\n"
                      : "[OK] config.cfg -> sıralı vites ve Eco modu (g_adaptive_shift \"1.0\") ayarlandı.\n";
        case StrId::InstOkControlsPatchedPrefix:
            return en ? "[OK] DualSense 2-Layer L1-Macro controls.sii & config.cfg preset written (`device joy` header preserved"
                      : "[OK] DualSense 2 Katmanlı L1-Makro controls.sii ve config.cfg ayarları yazıldı (`device joy` korundu";
        case StrId::InstOkControlsPatchedSuffix:
            return en ? "; Previous snapshot saved (.prev_bak). L1 Layer: X Handbrake/Attach, O Activate/Engine, Square Horn/Air, Triangle Flash/HighBeam, D-Pad Signals/4Way/Cruise, R3 Zoom, Options Esc, L1+RStick Mirrors & Cam Cycle)."
                      : "; Önceki ayar yedeği (.prev_bak) kaydedildi. L1 Katmanı: X El Freni/Dorse, O Onay/Motor, Kare Korna/Havalı, Üçgen Selektör/Uzun Far, Yön Tuşları Sinyal/Dörtlü/Hız Sabitleme, R3 Zoom, Options Menü, L1+Sağ Analog Aynalar ve Kamera).";
        case StrId::InstWarnStickThrottle:
            return en ? "\n[WARN] Throttle was bound to stick joy.x/y; select R2 trigger in ETS2 Controls if pedals don't move."
                      : "\n[UYARI] Gaz ekseni analog çubuğa (joy.x/y) atanmış; tetik için ETS2 Kontrollerden R2'yi seçin.";
        case StrId::InstOkControlsCreated:
            return en ? "[OK] Ready-made DualSense controls.sii & config.cfg preset created from scratch."
                      : "[OK] Hazır DualSense controls.sii ve config.cfg profili sıfırdan oluşturuldu.";
        case StrId::InstErrExceptionPrefix:
            return en ? "[ERROR] Exception during installation: "
                      : "[HATA] Kurulum sırasında istisna oluştu: ";
        case StrId::InstErrNoProfile:
            return en ? "[ERROR] No valid profile selected."
                      : "[HATA] Geçerli bir profil seçilmedi.";
        case StrId::InstOkRestoreCfgOrig:
            return en ? "[OK] config.cfg.orig_bak -> config.cfg restored.\n"
                      : "[OK] config.cfg.orig_bak -> config.cfg başarıyla geri yüklendi.\n";
        case StrId::InstOkRestoreCfgBak:
            return en ? "[OK] config.cfg.bak -> config.cfg restored.\n"
                      : "[OK] config.cfg.bak -> config.cfg başarıyla geri yüklendi.\n";
        case StrId::InstOkRestoreCtrlOrig:
            return en ? "[OK] controls.sii.orig_bak -> controls.sii restored. Your original settings are active!"
                      : "[OK] controls.sii.orig_bak -> controls.sii başarıyla geri yüklendi. Orijinal ayarlarınız aktif!";
        case StrId::InstOkRestoreCtrlBak:
            return en ? "[OK] controls.sii.bak -> controls.sii restored. Your original settings are active!"
                      : "[OK] controls.sii.bak -> controls.sii başarıyla geri yüklendi. Orijinal ayarlarınız aktif!";
        case StrId::InstInfoNoBackup:
            return en ? "[INFO] No .orig_bak backup found in the selected profile."
                      : "[BİLGİ] Seçilen profilde geri yüklenecek .orig_bak yedeği bulunamadı.";
        case StrId::InstErrRestoreFailedPrefix:
            return en ? "[ERROR] Failed to restore backup: "
                      : "[HATA] Yedek geri yüklenemedi: ";
        case StrId::InstOkInstalledAllFmt:
            return en ? "[OK] Applied DualSense setup & backups across %d profile(s)."
                      : "[OK] DualSense kurulumu ve yedeklemesi %d profilin tamamına uygulandı.";
        case StrId::InstOkSavePrevCfg:
            return en ? "[OK] config.cfg snapshot saved to config.cfg.prev_bak.\n"
                      : "[OK] config.cfg anlık yedeği config.cfg.prev_bak olarak kaydedildi.\n";
        case StrId::InstOkSavePrevCtrl:
            return en ? "[OK] controls.sii snapshot saved to controls.sii.prev_bak.\n"
                      : "[OK] controls.sii anlık yedeği controls.sii.prev_bak olarak kaydedildi.\n";
        case StrId::InstOkSavePrevDone:
            return en ? "[OK] Previous settings snapshot saved (.prev_bak)! You can revert anytime."
                      : "[OK] Önceki ayarlarınız (.prev_bak) kaydedildi! Beğenmezseniz tek tıkla geri dönebilirsiniz.";
        case StrId::InstInfoNoFilesToSave:
            return en ? "[INFO] No config.cfg or controls.sii found to snapshot in the selected profile."
                      : "[BİLGİ] Seçilen profilde kaydedilecek config.cfg veya controls.sii bulunamadı.";
        case StrId::InstOkRestorePrevCfg:
            return en ? "[OK] config.cfg.prev_bak -> config.cfg reverted.\n"
                      : "[OK] config.cfg.prev_bak -> config.cfg geri yüklendi.\n";
        case StrId::InstOkRestorePrevCtrl:
            return en ? "[OK] controls.sii.prev_bak -> controls.sii reverted. Your previous saved settings are active!"
                      : "[OK] controls.sii.prev_bak -> controls.sii geri yüklendi. Önceki kaydettiğiniz ayarlar aktif!";
        case StrId::InstInfoNoPrevBackup:
            return en ? "[INFO] No .prev_bak snapshot found in selected profile. Click 'Save Current' or apply preset first."
                      : "[BİLGİ] Seçilen profilde .prev_bak yedeği yok. Önce 'Önceki Ayarları Kaydet'e basın veya ayarları uygulayın.";

        // Tooltips
        case StrId::TipLanguage:
            return en ? "Switch interface and tooltips across English, Turkish, German, French, Spanish, Russian, and Simplified Chinese."
                      : "Uygulama arayüzünü ve yardım ipuçlarını İngilizce, Türkçe, Almanca, Fransızca, İspanyolca, Rusça ve Çince arasında değiştirir.";
        case StrId::TipMasterEnable:
            return en ? "Global master switch. Instantly enables or disables all DualSense adaptive triggers, haptics, and shift injection."
                      : "Ana şalter. Tüm DualSense adaptif tetik, titreşim ve vites tuş enjeksiyonunu anında açar veya kapatır.";
        case StrId::TipOutputMode:
            return en ? "Selects where body vibrations are sent:\n- USB Audio Ch 3-4 VCM: Direct 4-channel VCM HD haptics over USB-C cable (auto-falls back to HID when wireless).\n- Smart HID: Standard USB & wireless Pico 2 DS5 Bridge."
                      : "Gövde titreşimlerinin nereye gönderileceğini seçer:\n- USB Ses Kanal 3-4 VCM: USB-C kabloda doğrudan 4-kanallı VCM HD haptik (kablosuzda otomatik HID'e düşer).\n- Akıllı HID: USB ve kablosuz Pico 2 DS5 Bridge uyumlu.";
        case StrId::TipUsbAudioTest:
            return en ? "Sends a 2-second test wave strictly to USB Audio Channels 3-4 (speaker stays silent) to verify VCM HD haptics."
                      : "VCM HD haptikleri doğrulamak için yalnızca USB Ses Kanal 3-4'e (hoparlör sessiz) 2 saniyelik test dalgası gönderir.";
        case StrId::TipHideToTrayBtn:
            return en ? "Hides the window into the Windows System Tray while keeping haptics active in the background. Closing the window with (X) exits completely and turns off all controller effects."
                      : "Pencereyi arka planda çalışmaya devam edecek şekilde Windows Sistem Tepsisine alır. Pencereyi (X) ile kapatırsanız kol efektlerini sıfırlayıp uygulamadan tamamen çıkar.";
        case StrId::TipResetDefaults:
            return en ? "Restore all haptic toggles and intensity sliders to the recommended default preset."
                      : "Tüm fizik modüllerini ve şiddet kaydırıcılarını önerilen varsayılan profile döndürür.";

        case StrId::TipFeatBrake:
            return en ? "Applies speed- and brake-pressure-dependent resistance to the L2 brake trigger while driving."
                      : "Sürüş sırasında L2 fren tetiğine hız ve fren basıncına duyarlı direnç uygular.";
        case StrId::TipFeatAbs:
            return en ? "Pulses the L2 trigger at 15 Hz when heavy braking (>72%) locks or nearly locks the truck wheels above 15 km/h."
                      : "15 km/s üzerinde sert frende (>%72) tekerlekler kilitlenmeye başladığında L2 tetiğine 15 Hz ABS vuruntusu uygular.";
        case StrId::TipFeatAirPressure:
            return en ? "Scales L2 brake pedal resistance with the truck's pneumatic air tank pressure (softens when air PSI drops)."
                      : "L2 fren pedalı sertliğini çekicinin hava tankı basıncıyla (PSI) orantılar; hava azaldığında pedal yumuşar.";
        case StrId::TipFeatBrakeTemp:
            return en ? "Simulates thermal brake fade only after sustained extreme overheating (>= 196C for >2.5s), softening L2 down to >=40% without cutting out or disabling ABS."
                      : "Yalnızca uzun süreli aşırı ısınmada (>= 196C, >2.5 sn) fren şişmesini/yumuşamasını simüle eder; L2'yi tamamen kapatmadan en az %40 sertliğe yumuşatır ve ABS'yi korur.";
        case StrId::TipFeatEngineOffBrake:
            return en ? "Applies firm unboosted mechanical pedal resistance on L2 when the engine is off or stalled with ignition on."
                      : "Motor kapalıyken veya stop ettiğinde (kontak açıkken) vakum/hava desteği olmayan sert L2 fren pedalı hissi verir.";
        case StrId::TipFeatIdleTriggerSleep:
            return en ? "Automatically relaxes L2 and R2 trigger motors to Off after 25 seconds of untouched stationary idle, waking in 0ms on any input."
                      : "Araç 25 saniye boyunca hareketsiz ve tetiklere dokunulmadan beklediğinde L2/R2 motorlarını dinlendirir; dokunduğunuz anda 0 ms gecikmeyle uyanır.";
        case StrId::TipFeatParkBrake:
            return en ? "Fires a ratchet lock thud when engaging the parking brake, pneumatic air hiss on release, and R2 stall judder if you press gas while parked."
                      : "El frenini çekince mekanik kilit darbesi, bırakınca havalı tahliye tıslaması ve el freni çekiliyken gaza basınca R2 zorlanma titremesi üretir.";
        case StrId::TipFeatThrottle:
            return en ? "Applies smooth progressive resistance on the R2 accelerator trigger that scales with speed, RPM, and throttle load."
                      : "R2 gaz tetiğine hız, devir ve motor yüküne göre artan kademeli pedal direnci uygular.";
        case StrId::TipFeatCruiseControl:
            return en ? "Frees the R2 trigger completely (zero resistance) while ETS2 Cruise Control is holding speed, restoring resistance smoothly if you press R2 to overtake."
                      : "ETS2 Hız Sabitleyici (Cruise Control) aktifken R2 gaz tetiğini tamamen serbest bırakır; sollamak için R2'ye bastığınızda direnci yumuşakça geri getirir.";
        case StrId::TipFeatTwoStagePedals:
            return en ? "Uses Sony's native 10-zone Feedback (0x21) mode on L2 & R2: soft Stage 1 travel up to your split point, then a firmer Stage 2 wall with zero mechanical clicks."
                      : "L2 ve R2'de Sony'nin 10 bölgeli (0x21) modunu kullanır: geçiş noktasına kadar yumuşak 1. kademe, sonrasında tıkırtısız sert 2. kademe duvarı oluşturur.";
        case StrId::TipSliderTwoStage:
            return en ? "Adjusts the firm 2nd-stage wall stiffness on L2 and R2 after passing the split point."
                      : "L2 ve R2 tetiklerinde geçiş noktasından sonra devreye giren 2. kademe sertliğini ayarlar.";
        case StrId::TipSliderTwoStageSplit:
            return en ? "Sets the trigger travel percentage (20% - 90% in 10% zone steps) where L2 and R2 transition from soft Stage 1 to firm Stage 2."
                      : "L2 ve R2 tetiklerinin yumuşak 1. kademeden sert 2. kademeye geçeceği tetik basım yüzdesini (%20 - %90) belirler.";
        case StrId::TipFeatHillStrain:
            return en ? "Vibrates R2 at low frequency (15 Hz) when the diesel engine lugs at or below 550 RPM under throttle load on hills."
                      : "Yokuşta gaza basarken motor devri 550 RPM ve altına düştüğünde (bayılma/zorlanma) R2 tetiğini 15 Hz titreştirir.";
        case StrId::TipFeatWheelspin:
            return en ? "Vibrates the R2 trigger at 55 Hz when powered drive wheels lose traction and spin faster than road speed."
                      : "Çekici tekerlekleri patinaja düşüp yol hızından daha hızlı döndüğünde R2 gaz tetiğinde 55 Hz uyarı titreşimi üretir.";
        case StrId::TipFeatClutchShift:
            return en ? "Hold R1 as clutch: L2 and R2 become mechanical shift triggers with a crisp break wall, two-stage 'ka-thunk' body jolt, and grinding feedback on missed shifts."
                      : "R1'e basılı tuttuğunuzda debriyaj devreye girer: R2 (Vites+) ve L2 (Vites-) kırılma duvarlı mekanik vites mandalına dönüşür ve vites geçiş darbesi verir.";
        case StrId::TipFeatL1SingleStep:
            return en ? "When Shift Steps is set to 2 or 3, holding R1 + L1 while pulling R2/L2 temporarily shifts only 1 gear (±1) without breaking your L1 in-game binding."
                      : "Vites adedi 2 veya 3 seçiliyken R1 + L1 basılı tutup R2/L2 çektiğinizde L1 oyun içi atamanızı bozmadan geçici olarak tek vites (±1) değiştirir.";
        case StrId::TipFeatControllerMacros:
            return en ? "While driving: hold L1 + Right Stick Right (smooth animated turn to Right Mirror) or Left (smooth animated head-turn left/back; smoothly returns to center on release; R3 zooms anytime), Up/Down (Next/Prev Camera). Menu X/O navigation is handled natively by ETS2 without double-clicks."
                      : "Sürüşte: L1 + Sağ Analog Sağ (animasyonlu Sağ Ayna bakışı) veya Sol (animasyonlu sola/geriye kafa çevirme; bırakınca akıcı biçimde merkeze döner; R3 ile her zaman zoom yapılabilir), Yukarı/Aşağı (Sonraki/Önceki Kamera). Menüde X/O seçimini ETS2 yerel olarak tek tıkla yönetir.";
        case StrId::TipShiftUpSteps:
            return en ? "Number of sequential gears shifted per R1+R2 (Up) or R1+L2 (Down) pull (1, 2, or 3 gears with 45ms hold / 95ms period)."
                      : "Her R1+R2 (Vites+) veya R1+L2 (Vites-) çekişinde kaç vites atlanacağını seçer (1, 2 veya 3 vites; 45 ms basılı tutma / 95 ms aralıkla).";
        case StrId::TipFeatHighRpm:
            return en ? "Adds rev-limiter chop vibration and R2 pedal pulse when engine speed reaches >= 2600 RPM under throttle."
                      : "Gaz verilirken motor devri 2600 RPM ve üzerine çıktığında kesici (rev-limiter) titreşimi ve R2 vuruntusu ekler.";
        case StrId::TipFeatEngineHum:
            return en ? "Synthesizes 3-regime diesel engine haptics: distinct cylinder pulses at idle, calm highway cruise, and deep bass under heavy torque pull."
                      : "3 aşamalı dizel motor fiziği üretir: rölantide tek tek silindir vuruşları, sabit hızda konforlu sürüş ve yük altında derin tork titreşimi.";
        case StrId::TipFeatStarter:
            return en ? "Fires zero-lag starter motor compression kicks during cranking followed by a deep left-motor bass lurch when the diesel engine catches."
                      : "Marş basarken sıfır gecikmeli sıkıştırma darbeleri ve motor ilk çalıştığı anda sol motorda derin yakalama sarsıntısı üretir.";
        case StrId::TipFeatSurface:
            return en ? "Generates speed-coupled terrain texture across all 16 wheels when driving on grass, gravel, dirt, or highway rumble strips."
                      : "Çimen, mıcır, toprak veya otoyol tırtıklı şerit çizgilerine çıkıldığında hıza duyarlı zemin dokusu titreşimi üretir.";
        case StrId::TipFeatRoadBumps:
            return en ? "Detects real suspension jolts from bridge expansion joints, curbs, and potholes while filtering out flat-highway physics jitter."
                      : "Düz asfalt titreşimlerini filtreleyerek köprü ek yerleri, kaldırımlar ve çukurlardan gelen gerçek süspansiyon darbelerini hissettirir.";
        case StrId::TipFeatTrailer:
            return en ? "Produces a two-stage metallic fifth-wheel kingpin latch click and chassis settle thud when attaching or detaching a trailer."
                      : "Dorse takarken ve bırakırken beşinci teker (kingpin) mekanik kilitlenme klik sesi ve şasi oturma darbesini simüle eder.";
        case StrId::TipFeatCrash:
            return en ? "Delivers a single heavy collision impact thud when truck/trailer damage spikes or sudden crash deceleration occurs."
                      : "Çarpışma anında hasar artışı veya ani yavaşlama algılandığında tek vuruşlu sert kaza darbesi üretir.";
        case StrId::TipFeatBlinker:
            return en ? "Creates directional left/right relay tick-tock pulses in the controller body for turn signals and balanced pulses for hazard lights."
                      : "Sol/sağ sinyallerde yönlü (sol veya sağ motor), dörtlü flaşörlerde ise dengeli röle TIK-TAK dokunuşu üretir.";
        case StrId::TipFeatRefuel:
            return en ? "Simulates turbulent liquid flow, rising tank resonance frequency, and an Emerald-Aqua lightbar pulse while refueling at gas stations."
                      : "İstasyonda yakıt alırken sıvı akışını, yükselen depo rezonansını, pompa atma tıkını ve su yeşili (aqua) lightbar efektini simüle eder.";
        case StrId::TipFeatAudioSync:
            return en ? "Captures only ETS2/ATS game audio via WASAPI loopback (ignoring Spotify/Discord/YouTube) to enrich engine bass and road transients."
                      : "WASAPI üzerinden yalnızca ETS2/ATS oyun sesini yakalar (Spotify/Discord/YouTube seslerini yok sayar) ve motor baslarını güçlendirir.";
        case StrId::TipFeatLeds:
            return en ? "Drives the DualSense RGB lightbar by RPM band, soothing Indigo breathing during sleep, Emerald-Aqua pulse while refueling, and fuel gauge on the 5 player LEDs."
                      : "DualSense lightbar'ı devir bandına, uykuda yavaş nefes alan gece indigosuna, yakıt alırken su yeşiline ve 5 beyaz LED'i yakıt göstergesine göre sürer.";
        case StrId::TipFeatSpeedLimitAlert:
            return en ? "Flashes a visible double-blink alert (default Electric Magenta #FF00BE) on the lightbar when crossing the road speed limit (+2 km/h)."
                      : "Yol hız sınırını (+2 km/s) aştığınızda lightbar üzerinde belirgin 2 kez yanıp sönen uyarı flaşı yakar (varsayılan Elektrik Macenta #FF00BE).";
        case StrId::TipFeatNotificationLeds:
            return en ? "Shows dedicated colors for Tollgate, Ferry/Train, Job Delivery, and Cancellation, while ALL traffic fine offences flash Red-Blue police strobe."
                      : "Gişe, Feribot/Tren, Yük Teslimi ve İş İptali için ayrı renkler; tüm trafik cezaları (kırmızı ışık, hız, kaza vb.) için Mavi-Kırmızı polis çakarı yakar.";
        case StrId::TipFeatMicWarnings:
            return en ? "Illuminates or blinks the orange DualSense microphone LED on critical engine damage, oil pressure, low air, or coolant overheat."
                      : "Kritik motor hasarı, yağ basıncı, düşük hava veya hararet durumunda DualSense mikrofon LED'ini yakar/flaşlatır.";

        case StrId::TipRescan:
            return en ? "Re-scan Steam libraries for Euro Truck Simulator 2 and refresh local/Steam profiles in Documents."
                      : "Steam kütüphanelerinde Euro Truck Simulator 2 dizinini ve Belgeler'deki yerel/Steam profillerini yeniden tarar.";
        case StrId::TipTargetProfile:
            return en ? "Select the ETS2 profile to configure or restore."
                      : "Yapılandırılacak veya orijinal yedeğe döndürülecek ETS2 profilini seçin.";
        case StrId::TipInstallSelected:
            return en ? "Automatically snapshots your previous settings (.prev_bak) + original backup (.orig_bak), installs scs-telemetry.dll, and applies the DualSense 2-layer L1 macro layout to the selected profile."
                      : "Önceki ayarlarınızın anlık yedeğini (.prev_bak) ve kalıcı ilk yedeğini (.orig_bak) otomatik alır; scs-telemetry.dll kurup DualSense 2 katmanlı L1 makro kontrollerini seçili profile uygular.";
        case StrId::TipSavePrevBackup:
            return en ? "Snapshots your current ETS2 config.cfg and controls.sii into .prev_bak files right now so you can always return if you dislike new settings."
                      : "Mevcut ETS2 config.cfg ve controls.sii ayarlarınızı .prev_bak dosyalarına kaydeder; yeni ayarları beğenmezseniz istediğiniz zaman eski halinize dönebilirsiniz.";
        case StrId::TipInstallAll:
            return en ? "Applies the complete DualSense L1 macro preset (with .prev_bak and .orig_bak backups) and scs-telemetry.dll to ALL detected ETS2 profiles."
                      : "Algılanan TÜM ETS2 profillerine .prev_bak ve .orig_bak yedekleriyle tam DualSense L1 makro ayarlarını ve scs-telemetry.dll kurulumunu uygular.";
        case StrId::TipRestorePrevBackup:
            return en ? "Reverts config.cfg and controls.sii back to the last saved .prev_bak snapshot before you applied changes."
                      : "Değişiklikleri uygulamadan önce kaydettiğiniz son .prev_bak yedeğine (config.cfg ve controls.sii) geri döner.";
        case StrId::TipRestoreBackup:
            return en ? "Restores the permanent untouched .orig_bak backup of config.cfg and controls.sii on the selected Target Profile."
                      : "Seçili Hedef Profildeki dokunulmamış kalıcı ilk .orig_bak yedeklerini (config.cfg ve controls.sii) geri yükler.";

        case StrId::TelGear:
            return en ? "GEAR" : "VİTES";
        case StrId::TelSpeed:
            return en ? "SPEED" : "HIZ";
        case StrId::TelSpeedUnit:
            return en ? "km/h" : "km/s";
        case StrId::TelRpm:
            return en ? "ENGINE" : "DEVİR";
        case StrId::TelAir:
            return en ? "AIR TANK" : "HAVA";
        case StrId::TelFuel:
            return en ? "FUEL" : "YAKIT";
        case StrId::TelBrakeTemp:
            return en ? "BRAKES" : "FREN";
        case StrId::TelCruise:
            return en ? "CRUISE" : "SABİT HIZ";
        case StrId::TelSurface:
            return en ? "SURFACE" : "ZEMİN";
        case StrId::TelTrailer:
            return en ? "TRAILER" : "DORSE";
        case StrId::TelClutch:
            return en ? "CLUTCH" : "DEBRİYAJ";
        case StrId::AudioBassLabel:
            return en ? "Low-End Bass (LFE)" : "Derin Bas (LFE)";
        case StrId::AudioTextureLabel:
            return en ? "Road & Cab Texture" : "Yol ve Kabin Dokusu";
        case StrId::ActuatorLeftLabel:
            return en ? "L Actuator (Low Freq)" : "Sol Motor (Düşük Frekans)";
        case StrId::ActuatorRightLabel:
            return en ? "R Actuator (Texture)" : "Sağ Motor (Yol Dokusu)";
        case StrId::CardLedPreview:
            return en ? "Live Controller LED Telemetry" : "Canlı Kontrolcü LED Telemetrisi";
        case StrId::LedBandLegendTitle:
            return en ? "RPM Lightbar Bands" : "Devir Lightbar Bantları";
        case StrId::CardDrivetrainLive:
            return en ? "Live Shifter & Engine Telemetry" : "Canlı Vites ve Motor Durumu";
        case StrId::CardSetupLog:
            return en ? "Deployment Log & Backup Safety" : "Kurulum Günlüğü ve Yedek Güvenliği";
        case StrId::FooterNote:
            return en ? "Settings & session logs are saved automatically beside the executable."
                      : "Ayarlar ve oturum günlüğü exe dosyasının yanına otomatik kaydedilir.";

        case StrId::OpenColorStudioBtn:
            return en ? "Customize All LED Colors ->" : "Tüm LED Renklerini Özelleştir ->";
        case StrId::ColorSectionDriveRpm:
            return en ? "DRIVING & RPM BANDS" : "SÜRÜŞ VE DEVİR BANTLARI";
        case StrId::ColorSectionEventsAlerts:
            return en ? "EVENTS & NOTIFICATIONS" : "OLAYLAR VE BİLDİRİMLER";
        case StrId::ResetAllColorsBtn:
            return en ? "Reset All Colors" : "Tümünü Varsayılana Döndür";
        case StrId::ResetSingleColorBtn:
            return en ? "Default" : "Varsayılan";
        case StrId::DefaultLabel:
            return en ? "Default" : "Varsayılan";
        case StrId::CurrentLabel:
            return en ? "Active" : "Seçili";
        case StrId::ApplyColorCodeBtn:
            return en ? "Apply" : "Uygula";
        case StrId::HexCodeLabel:
            return en ? "Hex Code (#RRGGBB)" : "Renk Kodu (#RRGGBB)";
        case StrId::RgbCodeLabel:
            return en ? "RGB (0-255)" : "RGB (0-255)";

        case StrId::LedRoleRpmLow:
            return en ? "0 - 1000 RPM (Idle / Low Rev)" : "0 - 1000 RPM (Rölanti / Düşük Devir)";
        case StrId::LedRoleRpmMid:
            return en ? "1000 - 2000 RPM (Cruise Band)" : "1000 - 2000 RPM (Normal Sürüş)";
        case StrId::LedRoleRpmHigh:
            return en ? "2000 - 2600 RPM (High Torque)" : "2000 - 2600 RPM (Yüksek Devir)";
        case StrId::LedRoleRpmRedline:
            return en ? "2600+ RPM (Rev Limiter)" : "2600+ RPM (Devir Kesici)";
        case StrId::LedRoleBlinker:
            return en ? "Turn Signals & Hazards" : "Sol/Sağ Sinyal ve Dörtlüler";
        case StrId::LedRoleSpeedLimit:
            return en ? "Speed Limit Alert (2x Flash)" : "Hız Sınırı Aşımı (2x Flaş)";
        case StrId::LedRoleFinePrimary:
            return en ? "Traffic Fines Strobe 1 (Blue)" : "Tüm Cezalar Çakar 1 (Mavi)";
        case StrId::LedRoleFineSecondary:
            return en ? "Traffic Fines Strobe 2 (Red)" : "Tüm Cezalar Çakar 2 (Kırmızı)";
        case StrId::LedRoleSleep:
            return en ? "Sleep / Rest (Slow Breathing)" : "Uyku / Dinlenme (Yavaş Nefes)";
        case StrId::LedRoleRefuel:
            return en ? "Refueling (Gas Station Pulse)" : "Yakıt Dolumu (İstasyon Efekti)";
        case StrId::LedRoleTollgate:
            return en ? "Tollgate Paid Pass" : "Otoyol Gişe Ödemesi";
        case StrId::LedRoleFerryTrain:
            return en ? "Ferry / Train Crossing" : "Feribot / Tren Geçişi";
        case StrId::LedRoleJobDelivered:
            return en ? "Job Delivered / Completed" : "Yük Teslimi Tamamlandı";
        case StrId::LedRoleJobCancelled:
            return en ? "Job Cancelled Alert" : "İş İptali Uyarısı";

        // Visual DualSense Shortcuts Map Tab
        case StrId::ShortcutsLayerNormal:
            return en ? "Normal (Layer 1)" : "Normal (1. Katman)";
        case StrId::ShortcutsLayerL1:
            return en ? "Hold L1 (Layer 2)" : "L1 Basılı (2. Katman)";
        case StrId::ShortcutsLayerR1:
            return en ? "Hold R1 (Shifter)" : "R1 Basılı (Vites)";
        case StrId::ShortcutsLayerMenu:
            return en ? "Menu Controls" : "Menü Tuşları";
        case StrId::ShortcutsDiagramHint:
            return en ? "ETS2 cannot show DualSense icons natively (shows Button 1/2). Switch layers above or hover any label to highlight the button."
                      : "ETS2 DualSense simgelerini tanıyamaz (Düğme 1/2 yazar). Yukarıdan katman değiştirin veya etiketin üzerine gelip tuşu görün.";
        case StrId::ShortcutsL1DetailBar:
            return en ? "L1 + Right Stick:   Right = Animated Right Mirror   |   Left = Animated Left / Look Back   |   Up/Down = Camera 1-8   |   R3 = Zoom Always Active"
                      : "L1 + Sağ Analog:   Sağ = Animasyonlu Sağ Ayna   |   Sol = Animasyonlu Sola / Geriye Bakış   |   Yukarı/Aşağı = Kamera 1-8   |   R3 = Zoom Her Zaman Aktif";
        case StrId::ShortcutsR1DetailBar:
            return en ? "Hold R1 to cut gas/brake & arm trigger shift walls:   R2 = Shift Up (1/2/3)   |   L2 = Shift Down (stops at N)   |   R1 + L1 = Single Step (+/-1)"
                      : "R1 basılıyken gaz/fren kesilir ve vites mandalı kurulur:   R2 = Vites Yükselt (1/2/3)   |   L2 = Vites Düşür (N'de durur)   |   R1 + L1 = Tek Vites (+/-1)";
        case StrId::ShortcutsMenuDetailBar:
            return en ? "In ETS2 Menus (no L1/R1 needed):   Left Stick = Move Cursor   |   X = Select / Confirm (1-click)   |   O = Back / Cancel   |   Options = Pause Menu"
                      : "ETS2 Menülerinde (L1/R1 basmaya gerek yok):   Sol Analog = İmleç   |   X = Seç / Onayla (tek tık)   |   O = Geri / İptal   |   Options = Duraklatma Menüsü";

        case StrId::KeyLeftStick:       return en ? "L-Stick" : "Sol Anlg";
        case StrId::KeyRightStick:      return en ? "R-Stick" : "Sağ Anlg";
        case StrId::KeyTouchpad:        return en ? "Touchpad" : "Dokunmatik";

        case StrId::ActBrakeShort:      return en ? "Brake" : "Fren";
        case StrId::ActThrottleShort:   return en ? "Throttle" : "Gaz";
        case StrId::ActHoldL1Layer:     return en ? "Hold for Layer 2" : "2. Katman (Basılı Tut)";
        case StrId::ActHoldR1Clutch:    return en ? "Hold: Clutch / Shift" : "Basılı: Debriyaj / Vites";
        case StrId::ActModifierActive:  return en ? "ACTIVE (Held)" : "AKTİF (Basılı)";
        case StrId::ActSteering:        return en ? "Steering" : "Direksiyon";
        case StrId::ActFreeLookShort:   return en ? "Free Interior Look" : "Serbest Kabin Bakışı";
        case StrId::ActL1MirrorsCam:    return en ? "L/R Mirrors · U/D Cam" : "Sol/Sağ Ayna · Y/A Kam";
        case StrId::ActShiftUpShort:    return en ? "Shift Up (1 / 2 / 3)" : "Vites Yükselt (1 / 2 / 3)";
        case StrId::ActShiftDownShort:  return en ? "Shift Down (stops N)" : "Vites Düşür (N'de durur)";
        case StrId::ActSingleStepShort: return en ? "+ L1: Single Step (+/-1)" : "+ L1: Tek Vites (+/-1)";
        case StrId::ActMenuSelectShort: return en ? "Menu: Select (1-click)" : "Menü: Seç (Tek tık)";
        case StrId::ActMenuBackShort:   return en ? "Menu: Back / Cancel" : "Menü: Geri / İptal";
        case StrId::ActMenuCursor:      return en ? "Menu: Move Cursor" : "Menü: İmleç Hareketi";

        case StrId::ActParkingBrake:    return en ? "Parking Brake (Space)" : "El Freni (Space)";
        case StrId::ActAttachTrailer:   return en ? "Attach / Detach Trailer (T)" : "Dorse Tak / Bırak (T)";
        case StrId::ActActivate:        return en ? "Activate / Enter" : "Etkileşim / Onay (Enter)";
        case StrId::ActEngineStartStop: return en ? "Engine Start / Stop (E)" : "Motor Çalıştır / Durdur (E)";
        case StrId::ActHorn:            return en ? "Horn (H)" : "Normal Korna (H)";
        case StrId::ActAirHorn:         return en ? "Air Horn (N)" : "Havalı Korna (N)";
        case StrId::ActLightHorn:       return en ? "Light Horn / Flash (J)" : "Selektör (J)";
        case StrId::ActHighBeams:       return en ? "High Beams (K)" : "Uzun Farlar (K)";
        case StrId::ActLeftBlinker:     return en ? "Left Turn Signal" : "Sol Sinyal";
        case StrId::ActCruiseDec:       return en ? "Cruise Speed -" : "Hız Sabitleyici Azalt";
        case StrId::ActRightBlinker:    return en ? "Right Turn Signal" : "Sağ Sinyal";
        case StrId::ActCruiseInc:       return en ? "Cruise Speed +" : "Hız Sabitleyici Artır";
        case StrId::ActHazardLights:    return en ? "Hazard Lights (F)" : "Dörtlü Flaşör (F)";
        case StrId::ActCruiseToggle:    return en ? "Cruise Control On/Off (C)" : "Hız Sabitleyici Aç/Kapat (C)";
        case StrId::ActLightModes:      return en ? "Light Modes (L)" : "Far Modu Değiştir (L)";
        case StrId::ActBeacons:         return en ? "Warning Beacons (O)" : "Tepe Lambası / Çakar (O)";
        case StrId::ActWipers:          return en ? "Wipers (P)" : "Silecekler (P)";
        case StrId::ActCruiseResume:    return en ? "Cruise Control Resume" : "Hız Sabitleyici Devam";
        case StrId::ActCamZoomShort:    return en ? "Camera Zoom" : "Kamera Zoom";
        case StrId::ActCamZoomL1Note:   return en ? "Camera Zoom (Always Active)" : "Kamera Zoom (L1'de de Aktif)";
        case StrId::ActPauseMenu:       return en ? "Pause Menu (Esc)" : "Oyun Menüsü (Esc)";
        case StrId::ActAdvisorPause:    return en ? "Advisor / Pause (F1)" : "Danışman / Duraklat (F1)";
        case StrId::ActWorldMap:        return en ? "World Map (M)" : "Dünya Haritası (M)";
        case StrId::ActDashboardInfo:   return en ? "Dashboard Info (I)" : "Yol Bilgisayarı / Gösterge (I)";
        case StrId::ActRouteAdvisor:    return en ? "Route Advisor / HUD (F3)" : "Route Advisor / HUD (F3)";
        case StrId::ActScreenshot:      return en ? "Screenshot (F10)" : "Ekran Görüntüsü (F10)";
        case StrId::Count:              return "";
    }
    return "";
}
} // namespace

const char* LanguageShortBadge(Language lang) {
    for (const auto& m : kLanguageMeta) {
        if (m.lang == lang) return m.shortBadge;
    }
    return "ENG";
}

const char* LanguageMenuLabel(Language lang) {
    for (const auto& m : kLanguageMeta) {
        if (m.lang == lang) return m.menuLabel;
    }
    return "ENG  (English)";
}

const char* Tr(StrId id, Language lang) {
    const char* localized = nullptr;
    switch (lang) {
        case Language::Turkish: return TrEnTr(id, false);
        case Language::English: return TrEnTr(id, true);
        case Language::German:  localized = detail::TrDe(id); break;
        case Language::French:  localized = detail::TrFr(id); break;
        case Language::Spanish: localized = detail::TrEs(id); break;
        case Language::Russian: localized = detail::TrRu(id); break;
        case Language::Chinese: localized = detail::TrZh(id); break;
        default:                return TrEnTr(id, true);
    }
    return (localized && localized[0] != '\0') ? localized : TrEnTr(id, true);
}
