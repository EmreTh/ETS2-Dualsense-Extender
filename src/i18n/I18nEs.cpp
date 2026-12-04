#include "i18n/I18nLocales.h"

namespace detail {

const char* TrEs(StrId id) {
    switch (id) {
        case StrId::WindowTitle: return "ETS2 DualSense Extender";
        case StrId::TelemetryActive: return "ETS2 Activo";
        case StrId::TelemetryWaiting: return "Esperando ETS2";
        case StrId::ControllerConnected: return "DualSense Listo";
        case StrId::ControllerDisconnected: return "Mando Desconectado";
        case StrId::MasterOn: return "HÁPTICA ON";
        case StrId::MasterOff: return "EN PAUSA";
        case StrId::OutputModeLabel: return "Modo de salida:";
        case StrId::OutputModeHid: return "Smart HID (USB y DS5 Bridge Inalámbrico)";
        case StrId::OutputModeUsbAudio: return "Audio USB Can. 3-4 VCM (Cable HD)";
        case StrId::UsbAudioTestBtn: return "Probar Can. 3-4";
        case StrId::UsbAudioStatusHid: return "Modo HID";
        case StrId::UsbAudioStatus4Ch: return "Audio 4C VCM";
        case StrId::UsbAudioStatusFallback: return "HID Respaldo";

        case StrId::R1Held: return "PULSADO";
        case StrId::R1Free: return "Libre";
        case StrId::TrailerAttached: return "Enganchado";
        case StrId::TrailerDetached: return "Desenganchado";

        case StrId::HideToTrayBtn: return "A Bandeja";
        case StrId::TrayMenuRestore: return "Mostrar Ventana";
        case StrId::TrayMenuMasterOn: return "Háptica General: ON (Clic para Apagar)";
        case StrId::TrayMenuMasterOff: return "Háptica General: OFF (Clic para Encender)";
        case StrId::TrayMenuExit: return "Salir por Completo";

        case StrId::AudioSyncDiagOn:
            return "Sync Audio: ACTIVO (Graves %.0f%% | Textura %.0f%%)";
        case StrId::AudioSyncDiagOff: return "Sync Audio: En espera";
        case StrId::TestBannerFmt: return "VISTA PREVIA ACTIVA (%.1fs)  %s";
        case StrId::GearShiftTestHint:
            return "- Mantén R1 y pulsa R2 (Subir) o L2 (Bajar) tras el tope";
        case StrId::TwoStageTestHint:
            return "- Aprieta L2/R2 suavemente 0%->100% para sentir el 2.º nivel";

        case StrId::ResetDefaultsBtn: return "Restablecer";
        case StrId::TryBtn: return "Probar";

        case StrId::TabTriggers: return "Gatillos y Pedales";
        case StrId::TabShifterEngine: return "Cambio y Motor";
        case StrId::TabRoadCabinAudio: return "Carretera, Cabina y Audio";
        case StrId::TabLeds: return "LEDs y Alertas";
        case StrId::TabColorStudio: return "Estudio de Color";
        case StrId::TabSetup: return "Ajuste ETS2";
        case StrId::TabShortcuts: return "Atajos";

        case StrId::CardBrakingSafety: return "Frenado y Seguridad (L2)";
        case StrId::CardThrottleTraction: return "Acelerador y Tracción (R2)";
        case StrId::CardTwoStage: return "Pedales Progresivos de 2 Etapas (L2 / R2)";
        case StrId::CardSequentialShifter: return "Cambio Secuencial con Embrague (R1 + R2/L2)";
        case StrId::CardEngineStarter: return "Motor, Arranque y Corte de RPM";
        case StrId::CardRoadChassis: return "Física de Calzada y Chasis";
        case StrId::CardCabinAux: return "Relés de Cabina y Repostaje";
        case StrId::CardAudioOutput: return "Salida de Mando y Sync WASAPI";
        case StrId::CardLedsAlerts: return "Barra de Luz, Combustible y LEDs de Alerta";
        case StrId::CardColorPaletteList: return "Mapa de Color Barra DualSense";
        case StrId::CardColorEditor: return "Selector Cuadrado y Código Color";
        case StrId::CardInstaller: return "Configurador Seguro de Plugin y Perfil ETS2";

        case StrId::FeatBrake: return "Resistencia de Frenado (L2)";
        case StrId::FeatAbs: return "Pulso ABS en Pedal (L2)";
        case StrId::FeatAirPressure: return "Escala por Presión de Aire (L2)";
        case StrId::FeatBrakeTemp: return "Fatiga Térmica (>= 196C suaviza L2)";
        case StrId::FeatEngineOffBrake: return "Dureza sin Motor / Avería (L2)";
        case StrId::FeatIdleTriggerSleep: return "Reposo en Ralentí (Libera L2/R2 tras 25s)";
        case StrId::FeatParkBrake: return "Bloqueo Freno de Mano y Purga de Aire";
        case StrId::FeatThrottle: return "Acelerador Progresivo (R2)";
        case StrId::FeatCruiseControl: return "Control de Crucero: Liberar Gatillo R2";
        case StrId::FeatTwoStagePedals: return "Activar 2 Etapas (Modo 10 Zonas 0x21)";
        case StrId::LabelTwoStageStiffness: return "Dureza 2.ª Etapa";
        case StrId::LabelTwoStageSplit: return "Punto de Cambio 2.ª";
        case StrId::FeatHillStrain: return "Sobreesfuerzo en Cuesta <= 550 RPM (R2)";
        case StrId::FeatWheelspin: return "Patinaje / Pérdida de Tracción (R2)";
        case StrId::FeatClutchShift: return "Cambio R1 + R2/L2 y Detección de Fallo";
        case StrId::FeatL1SingleStep: return "Mantener R1 + L1: Cambio ±1 (Conserva Macro L1)";
        case StrId::FeatControllerMacros: return "L1 + Stick Der. Espejos Animados y Cámara";
        case StrId::LabelShiftUpSteps: return "Marchas por Toque (R2+ / L2-):";
        case StrId::FeatSurface: return "Hierba, Grava y Bandas Sonoras";
        case StrId::FeatRoadBumps: return "Juntas de Puente y Baches";
        case StrId::FeatTrailer: return "Enganche / Desenganche Quinta Rueda";
        case StrId::FeatEngineHum: return "Par Motor Dinámico y Ralentí";
        case StrId::FeatHighRpm: return "Corte de Inyección >= 2600 RPM";
        case StrId::FeatStarter: return "Compresión de Arranque y Sacudida";
        case StrId::FeatCrash: return "Impacto Único de Colisión";
        case StrId::FeatBlinker: return "Relé Direccional de Intermitentes (Izq/Der)";
        case StrId::FeatRefuel: return "Háptica de Repostaje y LED Agua";
        case StrId::FeatAudioSync: return "Sync Audio-Háptico en Tiempo Real (WASAPI)";
        case StrId::FeatLeds: return "Barra RPM, Respiración Descanso y 5 LEDs Comb.";
        case StrId::FeatSpeedLimitAlert: return "Doble Destello Exceso de Velocidad";
        case StrId::FeatNotificationLeds: return "LEDs Eventos y Multas (Peaje, Ferry, Policía)";
        case StrId::FeatMicWarnings: return "Aviso Crítico Motor/Temperatura (LED Mic)";

        case StrId::RescanBtn: return "Reescanear";
        case StrId::DetectedEts2PathFmt: return "Ruta ETS2 detectada: %s";
        case StrId::PathNotFound: return "[No encontrada - Revisa Steam]";
        case StrId::TargetProfileLabel: return "Perfil Destino:";
        case StrId::ProfileNotFound: return "Sin perfiles (Documentos\\Euro Truck Simulator 2)";
        case StrId::Ets2RunningWarning: return "AVISO: ¡eurotrucks2.exe está ejecutándose! Cierra ETS2 antes de aplicar.";
        case StrId::InstallAndPatchBtn: return "Aplicar DualSense";
        case StrId::SavePrevBackupBtn: return "Guardar (.prev_bak)";
        case StrId::InstallAllProfilesBtn: return "Aplicar a TODOS los perfiles";
        case StrId::RestorePrevBackupBtn: return "Revertir (.prev_bak)";
        case StrId::RestoreBackupBtn: return "Original (.orig_bak)";
        case StrId::StatusPrefixFmt: return "Estado: %s";
        case StrId::InstallerReadyMsg: return "Listo. Elige un perfil para configurar o restaurar.";

        case StrId::ProfileTypeLocal: return "Perfil Local";
        case StrId::ProfileTypeSteam: return "Perfil Steam";
        case StrId::InstErrRunning: return "[ERROR] ¡eurotrucks2.exe está abierto! Cierra el juego primero.";
        case StrId::InstErrNoPath: return "[ERROR] Ruta de ETS2 no encontrada o no seleccionada.";
        case StrId::InstOkDllCopied: return "[OK] scs-telemetry.dll copiado.\n";
        case StrId::InstWarnNoDll: return "[AVISO] Falta scs-telemetry.dll; configurando solo perfil.\n";
        case StrId::InstInfoPluginOnly: return "[INFO] Sin perfil seleccionado; solo se instaló la DLL.";
        case StrId::InstOkOrigBakCfg: return "[OK] Respaldo original permanente creado: config.cfg.orig_bak\n";
        case StrId::InstOkBakCfg: return "[OK] Respaldo config.cfg.bak creado.\n";
        case StrId::InstOkOrigBakCtrl: return "[OK] Respaldo original permanente creado: controls.sii.orig_bak\n";
        case StrId::InstOkBakCtrl: return "[OK] Respaldo controls.sii.bak creado.\n";
        case StrId::InstOkCfgSequential: return "[OK] config.cfg -> cambio secuencial y modo Eco (1.0) configurados.\n";
        case StrId::InstOkControlsPatchedPrefix: return "[OK] Preset DualSense 2 capas L1-Macro controls.sii y config.cfg escrito (`device joy` conservado";
        case StrId::InstOkControlsPatchedSuffix: return "; Copia previa (.prev_bak) guardada. Capa L1: X Freno/Remolque, O Activar/Motor, Cuadrado Bocina/Aire, Triángulo Ráfaga/Largas, Cruceta Intermitentes/Emerg./Crucero, R3 Zoom, Options Menú, L1+Stick Der. Espejos y Cámaras).";
        case StrId::InstWarnStickThrottle: return "\n[AVISO] Acelerador en stick joy.x/y; asigna R2 en Controles de ETS2.";
        case StrId::InstOkControlsCreated: return "[OK] Preset completo DualSense L1-Macro controls.sii y config.cfg creado desde cero.";
        case StrId::InstErrExceptionPrefix: return "[ERROR] Excepción durante la instalación: ";
        case StrId::InstErrNoProfile: return "[ERROR] No hay perfil válido seleccionado.";
        case StrId::InstOkRestoreCfgOrig: return "[OK] config.cfg.orig_bak -> config.cfg restaurado.\n";
        case StrId::InstOkRestoreCfgBak: return "[OK] config.cfg.bak -> config.cfg restaurado.\n";
        case StrId::InstOkRestoreCtrlOrig: return "[OK] controls.sii.orig_bak -> controls.sii restaurado. ¡Ajustes originales activos!";
        case StrId::InstOkRestoreCtrlBak: return "[OK] controls.sii.bak -> controls.sii restaurado. ¡Ajustes originales activos!";
        case StrId::InstInfoNoBackup: return "[INFO] No hay respaldo .orig_bak en este perfil.";
        case StrId::InstErrRestoreFailedPrefix: return "[ERROR] Error al restaurar respaldo: ";
        case StrId::InstOkInstalledAllFmt: return "[OK] Ajuste DualSense y copias aplicados en %d perfil(es).";
        case StrId::InstOkSavePrevCfg: return "[OK] Copia config.cfg guardada en config.cfg.prev_bak.\n";
        case StrId::InstOkSavePrevCtrl: return "[OK] Copia controls.sii guardada en controls.sii.prev_bak.\n";
        case StrId::InstOkSavePrevDone: return "[OK] ¡Ajustes actuales guardados en .prev_bak! Puedes revertir cuando quieras.";
        case StrId::InstInfoNoFilesToSave: return "[INFO] No se encontró config.cfg ni controls.sii para respaldar.";
        case StrId::InstOkRestorePrevCfg: return "[OK] config.cfg.prev_bak -> config.cfg revertido.\n";
        case StrId::InstOkRestorePrevCtrl: return "[OK] controls.sii.prev_bak -> controls.sii revertido. ¡Ajustes previos activos!";
        case StrId::InstInfoNoPrevBackup: return "[INFO] No hay copia .prev_bak. Pulsa 'Guardar' o aplica el ajuste antes.";

        case StrId::TipLanguage: return "Cambia el idioma de la interfaz y ayudas (EN, TR, DE, FR, ES, RU, ZH).";
        case StrId::TipMasterEnable: return "Interruptor principal. Activa o desactiva al instante gatillos, vibraciones y cambios.";
        case StrId::TipOutputMode: return "Elige cómo se envían las vibraciones:\n- Audio USB Can. 3-4 VCM: Háptica HD de 4 canales por USB-C (vuelve a HID sin cable).\n- Smart HID: USB y puente inalámbrico Pico 2 DS5.";
        case StrId::TipUsbAudioTest: return "Envía una onda de prueba de 2s solo a Canales USB 3-4 (altavoz mudo) para verificar VCM.";
        case StrId::TipHideToTrayBtn: return "Oculta la ventana en la bandeja de Windows manteniendo la háptica activa.";
        case StrId::TipResetDefaults: return "Restaura todos los ajustes e intensidades a los valores recomendados.";
        case StrId::TipFeatBrake: return "Resistencia en el gatillo L2 según velocidad y presión de frenado.";
        case StrId::TipFeatAbs: return "Pulsa L2 a 15 Hz al bloquear ruedas en frenadas fuertes (>72%) por encima de 15 km/h.";
        case StrId::TipFeatAirPressure: return "Ajusta la firmeza de L2 según la presión de aire neumática del camión.";
        case StrId::TipFeatBrakeTemp: return "Simula fatiga térmica tras sobrecalentamiento continuo (>= 196C >2.5s) sin cortar el ABS.";
        case StrId::TipFeatEngineOffBrake: return "Freno firme en L2 sin asistencia cuando el motor está apagado con contacto.";
        case StrId::TipFeatIdleTriggerSleep: return "Relaja motores L2/R2 tras 25s detenido sin tocar; despierta al instante con cualquier pulsación.";
        case StrId::TipFeatParkBrake: return "Golpe mecánico al activar freno de mano, purga de aire al soltar y vibración R2 al acelerar frenado.";
        case StrId::TipFeatThrottle: return "Resistencia suave y progresiva en R2 según velocidad, RPM y carga.";
        case StrId::TipFeatCruiseControl: return "Deja R2 libre durante el control de crucero; vuelve suavemente si aceleras para adelantar.";
        case StrId::TipFeatTwoStagePedals: return "Modo Sony 10 zonas (0x21) en L2/R2: recorrido blando hasta el punto de corte y tope firme sin clics.";
        case StrId::TipSliderTwoStage: return "Ajusta la firmeza de la segunda etapa tras superar el punto de corte.";
        case StrId::TipSliderTwoStageSplit: return "Define en qué porcentaje (20%–90%) comienza la segunda etapa.";
        case StrId::TipFeatHillStrain: return "Vibra R2 a 15 Hz cuando el diésel sufre en pendiente <= 550 RPM.";
        case StrId::TipFeatWheelspin: return "Vibra R2 a 55 Hz cuando las ruedas motrices pierden tracción.";
        case StrId::TipFeatClutchShift: return "Mantén R1 como embrague: R2 (Subir) y L2 (Bajar) cambian marchas con golpe mecánico.";
        case StrId::TipFeatL1SingleStep: return "Con pasos de 2 o 3 marchas, mantener R1 + L1 fuerza ±1 marcha sin romper el macro L1.";
        case StrId::TipFeatControllerMacros: return "Conducción: L1 + Stick Der. Derecha (giro fluido al espejo derecho) o Izquierda (giro fluido hacia atrás; vuelve suavemente al soltar; R3 hace zoom siempre), Arriba/Abajo (Cámara). Menú X/O gestionado nativamente por ETS2.";
        case StrId::TipShiftUpSteps: return "Número de marchas por cada pulsación R1+R2 / R1+L2 (1, 2 o 3 marchas, pulso 45ms).";
        case StrId::TipFeatHighRpm: return "Vibración de corte de inyección y pulso en R2 a partir de >= 2600 RPM.";
        case StrId::TipFeatEngineHum: return "Síntesis diésel en 3 fases: pulsos de ralentí, crucero estable y par profundo bajo carga.";
        case StrId::TipFeatStarter: return "Golpes de compresión al dar arranque y sacudida al encender el motor.";
        case StrId::TipFeatSurface: return "Textura dependiente de velocidad sobre hierba, grava, tierra y bandas sonoras.";
        case StrId::TipFeatRoadBumps: return "Filtra vibración plana y reproduce juntas de puente, bordillos y baches reales.";
        case StrId::TipFeatTrailer: return "Doble golpe metálico del cierre de quinta rueda al enganchar o soltar remolque.";
        case StrId::TipFeatCrash: return "Golpe único seco al detectar colisión o aumento brusco de daños.";
        case StrId::TipFeatBlinker: return "Pulsos direccionales izq/der de intermitente y equilibrados en emergencia.";
        case StrId::TipFeatRefuel: return "Flujo líquido, resonancia ascendente del depósito y luz Agua al repostar.";
        case StrId::TipFeatAudioSync: return "Captura solo el audio de ETS2/ATS vía WASAPI (ignora música/Discord) para reforzar graves.";
        case StrId::TipFeatLeds: return "Barra LED por RPM, respiración nocturna al descansar e indicador de combustible en 5 LEDs.";
        case StrId::TipFeatSpeedLimitAlert: return "Doble destello (Magenta #FF00BE por defecto) al superar el límite de vía (+2 km/h).";
        case StrId::TipFeatNotificationLeds: return "Colores propios para Peaje, Ferry/Tren, Entrega, Cancelación y estrobo Azul-Rojo en multas.";
        case StrId::TipFeatMicWarnings: return "Enciende o parpadea el LED naranja del micrófono ante avería o sobrecalentamiento.";
        case StrId::TipRescan: return "Reescanea bibliotecas Steam de ETS2 y actualiza perfiles locales y de Steam.";
        case StrId::TipTargetProfile: return "Elige el perfil de ETS2 a configurar o restaurar.";
        case StrId::TipInstallSelected: return "Guarda copia previa (.prev_bak) + original (.orig_bak), instala scs-telemetry.dll y aplica la capa L1.";
        case StrId::TipSavePrevBackup: return "Guarda al instante tus archivos config.cfg y controls.sii actuales en .prev_bak.";
        case StrId::TipInstallAll: return "Aplica el perfil DualSense L1-Macro (con copias .prev_bak/.orig_bak) a TODOS los perfiles.";
        case StrId::TipRestorePrevBackup: return "Revierte config.cfg y controls.sii a la última copia .prev_bak guardada.";
        case StrId::TipRestoreBackup: return "Restaura los archivos originales .orig_bak intactos del perfil seleccionado.";

        case StrId::TelGear: return "MARCHA";
        case StrId::TelSpeed: return "VELOCIDAD";
        case StrId::TelSpeedUnit: return "km/h";
        case StrId::TelRpm: return "MOTOR";
        case StrId::TelAir: return "AIRE";
        case StrId::TelFuel: return "COMB.";
        case StrId::TelBrakeTemp: return "FRENOS";
        case StrId::TelCruise: return "CRUCERO";
        case StrId::TelSurface: return "SUELO";
        case StrId::TelTrailer: return "REMOLQUE";
        case StrId::TelClutch: return "EMBRAGUE";
        case StrId::AudioBassLabel: return "Graves Profundos (LFE)";
        case StrId::AudioTextureLabel: return "Textura Carretera/Cabina";
        case StrId::ActuatorLeftLabel: return "Motor Izq. (Baja Frec.)";
        case StrId::ActuatorRightLabel: return "Motor Der. (Textura)";
        case StrId::CardLedPreview: return "Telemetría LED en Vivo";
        case StrId::LedBandLegendTitle: return "Bandas RPM Lightbar";
        case StrId::CardDrivetrainLive: return "Estado Cambio y Motor en Vivo";
        case StrId::CardSetupLog: return "Registro y Seguridad de Copias";
        case StrId::FooterNote: return "Ajustes y registros se guardan automáticamente junto al ejecutable.";

        case StrId::OpenColorStudioBtn: return "Personalizar Colores LED ->";
        case StrId::ColorSectionDriveRpm: return "CONDUCCIÓN Y BANDAS RPM";
        case StrId::ColorSectionEventsAlerts: return "EVENTOS Y NOTIFICACIONES";
        case StrId::ResetAllColorsBtn: return "Restablecer Todo";
        case StrId::ResetSingleColorBtn: return "Defecto";
        case StrId::DefaultLabel: return "Defecto";
        case StrId::CurrentLabel: return "Activo";
        case StrId::ApplyColorCodeBtn: return "Aplicar";
        case StrId::HexCodeLabel: return "Código Hex (#RRGGBB)";
        case StrId::RgbCodeLabel: return "RGB (0-255)";

        case StrId::LedRoleRpmLow: return "0 - 1000 RPM (Ralentí)";
        case StrId::LedRoleRpmMid: return "1000 - 2000 RPM (Crucero)";
        case StrId::LedRoleRpmHigh: return "2000 - 2600 RPM (Par Alto)";
        case StrId::LedRoleRpmRedline: return "2600+ RPM (Corte)";
        case StrId::LedRoleBlinker: return "Intermitentes y Emergencia";
        case StrId::LedRoleSpeedLimit: return "Límite Velocidad (2x Destello)";
        case StrId::LedRoleFinePrimary: return "Multa Estrobo 1 (Azul)";
        case StrId::LedRoleFineSecondary: return "Multa Estrobo 2 (Rojo)";
        case StrId::LedRoleSleep: return "Descanso / Sueño (Suave)";
        case StrId::LedRoleRefuel: return "Repostaje (Gasolinera)";
        case StrId::LedRoleTollgate: return "Peaje Pagado";
        case StrId::LedRoleFerryTrain: return "Cruce en Ferry / Tren";
        case StrId::LedRoleJobDelivered: return "Entrega Completada";
        case StrId::LedRoleJobCancelled: return "Trabajo Cancelado";

        case StrId::ShortcutsLayerNormal: return "Normal (Capa 1)";
        case StrId::ShortcutsLayerL1: return "Mantener L1 (Capa 2)";
        case StrId::ShortcutsLayerR1: return "Mantener R1 (Cambio)";
        case StrId::ShortcutsLayerMenu: return "Controles Menú";
        case StrId::ShortcutsDiagramHint: return "ETS2 no muestra iconos DualSense (solo Botón 1/2). Cambia de capa arriba o pasa el cursor por una etiqueta.";
        case StrId::ShortcutsL1DetailBar: return "L1 + Stick D.:   Der. = Espejo derecho animado   |   Izq. = Izquierda/Atrás   |   Arr./Abj. = Cámara 1-8   |   R3 = Zoom siempre";
        case StrId::ShortcutsR1DetailBar: return "Mantén R1 (embrague):   R2 = Subir marcha (1/2/3)   |   L2 = Bajar marcha (para en N)   |   R1 + L1 = Paso simple (+/-1)";
        case StrId::ShortcutsMenuDetailBar: return "En menús ETS2 (sin L1/R1):   Stick I. = Cursor   |   X = Seleccionar (clic único)   |   O = Volver   |   Options = Menú de pausa";

        case StrId::KeyLeftStick: return "Stick I.";
        case StrId::KeyRightStick: return "Stick D.";
        case StrId::KeyTouchpad: return "Panel Táctil";

        case StrId::ActBrakeShort: return "Freno";
        case StrId::ActThrottleShort: return "Acelerador";
        case StrId::ActHoldL1Layer: return "Capa 2 (Mantener)";
        case StrId::ActHoldR1Clutch: return "Mantener: Embrague";
        case StrId::ActModifierActive: return "ACTIVO (Pulsado)";
        case StrId::ActSteering: return "Dirección";
        case StrId::ActFreeLookShort: return "Vista libre cabina";
        case StrId::ActL1MirrorsCam: return "I/D Espejos · A/B Cám";
        case StrId::ActShiftUpShort: return "Subir marcha (1/2/3)";
        case StrId::ActShiftDownShort: return "Bajar marcha (para N)";
        case StrId::ActSingleStepShort: return "+ L1: 1 marcha (+/-1)";
        case StrId::ActMenuSelectShort: return "Menú: Seleccionar";
        case StrId::ActMenuBackShort: return "Menú: Volver / Cancelar";
        case StrId::ActMenuCursor: return "Menú: Mover cursor";

        case StrId::ActParkingBrake: return "Freno de mano (Espacio)";
        case StrId::ActAttachTrailer: return "Enganchar / Soltar remolque (T)";
        case StrId::ActActivate: return "Activar / Enter";
        case StrId::ActEngineStartStop: return "Arrancar / Apagar motor (E)";
        case StrId::ActHorn: return "Bocina (H)";
        case StrId::ActAirHorn: return "Bocina de aire (N)";
        case StrId::ActLightHorn: return "Ráfaga de luces (J)";
        case StrId::ActHighBeams: return "Luces largas (K)";
        case StrId::ActLeftBlinker: return "Intermitente izquierdo";
        case StrId::ActCruiseDec: return "Crucero velocidad -";
        case StrId::ActRightBlinker: return "Intermitente derecho";
        case StrId::ActCruiseInc: return "Crucero velocidad +";
        case StrId::ActHazardLights: return "Luces de emergencia (F)";
        case StrId::ActCruiseToggle: return "Control de crucero On/Off (C)";
        case StrId::ActLightModes: return "Modos de luces (L)";
        case StrId::ActBeacons: return "Rotativos / Baliza (O)";
        case StrId::ActWipers: return "Limpiaparabrisas (P)";
        case StrId::ActCruiseResume: return "Reanudar crucero";
        case StrId::ActCamZoomShort: return "Zoom de cámara";
        case StrId::ActCamZoomL1Note: return "Zoom de cámara (Siempre activo)";
        case StrId::ActPauseMenu: return "Menú de pausa (Esc)";
        case StrId::ActAdvisorPause: return "Asistente / Pausa (F1)";
        case StrId::ActWorldMap: return "Mapa del mundo (M)";
        case StrId::ActDashboardInfo: return "Ordenador de a bordo (I)";
        case StrId::ActRouteAdvisor: return "Route Advisor / HUD (F3)";
        case StrId::ActScreenshot: return "Captura de pantalla (F10)";
        case StrId::Count: return "";
    }
    return nullptr;
}

} // namespace detail
