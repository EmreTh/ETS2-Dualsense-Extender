#include "i18n/I18nLocales.h"

namespace detail {

const char* TrFr(StrId id) {
    switch (id) {
        case StrId::WindowTitle: return "ETS2 DualSense Extender";
        case StrId::TelemetryActive: return "ETS2 Actif";
        case StrId::TelemetryWaiting: return "Attente ETS2";
        case StrId::ControllerConnected: return "DualSense Prêt";
        case StrId::ControllerDisconnected: return "Manette Hors Ligne";
        case StrId::MasterOn: return "HAPTIQUE ON";
        case StrId::MasterOff: return "EN PAUSE";
        case StrId::OutputModeLabel: return "Mode de sortie :";
        case StrId::OutputModeHid: return "Smart HID (USB & DS5 Bridge sans fil)";
        case StrId::OutputModeUsbAudio: return "Audio USB Can. 3-4 VCM (Câble HD)";
        case StrId::UsbAudioTestBtn: return "Test Can. 3-4";
        case StrId::UsbAudioStatusHid: return "Mode HID";
        case StrId::UsbAudioStatus4Ch: return "Audio 4C VCM";
        case StrId::UsbAudioStatusFallback: return "Repli HID";

        case StrId::R1Held: return "MAINTENU";
        case StrId::R1Free: return "Libre";
        case StrId::TrailerAttached: return "Attelée";
        case StrId::TrailerDetached: return "Détachée";

        case StrId::HideToTrayBtn: return "Réduire";
        case StrId::TrayMenuRestore: return "Afficher la fenêtre";
        case StrId::TrayMenuMasterOn: return "Haptique : ACTIVE (Cliquer pour couper)";
        case StrId::TrayMenuMasterOff: return "Haptique : COUPÉE (Cliquer pour activer)";
        case StrId::TrayMenuExit: return "Quitter complètement";

        case StrId::AudioSyncDiagOn:
            return "Sync Audio : ACTIF (Basses %.0f%% | Texture %.0f%%)";
        case StrId::AudioSyncDiagOff: return "Sync Audio : Veille";
        case StrId::TestBannerFmt: return "APERÇU ACTIF (%.1fs)  %s";
        case StrId::GearShiftTestHint:
            return "- Maintenez R1 et tirez R2 (+) ou L2 (-) après le cran";
        case StrId::TwoStageTestHint:
            return "- Pressez doucement L2/R2 de 0% à 100% pour sentir le 2e palier";

        case StrId::ResetDefaultsBtn: return "Par défaut";
        case StrId::TryBtn: return "Tester";

        case StrId::TabTriggers: return "Gâchettes & Pédales";
        case StrId::TabShifterEngine: return "Boîte & Moteur";
        case StrId::TabRoadCabinAudio: return "Route, Cabine & Audio";
        case StrId::TabLeds: return "LEDs & Alertes";
        case StrId::TabColorStudio: return "Studio Couleurs";
        case StrId::TabSetup: return "Config. ETS2";
        case StrId::TabShortcuts: return "Raccourcis";

        case StrId::CardBrakingSafety: return "Freinage & Sécurité (L2)";
        case StrId::CardThrottleTraction: return "Accélération & Motricité (R2)";
        case StrId::CardTwoStage: return "Pédales Progressives à 2 Niveaux (L2 / R2)";
        case StrId::CardSequentialShifter: return "Boîte Séquentielle + Embrayage (R1 + R2/L2)";
        case StrId::CardEngineStarter: return "Moteur, Démarreur & Rupteur";
        case StrId::CardRoadChassis: return "Chaussée & Physique Châssis";
        case StrId::CardCabinAux: return "Relais Cabine & Ravitaillement";
        case StrId::CardAudioOutput: return "Sortie Manette & Sync Audio WASAPI";
        case StrId::CardLedsAlerts: return "Barre Lumineuse, Jauge & LEDs d'Alerte";
        case StrId::CardColorPaletteList: return "Palette de Couleurs DualSense";
        case StrId::CardColorEditor: return "Sélecteur Carré & Code Couleur";
        case StrId::CardInstaller: return "Configurateur Sûr Plugin & Profil ETS2";

        case StrId::FeatBrake: return "Résistance au Freinage (L2)";
        case StrId::FeatAbs: return "Pulsation ABS (L2)";
        case StrId::FeatAirPressure: return "Échelle Pression d'Air (L2)";
        case StrId::FeatBrakeTemp: return "Surchauffe Freins (>= 196C assouplit L2)";
        case StrId::FeatEngineOffBrake: return "Dureté Pédale Moteur Coupé (L2)";
        case StrId::FeatIdleTriggerSleep: return "Mise en veille à l'arrêt (L2/R2 après 25s)";
        case StrId::FeatParkBrake: return "Frein de Parc & Détente Pneumatique";
        case StrId::FeatThrottle: return "Accélérateur Progressif (R2)";
        case StrId::FeatCruiseControl: return "Régulateur : Libérer la gâchette R2";
        case StrId::FeatTwoStagePedals: return "Pédales 2 Niveaux (Mode 10 Zones 0x21)";
        case StrId::LabelTwoStageStiffness: return "Dureté 2e Niveau";
        case StrId::LabelTwoStageSplit: return "Seuil 2e Niveau";
        case StrId::FeatHillStrain: return "Sous-Régime en Côte <= 550 tr/min (R2)";
        case StrId::FeatWheelspin: return "Patinage / Perte d'Adhérence (R2)";
        case StrId::FeatClutchShift: return "Passage R1 + R2/L2 & Détection Faux Rapport";
        case StrId::FeatL1SingleStep: return "R1 + L1 : Passage ±1 Rapport (Garde Macro L1)";
        case StrId::FeatControllerMacros: return "L1 + Stick Droit Rétros Animés & Caméra";
        case StrId::LabelShiftUpSteps: return "Rapports / Tirage (R2+ / L2-) :";
        case StrId::FeatSurface: return "Herbe, Gravier & Bandes Rugueuses";
        case StrId::FeatRoadBumps: return "Joints de Pont & Chocs de Suspension";
        case StrId::FeatTrailer: return "Attelage / Dételage Sellette (Kingpin)";
        case StrId::FeatEngineHum: return "Couple Moteur Dynamique & Ralenti";
        case StrId::FeatHighRpm: return "Rupteur Haut Régime >= 2600 tr/min";
        case StrId::FeatStarter: return "Compression Démarreur & À-coup d'Allumage";
        case StrId::FeatCrash: return "Impact de Collision Unique";
        case StrId::FeatBlinker: return "Relais Clignotants & Feux de Détresse (G/D)";
        case StrId::FeatRefuel: return "Ravitaillement Liquide & LED Aqua";
        case StrId::FeatAudioSync: return "Sync Audio-Haptique Temps Réel (WASAPI)";
        case StrId::FeatLeds: return "Lightbar Régime, Respiration & Jauge 5 LEDs";
        case StrId::FeatSpeedLimitAlert: return "Double Flash Excès de Vitesse";
        case StrId::FeatNotificationLeds: return "LEDs Événements & Amendes (Péage, Ferry, Police)";
        case StrId::FeatMicWarnings: return "Alerte Critique Moteur/Surchauffe (LED Micro)";

        case StrId::RescanBtn: return "Rescanner";
        case StrId::DetectedEts2PathFmt: return "Dossier ETS2 détecté : %s";
        case StrId::PathNotFound: return "[Introuvable - Vérifier Steam]";
        case StrId::TargetProfileLabel: return "Profil Cible :";
        case StrId::ProfileNotFound: return "Aucun profil trouvé (Documents\\Euro Truck Simulator 2)";
        case StrId::Ets2RunningWarning: return "ATTENTION : eurotrucks2.exe est lancé ! Fermez le jeu avant d'appliquer.";
        case StrId::InstallAndPatchBtn: return "Appliquer DualSense";
        case StrId::SavePrevBackupBtn: return "Sauver (.prev_bak)";
        case StrId::InstallAllProfilesBtn: return "Appliquer à TOUS les profils";
        case StrId::RestorePrevBackupBtn: return "Revenir (.prev_bak)";
        case StrId::RestoreBackupBtn: return "Origine (.orig_bak)";
        case StrId::StatusPrefixFmt: return "Statut : %s";
        case StrId::InstallerReadyMsg: return "Prêt. Sélectionnez un profil à configurer ou restaurer.";

        case StrId::ProfileTypeLocal: return "Profil Local";
        case StrId::ProfileTypeSteam: return "Profil Steam";
        case StrId::InstErrRunning: return "[ERREUR] eurotrucks2.exe est actif ! Fermez le jeu d'abord.";
        case StrId::InstErrNoPath: return "[ERREUR] Dossier ETS2 introuvable ou non sélectionné.";
        case StrId::InstOkDllCopied: return "[OK] scs-telemetry.dll copié.\n";
        case StrId::InstWarnNoDll: return "[AVERT.] scs-telemetry.dll absent, configuration du profil seul.\n";
        case StrId::InstInfoPluginOnly: return "[INFO] Aucun profil choisi ; DLL du plugin seule installée.";
        case StrId::InstOkOrigBakCfg: return "[OK] Sauvegarde originale créée : config.cfg.orig_bak\n";
        case StrId::InstOkBakCfg: return "[OK] Sauvegarde config.cfg.bak créée.\n";
        case StrId::InstOkOrigBakCtrl: return "[OK] Sauvegarde originale créée : controls.sii.orig_bak\n";
        case StrId::InstOkBakCtrl: return "[OK] Sauvegarde controls.sii.bak créée.\n";
        case StrId::InstOkCfgSequential: return "[OK] config.cfg -> boîte séquentielle & mode Eco (1.0) configurés.\n";
        case StrId::InstOkControlsPatchedPrefix: return "[OK] Preset DualSense 2 couches L1-Macro controls.sii & config.cfg écrit (`device joy` conservé";
        case StrId::InstOkControlsPatchedSuffix: return "; Instantané (.prev_bak) sauvé. Couche L1 : X Frein/Remorque, O Activer/Moteur, Carré Klaxon/Trompe, Triangle Appel/Phares, Croix Clignotants/Détresse/Régul., R3 Zoom, Options Menu, L1+Stick Droit Rétro & Caméra).";
        case StrId::InstWarnStickThrottle: return "\n[AVERT.] Accélérateur sur stick joy.x/y ; assignez R2 dans les contrôles ETS2.";
        case StrId::InstOkControlsCreated: return "[OK] Preset complet DualSense L1-Macro controls.sii & config.cfg créé.";
        case StrId::InstErrExceptionPrefix: return "[ERREUR] Exception durant l'installation : ";
        case StrId::InstErrNoProfile: return "[ERREUR] Aucun profil valide sélectionné.";
        case StrId::InstOkRestoreCfgOrig: return "[OK] config.cfg.orig_bak -> config.cfg restauré.\n";
        case StrId::InstOkRestoreCfgBak: return "[OK] config.cfg.bak -> config.cfg restauré.\n";
        case StrId::InstOkRestoreCtrlOrig: return "[OK] controls.sii.orig_bak -> controls.sii restauré. Réglages d'origine actifs !";
        case StrId::InstOkRestoreCtrlBak: return "[OK] controls.sii.bak -> controls.sii restauré. Réglages d'origine actifs !";
        case StrId::InstInfoNoBackup: return "[INFO] Aucune sauvegarde .orig_bak trouvée dans ce profil.";
        case StrId::InstErrRestoreFailedPrefix: return "[ERREUR] Échec de restauration : ";
        case StrId::InstOkInstalledAllFmt: return "[OK] Configuration DualSense & sauvegardes appliquées sur %d profil(s).";
        case StrId::InstOkSavePrevCfg: return "[OK] Instantané config.cfg sauvé dans config.cfg.prev_bak.\n";
        case StrId::InstOkSavePrevCtrl: return "[OK] Instantané controls.sii sauvé dans controls.sii.prev_bak.\n";
        case StrId::InstOkSavePrevDone: return "[OK] Vos réglages actuels (.prev_bak) sont sauvegardés ! Revenez en arrière à tout moment.";
        case StrId::InstInfoNoFilesToSave: return "[INFO] Aucun config.cfg ou controls.sii à sauvegarder dans ce profil.";
        case StrId::InstOkRestorePrevCfg: return "[OK] config.cfg.prev_bak -> config.cfg restauré.\n";
        case StrId::InstOkRestorePrevCtrl: return "[OK] controls.sii.prev_bak -> controls.sii restauré. Vos réglages précédents sont actifs !";
        case StrId::InstInfoNoPrevBackup: return "[INFO] Aucun instantané .prev_bak trouvé. Cliquez d'abord sur 'Sauver'.";

        case StrId::TipLanguage: return "Change la langue de l'interface et des infobulles (EN, TR, DE, FR, ES, RU, ZH).";
        case StrId::TipMasterEnable: return "Interrupteur général. Active ou coupe instantanément toutes les vibrations et gâchettes DualSense.";
        case StrId::TipOutputMode: return "Choisit la sortie des vibrations :\n- Audio USB Can. 3-4 VCM : Haptique HD 4 canaux par câble USB (repli HID sans fil).\n- Smart HID : USB et adaptateur sans fil Pico 2 DS5 Bridge.";
        case StrId::TipUsbAudioTest: return "Envoie un signal de test de 2s uniquement sur les canaux USB Audio 3-4 (haut-parleur muet).";
        case StrId::TipHideToTrayBtn: return "Réduit la fenêtre dans la zone de notification Windows tout en gardant l'haptique active.";
        case StrId::TipResetDefaults: return "Restaure tous les interrupteurs et curseurs haptiques aux valeurs recommandées.";
        case StrId::TipFeatBrake: return "Applique sur L2 une résistance de frein proportionnelle à la vitesse et à la pression.";
        case StrId::TipFeatAbs: return "Fait pulser L2 à 15 Hz lorsque les roues bloquent au freinage fort (>72%) au-dessus de 15 km/h.";
        case StrId::TipFeatAirPressure: return "Adapte la résistance de L2 à la pression d'air pneumatique du camion.";
        case StrId::TipFeatBrakeTemp: return "Simule l'échauffement des freins après surchauffe prolongée (>= 196C >2,5s) sans couper l'ABS.";
        case StrId::TipFeatEngineOffBrake: return "Pédale L2 ferme sans assistance lorsque le moteur est éteint avec le contact mis.";
        case StrId::TipFeatIdleTriggerSleep: return "Met L2/R2 en veille après 25s d'immobilité totale ; réveil instantané dès qu'on touche.";
        case StrId::TipFeatParkBrake: return "Choc mécanique à l'enclenchement, purge d'air au relâchement et vibration R2 si vous accélérez frein serré.";
        case StrId::TipFeatThrottle: return "Résistance progressive de la gâchette R2 selon la vitesse, le régime et la charge.";
        case StrId::TipFeatCruiseControl: return "Libère totalement R2 sous régulateur de vitesse ; la résistance revient doucement en doublant.";
        case StrId::TipFeatTwoStagePedals: return "Mode Sony 10 zones (0x21) sur L2/R2 : course souple au 1er niveau puis palier ferme sans claquement.";
        case StrId::TipSliderTwoStage: return "Règle la fermeté du second palier après le point de bascule.";
        case StrId::TipSliderTwoStageSplit: return "Définit le seuil de course (20% à 90%) déclenchant le second niveau.";
        case StrId::TipFeatHillStrain: return "Vibre R2 à 15 Hz quand le diesel peine en côte <= 550 tr/min sous charge.";
        case StrId::TipFeatWheelspin: return "Vibre R2 à 55 Hz lorsque les roues motrices patinent.";
        case StrId::TipFeatClutchShift: return "Maintenir R1 comme embrayage : R2 (Monter) et L2 (Descendre) passent les rapports avec secousse mécanique.";
        case StrId::TipFeatL1SingleStep: return "Avec pas de 2 ou 3 vitesses, maintenir R1 + L1 force temporairement ±1 rapport sans casser votre macro L1.";
        case StrId::TipFeatControllerMacros: return "Conduite : L1 + Stick Droit Droite (rotation fluide rétro droit) ou Gauche (rotation fluide vers l'arrière ; retour doux au centre ; R3 zoome toujours), Haut/Bas (Caméra). Menu X/O géré nativement par ETS2.";
        case StrId::TipShiftUpSteps: return "Nombre de vitesses passées par tirage R1+R2 / R1+L2 (1, 2 ou 3 rapports, maintien 45 ms).";
        case StrId::TipFeatHighRpm: return "Secousse rupteur et vibration R2 dès >= 2600 tr/min sous charge.";
        case StrId::TipFeatEngineHum: return "Haptique diesel à 3 régimes : impulsions ralenti, croisière douce et couple profond.";
        case StrId::TipFeatStarter: return "À-coups de compression au démarreur suivis du grondement de démarrage.";
        case StrId::TipFeatSurface: return "Texture liée à la vitesse sur herbe, gravier, terre et bandes rugueuses.";
        case StrId::TipFeatRoadBumps: return "Filtre le bruit plat et restitue les joints de ponts, trottoirs et nids-de-poule.";
        case StrId::TipFeatTrailer: return "Verrouillage métallique de la sellette en 2 temps lors de l'attelage/dételage.";
        case StrId::TipFeatCrash: return "Coup net unique lors d'une collision ou d'une décélération brutale.";
        case StrId::TipFeatBlinker: return "Impulsions gauche/droite de relais clignotant et feux de détresse équilibrés.";
        case StrId::TipFeatRefuel: return "Flux de carburant, résonance montante du réservoir et halo Aqua à la pompe.";
        case StrId::TipFeatAudioSync: return "Capture uniquement l'audio ETS2/ATS via WASAPI (ignore musique/Discord) pour enrichir les basses moteur.";
        case StrId::TipFeatLeds: return "Barre lumineuse selon régime, respiration nuit au repos, jauge carburant sur les 5 LEDs.";
        case StrId::TipFeatSpeedLimitAlert: return "Double flash visible (Magenta #FF00BE par défaut) au dépassement de limitation (+2 km/h).";
        case StrId::TipFeatNotificationLeds: return "Couleurs dédiées pour Péage, Ferry/Train, Livraison, Annulation et gyrophare Bleu-Rouge sur toute amende.";
        case StrId::TipFeatMicWarnings: return "Allume ou fait clignoter la LED orange du micro en cas d'alerte critique.";
        case StrId::TipRescan: return "Rescanne les bibliothèques Steam ETS2 et actualise les profils Documents.";
        case StrId::TipTargetProfile: return "Choisissez le profil ETS2 à configurer ou restaurer.";
        case StrId::TipInstallSelected: return "Sauvegarde vos réglages (.prev_bak + .orig_bak), installe scs-telemetry.dll et applique le profil L1-Macro.";
        case StrId::TipSavePrevBackup: return "Enregistre immédiatement vos fichiers config.cfg et controls.sii actuels dans .prev_bak.";
        case StrId::TipInstallAll: return "Applique le profil L1-Macro DualSense (avec sauvegardes .prev_bak/.orig_bak) à TOUS les profils.";
        case StrId::TipRestorePrevBackup: return "Restaure config.cfg et controls.sii depuis la dernière sauvegarde .prev_bak.";
        case StrId::TipRestoreBackup: return "Restaure les fichiers originaux .orig_bak intacts du profil sélectionné.";

        case StrId::TelGear: return "RAPPORT";
        case StrId::TelSpeed: return "VITESSE";
        case StrId::TelSpeedUnit: return "km/h";
        case StrId::TelRpm: return "MOTEUR";
        case StrId::TelAir: return "AIR";
        case StrId::TelFuel: return "CARBURANT";
        case StrId::TelBrakeTemp: return "FREINS";
        case StrId::TelCruise: return "RÉGULATEUR";
        case StrId::TelSurface: return "SOL";
        case StrId::TelTrailer: return "REMORQUE";
        case StrId::TelClutch: return "EMBRAYAGE";
        case StrId::AudioBassLabel: return "Basses Profondes (LFE)";
        case StrId::AudioTextureLabel: return "Texture Route & Cabine";
        case StrId::ActuatorLeftLabel: return "Moteur G (Basses Fréq.)";
        case StrId::ActuatorRightLabel: return "Moteur D (Texture)";
        case StrId::CardLedPreview: return "Télémétrie LED Manette en Direct";
        case StrId::LedBandLegendTitle: return "Plages de Régime Lightbar";
        case StrId::CardDrivetrainLive: return "État Boîte & Moteur en Direct";
        case StrId::CardSetupLog: return "Journal & Sécurité des Sauvegardes";
        case StrId::FooterNote: return "Les paramètres et journaux sont enregistrés automatiquement près de l'EXE.";

        case StrId::OpenColorStudioBtn: return "Personnaliser les Couleurs LED ->";
        case StrId::ColorSectionDriveRpm: return "CONDUITE & PLAGES RÉGIME";
        case StrId::ColorSectionEventsAlerts: return "ÉVÉNEMENTS & ALERTES";
        case StrId::ResetAllColorsBtn: return "Tout réinitialiser";
        case StrId::ResetSingleColorBtn: return "Défaut";
        case StrId::DefaultLabel: return "Défaut";
        case StrId::CurrentLabel: return "Actif";
        case StrId::ApplyColorCodeBtn: return "Appliquer";
        case StrId::HexCodeLabel: return "Code Hex (#RRGGBB)";
        case StrId::RgbCodeLabel: return "RVB (0-255)";

        case StrId::LedRoleRpmLow: return "0 - 1000 tr/min (Ralenti)";
        case StrId::LedRoleRpmMid: return "1000 - 2000 tr/min (Croisière)";
        case StrId::LedRoleRpmHigh: return "2000 - 2600 tr/min (Couple Haut)";
        case StrId::LedRoleRpmRedline: return "2600+ tr/min (Rupteur)";
        case StrId::LedRoleBlinker: return "Clignotants & Détresse";
        case StrId::LedRoleSpeedLimit: return "Excès Vitesse (2x Flash)";
        case StrId::LedRoleFinePrimary: return "Amende Gyrophare 1 (Bleu)";
        case StrId::LedRoleFineSecondary: return "Amende Gyrophare 2 (Rouge)";
        case StrId::LedRoleSleep: return "Repos / Sommeil (Respiration)";
        case StrId::LedRoleRefuel: return "Ravitaillement (Station)";
        case StrId::LedRoleTollgate: return "Péage Payé";
        case StrId::LedRoleFerryTrain: return "Traversée Ferry / Train";
        case StrId::LedRoleJobDelivered: return "Mission Livrée";
        case StrId::LedRoleJobCancelled: return "Mission Annulée";

        case StrId::ShortcutsLayerNormal: return "Normal (Couche 1)";
        case StrId::ShortcutsLayerL1: return "Maintenir L1 (Couche 2)";
        case StrId::ShortcutsLayerR1: return "Maintenir R1 (Boîte)";
        case StrId::ShortcutsLayerMenu: return "Touches Menu";
        case StrId::ShortcutsDiagramHint: return "ETS2 n'affiche pas les icônes DualSense (Bouton 1/2). Changez de couche ci-dessus ou survolez un libellé.";
        case StrId::ShortcutsL1DetailBar: return "L1 + Stick D. :   Droite = Rétro droit animé   |   Gauche = Arrière gauche   |   Haut/Bas = Caméra 1-8   |   R3 = Zoom toujours actif";
        case StrId::ShortcutsR1DetailBar: return "Maintenez R1 (embrayage) :   R2 = Monter rapport (1/2/3)   |   L2 = Descendre (stop à N)   |   R1 + L1 = Passage simple (+/-1)";
        case StrId::ShortcutsMenuDetailBar: return "Dans les menus ETS2 (sans L1/R1) :   Stick G. = Curseur   |   X = Sélectionner (clic unique)   |   O = Retour   |   Options = Menu Pause";

        case StrId::KeyLeftStick: return "Stick G.";
        case StrId::KeyRightStick: return "Stick D.";
        case StrId::KeyTouchpad: return "Pavé Tactile";

        case StrId::ActBrakeShort: return "Frein";
        case StrId::ActThrottleShort: return "Accélérateur";
        case StrId::ActHoldL1Layer: return "Couche 2 (Maintenir)";
        case StrId::ActHoldR1Clutch: return "Maintenir : Embrayage";
        case StrId::ActModifierActive: return "ACTIF (Maintenu)";
        case StrId::ActSteering: return "Direction";
        case StrId::ActFreeLookShort: return "Vue libre cabine";
        case StrId::ActL1MirrorsCam: return "G/D Rétros · H/B Cam";
        case StrId::ActShiftUpShort: return "Monter rapport (1/2/3)";
        case StrId::ActShiftDownShort: return "Descendre (stop à N)";
        case StrId::ActSingleStepShort: return "+ L1 : 1 rapport (+/-1)";
        case StrId::ActMenuSelectShort: return "Menu : Sélectionner";
        case StrId::ActMenuBackShort: return "Menu : Retour / Annuler";
        case StrId::ActMenuCursor: return "Menu : Déplacer curseur";

        case StrId::ActParkingBrake: return "Frein de parc (Espace)";
        case StrId::ActAttachTrailer: return "Atteler / Dételer (T)";
        case StrId::ActActivate: return "Activer / Entrée";
        case StrId::ActEngineStartStop: return "Démarrer / Couper moteur (E)";
        case StrId::ActHorn: return "Klaxon (H)";
        case StrId::ActAirHorn: return "Trompe pneumatique (N)";
        case StrId::ActLightHorn: return "Appel de phares (J)";
        case StrId::ActHighBeams: return "Feux de route (K)";
        case StrId::ActLeftBlinker: return "Clignotant gauche";
        case StrId::ActCruiseDec: return "Régulateur vitesse -";
        case StrId::ActRightBlinker: return "Clignotant droit";
        case StrId::ActCruiseInc: return "Régulateur vitesse +";
        case StrId::ActHazardLights: return "Feux de détresse (F)";
        case StrId::ActCruiseToggle: return "Régulateur On/Off (C)";
        case StrId::ActLightModes: return "Mode éclairage (L)";
        case StrId::ActBeacons: return "Gyrophares (O)";
        case StrId::ActWipers: return "Essuie-glaces (P)";
        case StrId::ActCruiseResume: return "Reprendre régulateur";
        case StrId::ActCamZoomShort: return "Zoom caméra";
        case StrId::ActCamZoomL1Note: return "Zoom caméra (Toujours actif)";
        case StrId::ActPauseMenu: return "Menu Pause (Échap)";
        case StrId::ActAdvisorPause: return "Conseiller / Pause (F1)";
        case StrId::ActWorldMap: return "Carte du monde (M)";
        case StrId::ActDashboardInfo: return "Ordinateur de bord (I)";
        case StrId::ActRouteAdvisor: return "Route Advisor / HUD (F3)";
        case StrId::ActScreenshot: return "Capture d'écran (F10)";
        case StrId::Count: return "";
    }
    return nullptr;
}

} // namespace detail
