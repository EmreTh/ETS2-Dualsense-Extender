#include "i18n/I18nLocales.h"

namespace detail {

const char* TrRu(StrId id) {
    switch (id) {
        case StrId::WindowTitle: return "ETS2 DualSense Extender";
        case StrId::TelemetryActive: return "ETS2 Активна";
        case StrId::TelemetryWaiting: return "Ждём ETS2";
        case StrId::ControllerConnected: return "DualSense Готов";
        case StrId::ControllerDisconnected: return "Геймпад Отключён";
        case StrId::MasterOn: return "ВИБРАЦИЯ ВКЛ";
        case StrId::MasterOff: return "ПАУЗА";
        case StrId::OutputModeLabel: return "Режим вывода:";
        case StrId::OutputModeHid: return "Smart HID (USB и DS5 Bridge по воздуху)";
        case StrId::OutputModeUsbAudio: return "USB Аудио кан. 3-4 VCM (Кабель HD)";
        case StrId::UsbAudioTestBtn: return "Тест 3-4";
        case StrId::UsbAudioStatusHid: return "Режим HID";
        case StrId::UsbAudioStatus4Ch: return "4К VCM Аудио";
        case StrId::UsbAudioStatusFallback: return "Резерв HID";

        case StrId::R1Held: return "ЗАЖАТ";
        case StrId::R1Free: return "Отпущен";
        case StrId::TrailerAttached: return "Прицеплен";
        case StrId::TrailerDetached: return "Отцеплен";

        case StrId::HideToTrayBtn: return "В трей";
        case StrId::TrayMenuRestore: return "Показать окно";
        case StrId::TrayMenuMasterOn: return "Общая отдача: ВКЛ (нажмите, чтобы выкл.)";
        case StrId::TrayMenuMasterOff: return "Общая отдача: ВЫКЛ (нажмите, чтобы вкл.)";
        case StrId::TrayMenuExit: return "Выйти полностью";

        case StrId::AudioSyncDiagOn:
            return "Аудио-синк: АКТИВЕН (Бас %.0f%% | Текстура %.0f%%)";
        case StrId::AudioSyncDiagOff: return "Аудио-синк: Ожидание";
        case StrId::TestBannerFmt: return "ТЕСТ ЭФФЕКТА (%.1fs)  %s";
        case StrId::GearShiftTestHint:
            return "- Удерживайте R1 и жмите R2 (Вверх) или L2 (Вниз) за порог щелчка";
        case StrId::TwoStageTestHint:
            return "- Плавно нажмите L2/R2 0%->100%, чтобы ощутить 2-ю ступень";

        case StrId::ResetDefaultsBtn: return "По умолчанию";
        case StrId::TryBtn: return "Тест";

        case StrId::TabTriggers: return "Курки и педали";
        case StrId::TabShifterEngine: return "КПП и двигатель";
        case StrId::TabRoadCabinAudio: return "Дорога, кабина, звук";
        case StrId::TabLeds: return "LED и сигналы";
        case StrId::TabColorStudio: return "Студия цветов";
        case StrId::TabSetup: return "Настройка ETS2";
        case StrId::TabShortcuts: return "Кнопки";

        case StrId::CardBrakingSafety: return "Торможение и безопасность (L2)";
        case StrId::CardThrottleTraction: return "Газ и сцепление с дорогой (R2)";
        case StrId::CardTwoStage: return "Двухступенчатые педали (L2 / R2)";
        case StrId::CardSequentialShifter: return "Секвентальная КПП + Сцепление (R1 + R2/L2)";
        case StrId::CardEngineStarter: return "Двигатель, стартер и отсечка";
        case StrId::CardRoadChassis: return "Физика дороги и шасси";
        case StrId::CardCabinAux: return "Реле кабины и заправка";
        case StrId::CardAudioOutput: return "Вывод и WASAPI аудио-синхронизация";
        case StrId::CardLedsAlerts: return "Свет. панель, уровень топлива и индикаторы";
        case StrId::CardColorPaletteList: return "Карта цветов DualSense";
        case StrId::CardColorEditor: return "Палитра и код цвета";
        case StrId::CardInstaller: return "Безопасный настройщик плагина и профиля ETS2";

        case StrId::FeatBrake: return "Сопротивление тормоза (L2)";
        case StrId::FeatAbs: return "Пульсация ABS (L2)";
        case StrId::FeatAirPressure: return "Зависимость от давления воздуха (L2)";
        case StrId::FeatBrakeTemp: return "Перегрев тормозов (>= 196C смягчает L2)";
        case StrId::FeatEngineOffBrake: return "Жёсткость без двигателя / при отказе (L2)";
        case StrId::FeatIdleTriggerSleep: return "Сон моторов курков (через 25с простоя)";
        case StrId::FeatParkBrake: return "Ручник: щелчок фиксации и сброс воздуха";
        case StrId::FeatThrottle: return "Прогрессивная педаль газа (R2)";
        case StrId::FeatCruiseControl: return "Круиз-контроль: освобождать курок R2";
        case StrId::FeatTwoStagePedals: return "Двухступенчатые педали (10 зон 0x21)";
        case StrId::LabelTwoStageStiffness: return "Жёсткость 2-й ступени";
        case StrId::LabelTwoStageSplit: return "Точка 2-й ступени";
        case StrId::FeatHillStrain: return "Натяг в гору <= 550 об/мин (R2)";
        case StrId::FeatWheelspin: return "Пробуксовка ведущих колёс (R2)";
        case StrId::FeatClutchShift: return "КПП R1 + R2/L2 и хруст при ошибке";
        case StrId::FeatL1SingleStep: return "R1 + L1: шаг ±1 передача (сохраняет макрос L1)";
        case StrId::FeatControllerMacros: return "L1 + Прав. стик Плавные зеркала и камеры";
        case StrId::LabelShiftUpSteps: return "Передач за нажатие (R2+ / L2-):";
        case StrId::FeatSurface: return "Трава, гравий и шумовая разметка";
        case StrId::FeatRoadBumps: return "Стыки мостов, бордюры и ямы";
        case StrId::FeatTrailer: return "Сцепка и расцепка седла (Kingpin)";
        case StrId::FeatEngineHum: return "Динамическая тяга дизеля и холостой ход";
        case StrId::FeatHighRpm: return "Отсечка высоких оборотов >= 2600 RPM";
        case StrId::FeatStarter: return "Такты стартера и толчок запуска";
        case StrId::FeatCrash: return "Одиночный удар при столкновении";
        case StrId::FeatBlinker: return "Щелчки реле поворотников и аварийки (Л/П)";
        case StrId::FeatRefuel: return "Вибрация заправки и бирюзовый LED";
        case StrId::FeatAudioSync: return "Синхронизация со звуком игры (WASAPI)";
        case StrId::FeatLeds: return "Панель оборотов, сон и 5 LED топлива";
        case StrId::FeatSpeedLimitAlert: return "Двойная вспышка при превышении скорости";
        case StrId::FeatNotificationLeds: return "LED событий и штрафов (пункты, паром, полиция)";
        case StrId::FeatMicWarnings: return "Крит. неисправность / перегрев (LED микроф.)";

        case StrId::RescanBtn: return "Обновить";
        case StrId::DetectedEts2PathFmt: return "Путь к ETS2: %s";
        case StrId::PathNotFound: return "[Не найден - проверьте Steam]";
        case StrId::TargetProfileLabel: return "Целевой профиль:";
        case StrId::ProfileNotFound: return "Профили не найдены (Документы\\Euro Truck Simulator 2)";
        case StrId::Ets2RunningWarning: return "ВНИМАНИЕ: eurotrucks2.exe запущена! Закройте игру перед изменением.";
        case StrId::InstallAndPatchBtn: return "Применить пресет";
        case StrId::SavePrevBackupBtn: return "Сохранить (.prev_bak)";
        case StrId::InstallAllProfilesBtn: return "Применить ко ВСЕМ профилям";
        case StrId::RestorePrevBackupBtn: return "Откат (.prev_bak)";
        case StrId::RestoreBackupBtn: return "Оригинал (.orig_bak)";
        case StrId::StatusPrefixFmt: return "Статус: %s";
        case StrId::InstallerReadyMsg: return "Готово. Выберите профиль для настройки или отката.";

        case StrId::ProfileTypeLocal: return "Локальный";
        case StrId::ProfileTypeSteam: return "Steam-профиль";
        case StrId::InstErrRunning: return "[ОШИБКА] eurotrucks2.exe запущена! Сначала закройте игру.";
        case StrId::InstErrNoPath: return "[ОШИБКА] Путь установки ETS2 не найден или не выбран.";
        case StrId::InstOkDllCopied: return "[OK] scs-telemetry.dll скопирован.\n";
        case StrId::InstWarnNoDll: return "[ПРЕДУПР.] scs-telemetry.dll не найден, настройка только профиля.\n";
        case StrId::InstInfoPluginOnly: return "[ИНФО] Профиль не выбран; установлена только DLL.";
        case StrId::InstOkOrigBakCfg: return "[OK] Создан постоянный оригинал: config.cfg.orig_bak\n";
        case StrId::InstOkBakCfg: return "[OK] Создана копия config.cfg.bak.\n";
        case StrId::InstOkOrigBakCtrl: return "[OK] Создан постоянный оригинал: controls.sii.orig_bak\n";
        case StrId::InstOkBakCtrl: return "[OK] Создана копия controls.sii.bak.\n";
        case StrId::InstOkCfgSequential: return "[OK] config.cfg -> секвентальная КПП и Eco-режим (1.0) включены.\n";
        case StrId::InstOkControlsPatchedPrefix: return "[OK] Двухслойный пресет L1-макросов controls.sii и config.cfg записан (`device joy` сохранён";
        case StrId::InstOkControlsPatchedSuffix: return "; Снимок (.prev_bak) сохранён. Слой L1: X Ручник/Прицеп, O Действ./Мотор, Квадрат Сигнал/Пневмо, Треугольник Моргнуть/Дальний, Крест Повороты/Авар./Круиз, R3 Зум, Options Меню, L1+Прав. стик Зеркала и Камеры).";
        case StrId::InstWarnStickThrottle: return "\n[ПРЕДУПР.] Газ привязан к стику joy.x/y; назначьте R2 в настройках ETS2.";
        case StrId::InstOkControlsCreated: return "[OK] Полный пресет L1-макросов controls.sii и config.cfg создан с нуля.";
        case StrId::InstErrExceptionPrefix: return "[ОШИБКА] Исключение при установке: ";
        case StrId::InstErrNoProfile: return "[ОШИБКА] Не выбран корректный профиль.";
        case StrId::InstOkRestoreCfgOrig: return "[OK] config.cfg.orig_bak -> config.cfg восстановлен.\n";
        case StrId::InstOkRestoreCfgBak: return "[OK] config.cfg.bak -> config.cfg восстановлен.\n";
        case StrId::InstOkRestoreCtrlOrig: return "[OK] controls.sii.orig_bak -> controls.sii восстановлен. Исходные настройки активны!";
        case StrId::InstOkRestoreCtrlBak: return "[OK] controls.sii.bak -> controls.sii восстановлен. Исходные настройки активны!";
        case StrId::InstInfoNoBackup: return "[ИНФО] В выбранном профиле нет резервной копии .orig_bak.";
        case StrId::InstErrRestoreFailedPrefix: return "[ОШИБКА] Не удалось восстановить копию: ";
        case StrId::InstOkInstalledAllFmt: return "[OK] Настройка DualSense и резервные копии применены к %d профилю(ям).";
        case StrId::InstOkSavePrevCfg: return "[OK] Снимок config.cfg сохранён в config.cfg.prev_bak.\n";
        case StrId::InstOkSavePrevCtrl: return "[OK] Снимок controls.sii сохранён в controls.sii.prev_bak.\n";
        case StrId::InstOkSavePrevDone: return "[OK] Текущие настройки сохранены в .prev_bak! Можно откатиться в любой момент.";
        case StrId::InstInfoNoFilesToSave: return "[ИНФО] В профиле нет config.cfg или controls.sii для снимка.";
        case StrId::InstOkRestorePrevCfg: return "[OK] config.cfg.prev_bak -> config.cfg восстановлен.\n";
        case StrId::InstOkRestorePrevCtrl: return "[OK] controls.sii.prev_bak -> controls.sii восстановлен. Прежние настройки активны!";
        case StrId::InstInfoNoPrevBackup: return "[ИНФО] Снимок .prev_bak не найден. Нажмите сначала 'Сохранить'.";

        case StrId::TipLanguage: return "Переключает язык интерфейса и подсказок (EN, TR, DE, FR, ES, RU, ZH).";
        case StrId::TipMasterEnable: return "Главный рубильник. Мгновенно включает или отключает все курки, вибрацию и КПП.";
        case StrId::TipOutputMode: return "Куда отправляется вибрация:\n- USB Аудио кан. 3-4 VCM: 4-канальная HD-отдача по USB-C (по воздуху переходит в HID).\n- Smart HID: USB и беспроводной адаптер Pico 2 DS5 Bridge.";
        case StrId::TipUsbAudioTest: return "Подаёт 2-секундную тестовую волну только на каналы 3-4 VCM (динамик молчит).";
        case StrId::TipHideToTrayBtn: return "Сворачивает окно в системный трей Windows, оставляя виброотдачу активной.";
        case StrId::TipResetDefaults: return "Сбрасывает все переключатели и ползунки к рекомендуемым значениям.";
        case StrId::TipFeatBrake: return "Сопротивление тормозного курка L2 зависит от скорости и усилия нажатия.";
        case StrId::TipFeatAbs: return "Пульсация L2 на 15 Гц при блокировке колёс (>72% тормоза) выше 15 км/ч.";
        case StrId::TipFeatAirPressure: return "Масштабирует жёсткость L2 по давлению воздуха в ресиверах тягача.";
        case StrId::TipFeatBrakeTemp: return "Имитирует перегрев тормозов (>= 196C дольше 2.5с), не отключая ABS.";
        case StrId::TipFeatEngineOffBrake: return "Тугой курок L2 без усилителя, когда зажигание включено, а двигатель заглушен.";
        case StrId::TipFeatIdleTriggerSleep: return "Снимает нагрузку с моторов L2/R2 через 25с стоянки; просыпается мгновенно при касании.";
        case StrId::TipFeatParkBrake: return "Механический удар фиксатора ручника, шипение воздуха при снятии и дрожь R2 под газом.";
        case StrId::TipFeatThrottle: return "Плавное нарастающее сопротивление газа R2 по скорости, оборотам и нагрузке.";
        case StrId::TipFeatCruiseControl: return "Полностью освобождает курок R2 на круиз-контроле; при обгоне усилие плавно возвращается.";
        case StrId::TipFeatTwoStagePedals: return "Режим Sony 10 зон (0x21) для L2/R2: мягкий первый ход и упругая вторая ступень без щелчков.";
        case StrId::TipSliderTwoStage: return "Регулирует жёсткость второй ступени после точки разделения.";
        case StrId::TipSliderTwoStageSplit: return "Процент нажатия (20%–90%), где курок переходит ко второй ступени.";
        case StrId::TipFeatHillStrain: return "Вибрация R2 на 15 Гц, когда дизель захлёбывается в подъём при <= 550 об/мин.";
        case StrId::TipFeatWheelspin: return "Вибрация R2 на 55 Гц при потере сцепления и пробуксовке колёс.";
        case StrId::TipFeatClutchShift: return "R1 — сцепление: R2 (Вверх) и L2 (Вниз) переключают передачи с толчком трансмиссии.";
        case StrId::TipFeatL1SingleStep: return "При шаге 2/3 удержание R1 + L1 даёт переключение на ±1 передачу, не ломая макрос L1.";
        case StrId::TipFeatControllerMacros: return "В пути: L1 + Прав. стик Вправо (плавный поворот к правому зеркалу) или Влево (плавный поворот головы назад; плавный возврат при отпускании; R3 всегда приближает), Вверх/Вниз (камера). В меню X/O работают нативно в ETS2.";
        case StrId::TipShiftUpSteps: return "Сколько передач переключать за одно нажатие R1+R2 / R1+L2 (1, 2 или 3).";
        case StrId::TipFeatHighRpm: return "Пульсация отсечки на >= 2600 об/мин под газом.";
        case StrId::TipFeatEngineHum: return "3-режимная физика дизеля: такты холостого хода, ровный трассовый ход и глубокий басовый тяг.";
        case StrId::TipFeatStarter: return "Удары сжатия при прокрутке стартера и толчок запуска дизеля.";
        case StrId::TipFeatSurface: return "Зависимая от скорости текстура на траве, гравии, грунте и шумовых полосах.";
        case StrId::TipFeatRoadBumps: return "Отсеивает ровный фон и передаёт реальные стыки мостов, бордюры и ямы.";
        case StrId::TipFeatTrailer: return "Двойной металлический щелчок замка седла при сцепке и расцепке прицепа.";
        case StrId::TipFeatCrash: return "Одиночный плотный удар при столкновении или резком замедлении.";
        case StrId::TipFeatBlinker: return "Направленные щелчки реле левого/правого поворотника и ровный пульс аварийки.";
        case StrId::TipFeatRefuel: return "Перелив топлива, рост резонанса бака и бирюзовый пульс на АЗС.";
        case StrId::TipFeatAudioSync: return "Захватывает по WASAPI только звук ETS2/ATS (игнорирует музыку/Discord) для усиления басов.";
        case StrId::TipFeatLeds: return "Панель света по оборотам, ночное дыхание на отдыхе и уровень топлива на 5 индикаторах.";
        case StrId::TipFeatSpeedLimitAlert: return "Двойная вспышка (по умолчанию #FF00BE) при превышении лимита скорости (+2 км/ч).";
        case StrId::TipFeatNotificationLeds: return "Отдельные цвета для оплаты дорог, парома/поезда, доставки и красно-синяя мигалка при штрафах.";
        case StrId::TipFeatMicWarnings: return "Включает или мигает оранжевым LED микрофона при критических поломках и перегреве.";
        case StrId::TipRescan: return "Повторно ищет ETS2 в библиотеках Steam и обновляет локальные/Steam профили.";
        case StrId::TipTargetProfile: return "Выберите профиль ETS2 для настройки или восстановления.";
        case StrId::TipInstallSelected: return "Сохраняет снимок (.prev_bak) и оригинал (.orig_bak), ставит scs-telemetry.dll и применяет L1-макросы.";
        case StrId::TipSavePrevBackup: return "Мгновенно сохраняет текущие config.cfg и controls.sii в .prev_bak для быстрого отката.";
        case StrId::TipInstallAll: return "Применяет пресет DualSense (с .prev_bak и .orig_bak) ко ВСЕМ найденным профилям ETS2.";
        case StrId::TipRestorePrevBackup: return "Возвращает config.cfg и controls.sii к последнему сохранённому снимку .prev_bak.";
        case StrId::TipRestoreBackup: return "Восстанавливает нетронутый оригинал .orig_bak в выбранном профиле.";

        case StrId::TelGear: return "ПЕРЕДАЧА";
        case StrId::TelSpeed: return "СКОРОСТЬ";
        case StrId::TelSpeedUnit: return "км/ч";
        case StrId::TelRpm: return "МОТОР";
        case StrId::TelAir: return "ВОЗДУХ";
        case StrId::TelFuel: return "ТОПЛИВО";
        case StrId::TelBrakeTemp: return "ТОРМОЗА";
        case StrId::TelCruise: return "КРУИЗ";
        case StrId::TelSurface: return "ГРУНТ";
        case StrId::TelTrailer: return "ПРИЦЕП";
        case StrId::TelClutch: return "СЦЕПЛ.";
        case StrId::AudioBassLabel: return "Глубокий бас (LFE)";
        case StrId::AudioTextureLabel: return "Текстура дороги/кабины";
        case StrId::ActuatorLeftLabel: return "Лев. привод (Низкие част.)";
        case StrId::ActuatorRightLabel: return "Прав. привод (Текстура)";
        case StrId::CardLedPreview: return "Живая LED-телеметрия геймпада";
        case StrId::LedBandLegendTitle: return "Зоны оборотов Lightbar";
        case StrId::CardDrivetrainLive: return "Состояние КПП и мотора";
        case StrId::CardSetupLog: return "Журнал установки и копий";
        case StrId::FooterNote: return "Настройки и логи автоматически сохраняются рядом с EXE.";

        case StrId::OpenColorStudioBtn: return "Настроить все цвета LED ->";
        case StrId::ColorSectionDriveRpm: return "ЕЗДА И ЗОНЫ ОБОРОТОВ";
        case StrId::ColorSectionEventsAlerts: return "СОБЫТИЯ И СИГНАЛЫ";
        case StrId::ResetAllColorsBtn: return "Сбросить все цвета";
        case StrId::ResetSingleColorBtn: return "Сброс";
        case StrId::DefaultLabel: return "Стандарт";
        case StrId::CurrentLabel: return "Активно";
        case StrId::ApplyColorCodeBtn: return "Прим.";
        case StrId::HexCodeLabel: return "HEX-код (#RRGGBB)";
        case StrId::RgbCodeLabel: return "RGB (0-255)";

        case StrId::LedRoleRpmLow: return "0 - 1000 об/мин (Холостой ход)";
        case StrId::LedRoleRpmMid: return "1000 - 2000 об/мин (Трасса)";
        case StrId::LedRoleRpmHigh: return "2000 - 2600 об/мин (Тяга)";
        case StrId::LedRoleRpmRedline: return "2600+ об/мин (Отсечка)";
        case StrId::LedRoleBlinker: return "Поворотники и аварийка";
        case StrId::LedRoleSpeedLimit: return "Превышение скорости (2x)";
        case StrId::LedRoleFinePrimary: return "Штраф Мигалка 1 (Синий)";
        case StrId::LedRoleFineSecondary: return "Штраф Мигалка 2 (Красный)";
        case StrId::LedRoleSleep: return "Сон / Отдых (Дыхание)";
        case StrId::LedRoleRefuel: return "Заправка (АЗС пульс)";
        case StrId::LedRoleTollgate: return "Оплата платной дороги";
        case StrId::LedRoleFerryTrain: return "Паром / Поезд";
        case StrId::LedRoleJobDelivered: return "Груз доставлен";
        case StrId::LedRoleJobCancelled: return "Заказ отменён";

        case StrId::ShortcutsLayerNormal: return "Обычный (Слой 1)";
        case StrId::ShortcutsLayerL1: return "Удерж. L1 (Слой 2)";
        case StrId::ShortcutsLayerR1: return "Удерж. R1 (КПП)";
        case StrId::ShortcutsLayerMenu: return "Кнопки Меню";
        case StrId::ShortcutsDiagramHint: return "ETS2 не показывает значки DualSense (пишет Кнопка 1/2). Переключите слой выше или наведите на метку.";
        case StrId::ShortcutsL1DetailBar: return "L1 + Прав. стик:   Вправо = Правое зеркало   |   Влево = Влево/Назад   |   Вверх/Вниз = Камера 1-8   |   R3 = Зум всегда";
        case StrId::ShortcutsR1DetailBar: return "Удерживайте R1 (сцепление):   R2 = Передача + (1/2/3)   |   L2 = Передача - (стоп N)   |   R1 + L1 = Одиночный шаг (+/-1)";
        case StrId::ShortcutsMenuDetailBar: return "В меню ETS2 (без L1/R1):   Л. стик = Курсор   |   X = Выбрать (один клик)   |   O = Назад   |   Options = Меню паузы";

        case StrId::KeyLeftStick: return "Л. стик";
        case StrId::KeyRightStick: return "П. стик";
        case StrId::KeyTouchpad: return "Тачпад";

        case StrId::ActBrakeShort: return "Тормоз";
        case StrId::ActThrottleShort: return "Газ";
        case StrId::ActHoldL1Layer: return "Слой 2 (Удерживать)";
        case StrId::ActHoldR1Clutch: return "Удерж.: Сцепление/КПП";
        case StrId::ActModifierActive: return "АКТИВНО (Зажато)";
        case StrId::ActSteering: return "Руль";
        case StrId::ActFreeLookShort: return "Свободный обзор";
        case StrId::ActL1MirrorsCam: return "Л/П Зеркала · В/Н Кам";
        case StrId::ActShiftUpShort: return "Передача + (1 / 2 / 3)";
        case StrId::ActShiftDownShort: return "Передача - (стоп N)";
        case StrId::ActSingleStepShort: return "+ L1: Шаг (+/-1)";
        case StrId::ActMenuSelectShort: return "Меню: Выбрать";
        case StrId::ActMenuBackShort: return "Меню: Назад / Отмена";
        case StrId::ActMenuCursor: return "Меню: Курсор";

        case StrId::ActParkingBrake: return "Стояночный тормоз (Space)";
        case StrId::ActAttachTrailer: return "Сцепить / Расцепить прицеп (T)";
        case StrId::ActActivate: return "Действие / Enter";
        case StrId::ActEngineStartStop: return "Запуск / Стоп двигателя (E)";
        case StrId::ActHorn: return "Сигнал (H)";
        case StrId::ActAirHorn: return "Пневмосигнал (N)";
        case StrId::ActLightHorn: return "Моргнуть дальним (J)";
        case StrId::ActHighBeams: return "Дальний свет (K)";
        case StrId::ActLeftBlinker: return "Левый поворотник";
        case StrId::ActCruiseDec: return "Круиз-контроль -";
        case StrId::ActRightBlinker: return "Правый поворотник";
        case StrId::ActCruiseInc: return "Круиз-контроль +";
        case StrId::ActHazardLights: return "Аварийка (F)";
        case StrId::ActCruiseToggle: return "Круиз Вкл/Выкл (C)";
        case StrId::ActLightModes: return "Режимы фар (L)";
        case StrId::ActBeacons: return "Проблесковые маячки (O)";
        case StrId::ActWipers: return "Дворники (P)";
        case StrId::ActCruiseResume: return "Возобновить круиз";
        case StrId::ActCamZoomShort: return "Зум камеры";
        case StrId::ActCamZoomL1Note: return "Зум камеры (Всегда активен)";
        case StrId::ActPauseMenu: return "Меню паузы (Esc)";
        case StrId::ActAdvisorPause: return "Навигатор / Пауза (F1)";
        case StrId::ActWorldMap: return "Карта мира (M)";
        case StrId::ActDashboardInfo: return "Бортовой компьютер (I)";
        case StrId::ActRouteAdvisor: return "Route Advisor / HUD (F3)";
        case StrId::ActScreenshot: return "Скриншот (F10)";
        case StrId::Count: return "";
    }
    return nullptr;
}

} // namespace detail
