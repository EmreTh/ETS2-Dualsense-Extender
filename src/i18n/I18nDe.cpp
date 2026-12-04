#include "i18n/I18nLocales.h"

namespace detail {

const char* TrDe(StrId id) {
    switch (id) {
        case StrId::WindowTitle: return "ETS2 DualSense Extender";
        case StrId::TelemetryActive: return "ETS2 Aktiv";
        case StrId::TelemetryWaiting: return "Warte auf ETS2";
        case StrId::ControllerConnected: return "DualSense Bereit";
        case StrId::ControllerDisconnected: return "Controller Offline";
        case StrId::MasterOn: return "HAPTIK EIN";
        case StrId::MasterOff: return "PAUSIERT";
        case StrId::OutputModeLabel: return "Ausgabemodus:";
        case StrId::OutputModeHid: return "Smart HID (USB & DS5 Bridge Funk)";
        case StrId::OutputModeUsbAudio: return "USB-Audio Kan. 3-4 VCM (Kabel HD)";
        case StrId::UsbAudioTestBtn: return "Test Kan. 3-4";
        case StrId::UsbAudioStatusHid: return "HID-Modus";
        case StrId::UsbAudioStatus4Ch: return "4K-VCM-Audio";
        case StrId::UsbAudioStatusFallback: return "HID-Fallback";

        case StrId::R1Held: return "GEDRÜCKT";
        case StrId::R1Free: return "Frei";
        case StrId::TrailerAttached: return "Angekuppelt";
        case StrId::TrailerDetached: return "Abgekuppelt";

        case StrId::HideToTrayBtn: return "In Tray";
        case StrId::TrayMenuRestore: return "Fenster anzeigen";
        case StrId::TrayMenuMasterOn: return "Haupthaptik: EIN (Klick zum Ausschalten)";
        case StrId::TrayMenuMasterOff: return "Haupthaptik: AUS (Klick zum Einschalten)";
        case StrId::TrayMenuExit: return "Vollständig beenden";

        case StrId::AudioSyncDiagOn:
            return "Audio-Sync: AKTIV (Bass %.0f%% | Textur %.0f%%)";
        case StrId::AudioSyncDiagOff: return "Audio-Sync: Bereit";
        case StrId::TestBannerFmt: return "VORSCHAU AKTIV (%.1fs)  %s";
        case StrId::GearShiftTestHint:
            return "- R1 halten und R2 (Hoch) bzw. L2 (Runter) über den Druckpunkt ziehen";
        case StrId::TwoStageTestHint:
            return "- L2/R2 langsam 0%->100% ziehen, um den Stufenübergang zu spüren";

        case StrId::ResetDefaultsBtn: return "Standardwerte";
        case StrId::TryBtn: return "Testen";

        case StrId::TabTriggers: return "Trigger & Pedale";
        case StrId::TabShifterEngine: return "Schaltung & Motor";
        case StrId::TabRoadCabinAudio: return "Straße, Kabine & Audio";
        case StrId::TabLeds: return "LEDs & Warnungen";
        case StrId::TabColorStudio: return "Farbstudio";
        case StrId::TabSetup: return "ETS2 Einrichtung";
        case StrId::TabShortcuts: return "Tastenbelegung";

        case StrId::CardBrakingSafety: return "Bremsanlage & Sicherheit (L2)";
        case StrId::CardThrottleTraction: return "Gas & Traktion (R2)";
        case StrId::CardTwoStage: return "Zweistufige Pedale (L2 / R2)";
        case StrId::CardSequentialShifter: return "Sequentielle Kupplungsschaltung (R1 + R2/L2)";
        case StrId::CardEngineStarter: return "Motor, Anlasser & Drehzahlbegrenzer";
        case StrId::CardRoadChassis: return "Fahrbahn & Fahrwerksphysik";
        case StrId::CardCabinAux: return "Kabinenrelais & Betankung";
        case StrId::CardAudioOutput: return "Ausgang & WASAPI Audio-Sync";
        case StrId::CardLedsAlerts: return "DualSense Lightbar, Tankanzeige & Warn-LEDs";
        case StrId::CardColorPaletteList: return "DualSense Lightbar Farbkarte";
        case StrId::CardColorEditor: return "Quadrat-Farbwähler & Codeeingabe";
        case StrId::CardInstaller: return "Sicherer ETS2 Plugin- & Profil-Konfigurator";

        case StrId::FeatBrake: return "Bremswiderstand (L2)";
        case StrId::FeatAbs: return "ABS-Pedalpuls (L2)";
        case StrId::FeatAirPressure: return "Druckluft-Skalierung (L2)";
        case StrId::FeatBrakeTemp: return "Bremsfading bei Hitze (>= 196C senkt L2)";
        case StrId::FeatEngineOffBrake: return "Motor-Aus Pedalhärte (L2)";
        case StrId::FeatIdleTriggerSleep: return "Stand-Schlafmodus (L2/R2 nach 25s frei)";
        case StrId::FeatParkBrake: return "Feststellbremse & Druckluftzischen";
        case StrId::FeatThrottle: return "Progressives Gaspedalgefühl (R2)";
        case StrId::FeatCruiseControl: return "Tempomat: R2-Trigger entlasten";
        case StrId::FeatTwoStagePedals: return "Zweistufige Pedale aktiv (10-Zonen 0x21)";
        case StrId::LabelTwoStageStiffness: return "Härte 2. Stufe";
        case StrId::LabelTwoStageSplit: return "Schaltpunkt 2. Stufe";
        case StrId::FeatHillStrain: return "Bergauf-Quälen <= 550 U/min (R2)";
        case StrId::FeatWheelspin: return "Durchdrehen / Traktionsverlust (R2)";
        case StrId::FeatClutchShift: return "R1 + R2/L2 Schaltung & Fehler-Feedback";
        case StrId::FeatL1SingleStep: return "R1 + L1 halten: 1-Gang-Schritt (±1, hält L1-Makro)";
        case StrId::FeatControllerMacros: return "L1 + Rechter Stick Animierte Spiegel & Kamera";
        case StrId::LabelShiftUpSteps: return "Gänge pro Zug (R2+ / L2-):";
        case StrId::FeatSurface: return "Gras, Schotter & Rüttelstreifen";
        case StrId::FeatRoadBumps: return "Dehnfugen & Fahrbahnstöße";
        case StrId::FeatTrailer: return "Auflieger An-/Abkuppeln (Königszapfen)";
        case StrId::FeatEngineHum: return "Dynamisches Motordrehmoment & Leerlauf";
        case StrId::FeatHighRpm: return "Drehzahlbegrenzer >= 2600 U/min";
        case StrId::FeatStarter: return "Anlasser-Kompression & Startruck";
        case StrId::FeatCrash: return "Einzelner Aufprallstoß";
        case StrId::FeatBlinker: return "Blinker- & Warnblinker-Relais (L/R)";
        case StrId::FeatRefuel: return "Betankungshaptik & Aqua-LED";
        case StrId::FeatAudioSync: return "Echtzeit Spielaudio-Sync (WASAPI)";
        case StrId::FeatLeds: return "Drehzahl-Lightbar, Schlafpuls & 5-LED Tank";
        case StrId::FeatSpeedLimitAlert: return "Tempolimit Doppelblitz auf Lightbar";
        case StrId::FeatNotificationLeds: return "Ereignis- & Bußgeld-LEDs (Maut, Fähre, Strafe)";
        case StrId::FeatMicWarnings: return "Kritische Motor-/Hitze-Warnung (Mikro-LED)";

        case StrId::RescanBtn: return "Neu scannen";
        case StrId::DetectedEts2PathFmt: return "Erkannter ETS2-Pfad: %s";
        case StrId::PathNotFound: return "[Nicht gefunden - Steam-Bibliothek prüfen]";
        case StrId::TargetProfileLabel: return "Zielprofil:";
        case StrId::ProfileNotFound: return "Kein Profil gefunden (Dokumente\\Euro Truck Simulator 2)";
        case StrId::Ets2RunningWarning: return "WARNUNG: eurotrucks2.exe läuft! Bitte ETS2 vor Änderungen schließen.";
        case StrId::InstallAndPatchBtn: return "DualSense-Preset anwenden";
        case StrId::SavePrevBackupBtn: return "Aktuell sichern (.prev_bak)";
        case StrId::InstallAllProfilesBtn: return "Preset auf ALLE Profile anwenden";
        case StrId::RestorePrevBackupBtn: return "Gesichert (.prev_bak)";
        case StrId::RestoreBackupBtn: return "Original (.orig_bak)";
        case StrId::StatusPrefixFmt: return "Status: %s";
        case StrId::InstallerReadyMsg: return "Bereit. Profil zum Konfigurieren oder Wiederherstellen wählen.";

        case StrId::ProfileTypeLocal: return "Lokales Profil";
        case StrId::ProfileTypeSteam: return "Steam-Profil";
        case StrId::InstErrRunning: return "[FEHLER] eurotrucks2.exe läuft gerade! Bitte zuerst das Spiel schließen.";
        case StrId::InstErrNoPath: return "[FEHLER] ETS2-Installationspfad nicht gefunden oder nicht gewählt.";
        case StrId::InstOkDllCopied: return "[OK] scs-telemetry.dll kopiert.\n";
        case StrId::InstWarnNoDll: return "[WARNUNG] scs-telemetry.dll nicht gefunden, nur Profil konfiguriert.\n";
        case StrId::InstInfoPluginOnly: return "[INFO] Kein Profil gewählt; nur Plugin-DLL installiert.";
        case StrId::InstOkOrigBakCfg: return "[OK] Dauerhafte Original-Sicherung erstellt: config.cfg.orig_bak\n";
        case StrId::InstOkBakCfg: return "[OK] config.cfg.bak Sicherung erstellt.\n";
        case StrId::InstOkOrigBakCtrl: return "[OK] Dauerhafte Original-Sicherung erstellt: controls.sii.orig_bak\n";
        case StrId::InstOkBakCtrl: return "[OK] controls.sii.bak Sicherung erstellt.\n";
        case StrId::InstOkCfgSequential: return "[OK] config.cfg -> sequentielle Schaltung & Eco-Modus (1.0) gesetzt.\n";
        case StrId::InstOkControlsPatchedPrefix: return "[OK] DualSense 2-Ebenen L1-Makro controls.sii & config.cfg geschrieben (`device joy` erhalten";
        case StrId::InstOkControlsPatchedSuffix: return "; Sicherung (.prev_bak) gespeichert. L1-Ebene: X Bremse/Auflieger, O Aktiv/Motor, Viereck Hupe/Lufthorn, Dreieck Lichthupe/Fernlicht, Steuerkreuz Blinker/Warnbl./Tempomat, R3 Zoom, Options Menü, L1+Rechter Stick Spiegel & Kamera).";
        case StrId::InstWarnStickThrottle: return "\n[WARNUNG] Gas liegt auf Stick joy.x/y; in den ETS2-Optionen R2 als Gasachse wählen.";
        case StrId::InstOkControlsCreated: return "[OK] Vollständiges DualSense L1-Makro controls.sii & config.cfg neu erstellt.";
        case StrId::InstErrExceptionPrefix: return "[FEHLER] Ausnahme bei der Installation: ";
        case StrId::InstErrNoProfile: return "[FEHLER] Kein gültiges Profil ausgewählt.";
        case StrId::InstOkRestoreCfgOrig: return "[OK] config.cfg.orig_bak -> config.cfg wiederhergestellt.\n";
        case StrId::InstOkRestoreCfgBak: return "[OK] config.cfg.bak -> config.cfg wiederhergestellt.\n";
        case StrId::InstOkRestoreCtrlOrig: return "[OK] controls.sii.orig_bak -> controls.sii wiederhergestellt. Originaleinstellungen aktiv!";
        case StrId::InstOkRestoreCtrlBak: return "[OK] controls.sii.bak -> controls.sii wiederhergestellt. Originaleinstellungen aktiv!";
        case StrId::InstInfoNoBackup: return "[INFO] Keine .orig_bak Sicherung im gewählten Profil gefunden.";
        case StrId::InstErrRestoreFailedPrefix: return "[FEHLER] Wiederherstellung fehlgeschlagen: ";
        case StrId::InstOkInstalledAllFmt: return "[OK] DualSense-Setup & Sicherungen auf %d Profil(e) angewendet.";
        case StrId::InstOkSavePrevCfg: return "[OK] config.cfg Snapshot in config.cfg.prev_bak gespeichert.\n";
        case StrId::InstOkSavePrevCtrl: return "[OK] controls.sii Snapshot in controls.sii.prev_bak gespeichert.\n";
        case StrId::InstOkSavePrevDone: return "[OK] Aktuelle Einstellungen (.prev_bak) gesichert! Jederzeit rückgängig machbar.";
        case StrId::InstInfoNoFilesToSave: return "[INFO] Keine config.cfg oder controls.sii zum Sichern gefunden.";
        case StrId::InstOkRestorePrevCfg: return "[OK] config.cfg.prev_bak -> config.cfg zurückgeladen.\n";
        case StrId::InstOkRestorePrevCtrl: return "[OK] controls.sii.prev_bak -> controls.sii zurückgeladen. Vorherige Einstellungen aktiv!";
        case StrId::InstInfoNoPrevBackup: return "[INFO] Keine .prev_bak Sicherung gefunden. Zuerst 'Aktuell sichern' klicken.";

        case StrId::TipLanguage: return "Wechselt Oberfläche und Hilfetexte zwischen Englisch, Türkisch, Deutsch, Französisch, Spanisch, Russisch und Chinesisch.";
        case StrId::TipMasterEnable: return "Hauptschalter. Aktiviert oder deaktiviert sofort alle DualSense-Trigger, Vibrationen und Schaltmakros.";
        case StrId::TipOutputMode: return "Wählt den Ausgabeweg für Vibrationen:\n- USB-Audio Kan. 3-4 VCM: 4-Kanal VCM HD-Haptik per USB-Kabel (Funk fällt auf HID zurück).\n- Smart HID: USB & drahtlose Pico 2 DS5 Bridge.";
        case StrId::TipUsbAudioTest: return "Sendet eine 2s-Testwelle nur an USB-Audio Kan. 3-4 (Lautsprecher stumm) zur VCM-Prüfung.";
        case StrId::TipHideToTrayBtn: return "Minimiert das Fenster ins Windows-Tray; Haptik läuft im Hintergrund weiter. Schließen (X) beendet sauber.";
        case StrId::TipResetDefaults: return "Setzt alle Haptik-Schalter und Regler auf die empfohlenen Standardwerte zurück.";
        case StrId::TipFeatBrake: return "Erzeugt geschwindigkeits- und druckabhängigen Bremswiderstand auf dem L2-Trigger.";
        case StrId::TipFeatAbs: return "Lässt den L2-Trigger mit 15 Hz pulsieren, wenn die Räder ab 15 km/h blockieren (>72% Bremsdruck).";
        case StrId::TipFeatAirPressure: return "Skaliert den L2-Widerstand anhand des Luftkessel-Drucks (weicher bei Luftabfall).";
        case StrId::TipFeatBrakeTemp: return "Simuliert thermisches Bremsfading erst bei anhaltender Überhitzung (>= 196C >2,5s) bis min. 40% ohne ABS zu stören.";
        case StrId::TipFeatEngineOffBrake: return "Gibt einen harten, unverstärkten Bremswiderstand auf L2, wenn der Motor bei Zündung aus ist.";
        case StrId::TipFeatIdleTriggerSleep: return "Entlastet L2/R2-Motoren nach 25s Stillstand ohne Eingabe; wacht sofort bei Berührung auf.";
        case StrId::TipFeatParkBrake: return "Mechanischer Einrastschlag beim Anziehen, Druckluftzischen beim Lösen und R2-Rütteln beim Anfahren mit Bremse.";
        case StrId::TipFeatThrottle: return "Erzeugt fein dosierbaren R2-Gaswiderstand je nach Tempo, Drehzahl und Last.";
        case StrId::TipFeatCruiseControl: return "Macht R2 im Tempomat-Betrieb komplett frei; beim Überholen kehrt der Widerstand weich zurück.";
        case StrId::TipFeatTwoStagePedals: return "Nutzt Sonys 10-Zonen Feedback (0x21) auf L2/R2: weicher 1. Bereich, danach klarer 2. Druckpunkt ohne Klicken.";
        case StrId::TipSliderTwoStage: return "Regelt die Härte der zweiten Pedalstufe hinter dem Übergabepunkt.";
        case StrId::TipSliderTwoStageSplit: return "Legt fest, bei wie viel Prozent Hub (20%–90%) Stufe 2 einsetzt.";
        case StrId::TipFeatHillStrain: return "Vibriert R2 mit 15 Hz, wenn der Motor unter Last bei <= 550 U/min am Berg abwürgt.";
        case StrId::TipFeatWheelspin: return "Vibriert R2 mit 55 Hz, wenn Antriebsräder durchdrehen.";
        case StrId::TipFeatClutchShift: return "R1 als Kupplung: R2 (Hoch) und L2 (Runter) schalten mechanisch mit Körperruck und Kratzen bei Schaltfehlern.";
        case StrId::TipFeatL1SingleStep: return "Bei 2/3-Gang-Schritten schaltet R1 + L1 + R2/L2 vorübergehend nur ±1 Gang, ohne das L1-Makro zu stören.";
        case StrId::TipFeatControllerMacros: return "Fahrt: L1 + Rechter Stick Rechts (flüssiger Blick zum rechten Spiegel) oder Links (flüssiger Schulterblick nach hinten; dreht beim Loslassen zurück; R3 zoomt jederzeit), Hoch/Runter (Kamera). Menü X/O läuft nativ über ETS2.";
        case StrId::TipShiftUpSteps: return "Anzahl der Gänge pro R1+R2 / R1+L2 Zug (1, 2 oder 3 Gänge mit 45ms Haltezeit).";
        case StrId::TipFeatHighRpm: return "Begrenzer-Puls und R2-Vibration ab >= 2600 U/min unter Last.";
        case StrId::TipFeatEngineHum: return "3-stufiges Diesel-Feedback: Leerlauf-Zündtakte, ruhige Autobahn und tiefer Zugbass.";
        case StrId::TipFeatStarter: return "Kompressionsstöße beim Anlassen mit kräftigem Anspringruck.";
        case StrId::TipFeatSurface: return "Geschwindigkeitsabhängige Untergrundtextur bei Gras, Schotter, Erde und Rüttelstreifen.";
        case StrId::TipFeatRoadBumps: return "Erkennt echte Fahrbahnstöße von Brückenfugen und Bordsteinen.";
        case StrId::TipFeatTrailer: return "Zweistufiges metallisches Einrasten der Sattelkupplung beim An- und Abkuppeln.";
        case StrId::TipFeatCrash: return "Kräftiger Einzelstoß bei plötzlicher Kollision oder Schadensanstieg.";
        case StrId::TipFeatBlinker: return "Richtungsbezogenes Klick-Klack im Controller für Blinker und Warnblinker.";
        case StrId::TipFeatRefuel: return "Simuliert Kraftstofffluss, Tankresonanz und Aqua-Lightbar an der Zapfsäule.";
        case StrId::TipFeatAudioSync: return "Greift per WASAPI nur ETS2/ATS-Audio ab (ignoriert Musik/Discord) für satten Motorbass.";
        case StrId::TipFeatLeds: return "Steuert Lightbar nach Drehzahl, Schlafpuls, Tankeffekt und 5 Player-LEDs als Tankanzeige.";
        case StrId::TipFeatSpeedLimitAlert: return "Doppelblitz (Standard #FF00BE) beim Überschreiten des Tempolimits (+2 km/h).";
        case StrId::TipFeatNotificationLeds: return "Eigene Farben für Maut, Fähre/Zug, Lieferung & Abbruch; Blau-Rot Polizeiblitz bei jedem Bußgeld.";
        case StrId::TipFeatMicWarnings: return "Schaltet oder blinkt die orange Mikrofon-LED bei kritischen Motor-/Luft-/Temperaturwarnungen.";
        case StrId::TipRescan: return "Sucht Steam-Bibliotheken nach ETS2 neu ab und aktualisiert lokale/Steam-Profile.";
        case StrId::TipTargetProfile: return "ETS2-Profil für Einrichtung oder Wiederherstellung wählen.";
        case StrId::TipInstallSelected: return "Speichert vorher (.prev_bak) + Original (.orig_bak), installiert scs-telemetry.dll und schreibt das DualSense 2-Ebenen L1-Makro-Layout.";
        case StrId::TipSavePrevBackup: return "Erstellt sofort einen Snapshot (.prev_bak) Ihrer aktuellen config.cfg und controls.sii.";
        case StrId::TipInstallAll: return "Wendet das DualSense L1-Makro-Preset samt .prev_bak und .orig_bak Sicherungen auf ALLE Profile an.";
        case StrId::TipRestorePrevBackup: return "Stellt config.cfg und controls.sii aus dem letzten .prev_bak Snapshot wieder her.";
        case StrId::TipRestoreBackup: return "Stellt die unberührten .orig_bak Originaldateien des gewählten Profils wieder her.";

        case StrId::TelGear: return "GANG";
        case StrId::TelSpeed: return "TEMPO";
        case StrId::TelSpeedUnit: return "km/h";
        case StrId::TelRpm: return "MOTOR";
        case StrId::TelAir: return "DRUCKLUFT";
        case StrId::TelFuel: return "TANK";
        case StrId::TelBrakeTemp: return "BREMSE";
        case StrId::TelCruise: return "TEMPOMAT";
        case StrId::TelSurface: return "BODEN";
        case StrId::TelTrailer: return "AUFLIEGER";
        case StrId::TelClutch: return "KUPPLUNG";
        case StrId::AudioBassLabel: return "Tiefer Bass (LFE)";
        case StrId::AudioTextureLabel: return "Fahrbahn- & Kabinentextur";
        case StrId::ActuatorLeftLabel: return "L-Motor (Tieffrequenz)";
        case StrId::ActuatorRightLabel: return "R-Motor (Textur)";
        case StrId::CardLedPreview: return "Live Controller LED-Telemetrie";
        case StrId::LedBandLegendTitle: return "Drehzahl-Lightbar Bänder";
        case StrId::CardDrivetrainLive: return "Live Getriebe & Motorstatus";
        case StrId::CardSetupLog: return "Installationsprotokoll & Sicherungen";
        case StrId::FooterNote: return "Einstellungen & Logs werden automatisch neben der EXE gespeichert.";

        case StrId::OpenColorStudioBtn: return "Alle LED-Farben anpassen ->";
        case StrId::ColorSectionDriveRpm: return "FAHRT & DREHZAHLBÄNDER";
        case StrId::ColorSectionEventsAlerts: return "EREIGNISSE & MELDUNGEN";
        case StrId::ResetAllColorsBtn: return "Alle zurücksetzen";
        case StrId::ResetSingleColorBtn: return "Standard";
        case StrId::DefaultLabel: return "Standard";
        case StrId::CurrentLabel: return "Aktiv";
        case StrId::ApplyColorCodeBtn: return "Anwenden";
        case StrId::HexCodeLabel: return "Hex-Code (#RRGGBB)";
        case StrId::RgbCodeLabel: return "RGB (0-255)";

        case StrId::LedRoleRpmLow: return "0 - 1000 U/min (Leerlauf)";
        case StrId::LedRoleRpmMid: return "1000 - 2000 U/min (Cruisen)";
        case StrId::LedRoleRpmHigh: return "2000 - 2600 U/min (Drehmoment)";
        case StrId::LedRoleRpmRedline: return "2600+ U/min (Begrenzer)";
        case StrId::LedRoleBlinker: return "Blinker & Warnblinker";
        case StrId::LedRoleSpeedLimit: return "Tempolimit (2x Blitz)";
        case StrId::LedRoleFinePrimary: return "Bußgeld Strobe 1 (Blau)";
        case StrId::LedRoleFineSecondary: return "Bußgeld Strobe 2 (Rot)";
        case StrId::LedRoleSleep: return "Schlafen / Pause (Atmend)";
        case StrId::LedRoleRefuel: return "Betankung (Zapfsäule)";
        case StrId::LedRoleTollgate: return "Mautstelle bezahlt";
        case StrId::LedRoleFerryTrain: return "Fähre / Zug-Überfahrt";
        case StrId::LedRoleJobDelivered: return "Auftrag abgeschlossen";
        case StrId::LedRoleJobCancelled: return "Auftragsabbruch";

        case StrId::ShortcutsLayerNormal: return "Normal (Ebene 1)";
        case StrId::ShortcutsLayerL1: return "L1 Halten (Ebene 2)";
        case StrId::ShortcutsLayerR1: return "R1 Halten (Schaltung)";
        case StrId::ShortcutsLayerMenu: return "Menü-Tasten";
        case StrId::ShortcutsDiagramHint: return "ETS2 zeigt keine DualSense-Symbole (nur Taste 1/2). Ebene oben wechseln oder über ein Label fahren.";
        case StrId::ShortcutsL1DetailBar: return "L1 + R-Stick:   Rechts = Rechter Spiegel   |   Links = Links/Hinten   |   Hoch/Runter = Kamera 1-8   |   R3 = Zoom immer aktiv";
        case StrId::ShortcutsR1DetailBar: return "R1 halten trennt Gas/Bremse & spannt Trigger:   R2 = Hochschalten (1/2/3)   |   L2 = Runterschalten (Stopp N)   |   R1 + L1 = +/-1";
        case StrId::ShortcutsMenuDetailBar: return "In ETS2-Menüs (ohne L1/R1):   L-Stick = Cursor   |   X = Auswählen (Einfachklick)   |   O = Zurück   |   Options = Pausenmenü";

        case StrId::KeyLeftStick: return "L-Stick";
        case StrId::KeyRightStick: return "R-Stick";
        case StrId::KeyTouchpad: return "Touchpad";

        case StrId::ActBrakeShort: return "Bremse";
        case StrId::ActThrottleShort: return "Gas";
        case StrId::ActHoldL1Layer: return "Ebene 2 (Halten)";
        case StrId::ActHoldR1Clutch: return "Halten: Kupplung / Gang";
        case StrId::ActModifierActive: return "AKTIV (Gehalten)";
        case StrId::ActSteering: return "Lenkung";
        case StrId::ActFreeLookShort: return "Freie Innenansicht";
        case StrId::ActL1MirrorsCam: return "L/R Spiegel · H/R Kam";
        case StrId::ActShiftUpShort: return "Hochschalten (1 / 2 / 3)";
        case StrId::ActShiftDownShort: return "Runterschalten (Stopp N)";
        case StrId::ActSingleStepShort: return "+ L1: Einzelschritt (+/-1)";
        case StrId::ActMenuSelectShort: return "Menü: Auswählen";
        case StrId::ActMenuBackShort: return "Menü: Zurück / Abbruch";
        case StrId::ActMenuCursor: return "Menü: Cursor bewegen";

        case StrId::ActParkingBrake: return "Feststellbremse (Space)";
        case StrId::ActAttachTrailer: return "Auflieger An-/Abkuppeln (T)";
        case StrId::ActActivate: return "Aktivieren / Enter";
        case StrId::ActEngineStartStop: return "Motor Start / Stopp (E)";
        case StrId::ActHorn: return "Hupe (H)";
        case StrId::ActAirHorn: return "Lufthorn (N)";
        case StrId::ActLightHorn: return "Lichthupe (J)";
        case StrId::ActHighBeams: return "Fernlicht (K)";
        case StrId::ActLeftBlinker: return "Blinker Links";
        case StrId::ActCruiseDec: return "Tempomat langsamer";
        case StrId::ActRightBlinker: return "Blinker Rechts";
        case StrId::ActCruiseInc: return "Tempomat schneller";
        case StrId::ActHazardLights: return "Warnblinker (F)";
        case StrId::ActCruiseToggle: return "Tempomat Ein/Aus (C)";
        case StrId::ActLightModes: return "Lichtmodus wechseln (L)";
        case StrId::ActBeacons: return "Rundumleuchte (O)";
        case StrId::ActWipers: return "Scheibenwischer (P)";
        case StrId::ActCruiseResume: return "Tempomat fortsetzen";
        case StrId::ActCamZoomShort: return "Kamera-Zoom";
        case StrId::ActCamZoomL1Note: return "Kamera-Zoom (Immer aktiv)";
        case StrId::ActPauseMenu: return "Pausenmenü (Esc)";
        case StrId::ActAdvisorPause: return "Berater / Pause (F1)";
        case StrId::ActWorldMap: return "Weltkarte (M)";
        case StrId::ActDashboardInfo: return "Bordcomputer (I)";
        case StrId::ActRouteAdvisor: return "Routenberater / HUD (F3)";
        case StrId::ActScreenshot: return "Screenshot (F10)";
        case StrId::Count: return "";
    }
    return nullptr;
}

} // namespace detail
