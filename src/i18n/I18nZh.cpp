#include "i18n/I18nLocales.h"

namespace detail {

const char* TrZh(StrId id) {
    switch (id) {
        case StrId::WindowTitle: return "ETS2 DualSense Extender";
        case StrId::TelemetryActive: return "ETS2 已连接";
        case StrId::TelemetryWaiting: return "等待 ETS2";
        case StrId::ControllerConnected: return "DualSense 就绪";
        case StrId::ControllerDisconnected: return "手柄未连接";
        case StrId::MasterOn: return "震动已开启";
        case StrId::MasterOff: return "已暂停";
        case StrId::OutputModeLabel: return "输出模式:";
        case StrId::OutputModeHid: return "智能 HID (USB 与 DS5 Bridge 无线)";
        case StrId::OutputModeUsbAudio: return "USB 音频 3-4 声道 VCM (有线 HD)";
        case StrId::UsbAudioTestBtn: return "测试 3-4";
        case StrId::UsbAudioStatusHid: return "HID 模式";
        case StrId::UsbAudioStatus4Ch: return "4声道 VCM";
        case StrId::UsbAudioStatusFallback: return "HID 回退";

        case StrId::R1Held: return "已按住";
        case StrId::R1Free: return "松开";
        case StrId::TrailerAttached: return "已挂车";
        case StrId::TrailerDetached: return "未挂车";

        case StrId::HideToTrayBtn: return "最小化";
        case StrId::TrayMenuRestore: return "显示 / 恢复窗口";
        case StrId::TrayMenuMasterOn: return "全局震动: 开启 (点击关闭)";
        case StrId::TrayMenuMasterOff: return "全局震动: 关闭 (点击开启)";
        case StrId::TrayMenuExit: return "完全退出";

        case StrId::AudioSyncDiagOn:
            return "音频同步: 运行中 (低频 %.0f%% | 纹理 %.0f%%)";
        case StrId::AudioSyncDiagOff: return "音频同步: 待机";
        case StrId::TestBannerFmt: return "预览测试中 (%.1fs)  %s";
        case StrId::GearShiftTestHint:
            return "- 按住 R1，扣动 R2 (升挡) 或 L2 (降挡) 越过阻力点";
        case StrId::TwoStageTestHint:
            return "- 缓慢将 L2/R2 从 0% 按到 100%，感受两段式分段点";

        case StrId::ResetDefaultsBtn: return "恢复默认";
        case StrId::TryBtn: return "试一试";

        case StrId::TabTriggers: return "扳机与踏板";
        case StrId::TabShifterEngine: return "换挡与引擎";
        case StrId::TabRoadCabinAudio: return "路感、驾驶室与音频";
        case StrId::TabLeds: return "灯效与警报";
        case StrId::TabColorStudio: return "灯色工作室";
        case StrId::TabSetup: return "ETS2 安装设置";
        case StrId::TabShortcuts: return "快捷键列表";

        case StrId::CardBrakingSafety: return "刹车系统与安全反馈 (L2)";
        case StrId::CardThrottleTraction: return "油门与牵引力物理 (R2)";
        case StrId::CardTwoStage: return "原生两段式渐进踏板 (L2 / R2)";
        case StrId::CardSequentialShifter: return "序列式离合换挡 (R1 + R2 / L2)";
        case StrId::CardEngineStarter: return "发动机、起动机与断油限制";
        case StrId::CardRoadChassis: return "路面纹理与底盘物理";
        case StrId::CardCabinAux: return "驾驶室继电器与加油反馈";
        case StrId::CardAudioOutput: return "输出通道与 WASAPI 音频同步";
        case StrId::CardLedsAlerts: return "灯条转速、油量指示与警告灯";
        case StrId::CardColorPaletteList: return "DualSense 灯条色彩映射表";
        case StrId::CardColorEditor: return "取色器与颜色代码";
        case StrId::CardInstaller: return "安全 ETS2 插件与档案配置器";

        case StrId::FeatBrake: return "刹车阻力 (L2)";
        case StrId::FeatAbs: return "ABS 防抱死脉冲 (L2)";
        case StrId::FeatAirPressure: return "气压随动刹车阻尼 (L2)";
        case StrId::FeatBrakeTemp: return "刹车过热热衰减 (>= 196C 软化 L2)";
        case StrId::FeatEngineOffBrake: return "熄火/故障无助力硬踏板 (L2)";
        case StrId::FeatIdleTriggerSleep: return "怠速自动休眠 (静止 25 秒放松 L2/R2)";
        case StrId::FeatParkBrake: return "手刹锁止与放气声效震动";
        case StrId::FeatThrottle: return "渐进式油门脚感 (R2)";
        case StrId::FeatCruiseControl: return "定速巡航时释放 R2 扳机阻力";
        case StrId::FeatTwoStagePedals: return "启用两段式踏板 (10区 0x21)";
        case StrId::LabelTwoStageStiffness: return "第二段阻尼硬度";
        case StrId::LabelTwoStageSplit: return "第二段分段点";
        case StrId::FeatHillStrain: return "爬坡低转拖挡 <= 550 RPM (R2)";
        case StrId::FeatWheelspin: return "驱动轮打滑警告 (R2)";
        case StrId::FeatClutchShift: return "R1 + R2/L2 离合换挡与误挡打齿";
        case StrId::FeatL1SingleStep: return "按住 R1+L1 强制单挡 ±1 (保留 L1 宏)";
        case StrId::FeatControllerMacros: return "L1 + 右摇杆流畅后视镜与视角切换";
        case StrId::LabelShiftUpSteps: return "每次换挡数 (R2+ / L2-):";
        case StrId::FeatSurface: return "草地、砂石与震动标线纹理";
        case StrId::FeatRoadBumps: return "桥接缝、路缘与颠簸冲击";
        case StrId::FeatTrailer: return "挂车连接与分离第五轮锁止感";
        case StrId::FeatEngineHum: return "动态柴油机扭矩与怠速脉动";
        case StrId::FeatHighRpm: return "高转速断油抖动 >= 2600 RPM";
        case StrId::FeatStarter: return "点火压缩顿挫与着车冲击";
        case StrId::FeatCrash: return "碰撞单次重击反馈";
        case StrId::FeatBlinker: return "转向灯与双闪左右继电器咔嗒感";
        case StrId::FeatRefuel: return "加油液流震动与水绿色灯效";
        case StrId::FeatAudioSync: return "实时游戏音频震动同步 (WASAPI)";
        case StrId::FeatLeds: return "转速灯条、休息呼吸与 5 颗油量灯";
        case StrId::FeatSpeedLimitAlert: return "超速灯条双闪提醒";
        case StrId::FeatNotificationLeds: return "事件与罚单灯效 (收费站/渡轮/交警)";
        case StrId::FeatMicWarnings: return "严重发动机/高温警告 (麦克风灯)";

        case StrId::RescanBtn: return "重新扫描";
        case StrId::DetectedEts2PathFmt: return "检测到 ETS2 路径: %s";
        case StrId::PathNotFound: return "[未找到 - 请检查 Steam 库]";
        case StrId::TargetProfileLabel: return "目标存档:";
        case StrId::ProfileNotFound: return "未找到存档 (文档\\Euro Truck Simulator 2)";
        case StrId::Ets2RunningWarning: return "警告: eurotrucks2.exe 正在运行！修改前请先关闭 ETS2。";
        case StrId::InstallAndPatchBtn: return "应用 DualSense 预设";
        case StrId::SavePrevBackupBtn: return "保存当前 (.prev_bak)";
        case StrId::InstallAllProfilesBtn: return "应用到全部存档 (含备份)";
        case StrId::RestorePrevBackupBtn: return "恢复上次 (.prev_bak)";
        case StrId::RestoreBackupBtn: return "恢复初始 (.orig_bak)";
        case StrId::StatusPrefixFmt: return "状态: %s";
        case StrId::InstallerReadyMsg: return "就绪。请选择需要配置或恢复的存档。";

        case StrId::ProfileTypeLocal: return "本地存档";
        case StrId::ProfileTypeSteam: return "Steam 云存档";
        case StrId::InstErrRunning: return "[错误] eurotrucks2.exe 正在运行！请先关闭游戏。";
        case StrId::InstErrNoPath: return "[错误] 未找到或未选择 ETS2 安装目录。";
        case StrId::InstOkDllCopied: return "[成功] 已复制 scs-telemetry.dll。\n";
        case StrId::InstWarnNoDll: return "[警告] 未找到 scs-telemetry.dll，仅配置存档。\n";
        case StrId::InstInfoPluginOnly: return "[提示] 未选择存档；仅安装了插件 DLL。";
        case StrId::InstOkOrigBakCfg: return "[成功] 已创建永久原始备份: config.cfg.orig_bak\n";
        case StrId::InstOkBakCfg: return "[成功] 已创建 config.cfg.bak 备份。\n";
        case StrId::InstOkOrigBakCtrl: return "[成功] 已创建永久原始备份: controls.sii.orig_bak\n";
        case StrId::InstOkBakCtrl: return "[成功] 已创建 controls.sii.bak 备份。\n";
        case StrId::InstOkCfgSequential: return "[成功] config.cfg -> 已设置序列换挡与经济模式 (1.0)。\n";
        case StrId::InstOkControlsPatchedPrefix: return "[成功] 已写入 DualSense 双层 L1 宏控制 controls.sii 与 config.cfg (`device joy` 已保留";
        case StrId::InstOkControlsPatchedSuffix: return "; 已保存快照 (.prev_bak)。L1 键层: X 手刹/挂车, O 确认/点火, 方框 喇叭/气笛, 三角 闪灯/远光, 十字键 转向/双闪/定速, R3 缩放, Options 菜单, L1+右摇杆 右镜与视角切换)。";
        case StrId::InstWarnStickThrottle: return "\n[警告] 油门仍绑定在摇杆 joy.x/y；请在游戏内选择 R2 作为油门轴。";
        case StrId::InstOkControlsCreated: return "[成功] 已新建完整的 DualSense L1 宏控制 controls.sii 与 config.cfg。";
        case StrId::InstErrExceptionPrefix: return "[错误] 安装过程发生异常: ";
        case StrId::InstErrNoProfile: return "[错误] 未选择有效存档。";
        case StrId::InstOkRestoreCfgOrig: return "[成功] 已还原 config.cfg.orig_bak -> config.cfg。\n";
        case StrId::InstOkRestoreCfgBak: return "[成功] 已还原 config.cfg.bak -> config.cfg。\n";
        case StrId::InstOkRestoreCtrlOrig: return "[成功] 已还原 controls.sii.orig_bak -> controls.sii。初始设置已恢复！";
        case StrId::InstOkRestoreCtrlBak: return "[成功] 已还原 controls.sii.bak -> controls.sii。初始设置已恢复！";
        case StrId::InstInfoNoBackup: return "[提示] 该存档中未找到 .orig_bak 原始备份。";
        case StrId::InstErrRestoreFailedPrefix: return "[错误] 备份还原失败: ";
        case StrId::InstOkInstalledAllFmt: return "[成功] 已向 %d 个存档写入 DualSense 预设并完成备份。";
        case StrId::InstOkSavePrevCfg: return "[成功] config.cfg 快照已保存至 config.cfg.prev_bak。\n";
        case StrId::InstOkSavePrevCtrl: return "[成功] controls.sii 快照已保存至 controls.sii.prev_bak。\n";
        case StrId::InstOkSavePrevDone: return "[成功] 当前设置已保存至 .prev_bak！随时可一键还原。";
        case StrId::InstInfoNoFilesToSave: return "[提示] 存档中未找到可保存的 config.cfg 或 controls.sii。";
        case StrId::InstOkRestorePrevCfg: return "[成功] 已还原 config.cfg.prev_bak -> config.cfg。\n";
        case StrId::InstOkRestorePrevCtrl: return "[成功] 已还原 controls.sii.prev_bak -> controls.sii。已回到之前的设置！";
        case StrId::InstInfoNoPrevBackup: return "[提示] 未找到 .prev_bak 快照。请先点击保存或应用预设。";

        case StrId::TipLanguage: return "在英语、土耳其语、德语、法语、西班牙语、俄语和简体中文间切换界面与提示。";
        case StrId::TipMasterEnable: return "总开关。立即启用或关闭所有 DualSense 自适应扳机、震动与换挡注入。";
        case StrId::TipOutputMode: return "选择车身震动发送方式:\n- USB 音频 3-4 声道 VCM: 有线 USB-C 下输出 4 声道 HD 震动 (无线自动回退 HID)。\n- 智能 HID: 兼容有线及 Pico 2 DS5 Bridge 无线。";
        case StrId::TipUsbAudioTest: return "仅向 USB 音频 3-4 声道发送 2 秒测试波 (扬声器保持静音) 以验证 VCM。";
        case StrId::TipHideToTrayBtn: return "将窗口隐藏到系统托盘并在后台保持震动。点关闭 (X) 会彻底退出并归零效果。";
        case StrId::TipResetDefaults: return "将所有功能开关和力度滑块恢复为推荐默认值。";
        case StrId::TipFeatBrake: return "行驶中根据车速与制动压力在 L2 上施加刹车阻力。";
        case StrId::TipFeatAbs: return "车速 >15 km/h 且重刹 (>72%) 抱死时以 15 Hz 脉冲震动 L2。";
        case StrId::TipFeatAirPressure: return "L2 刹车阻力随卡车储气筒气压自动变化 (气压低时变软)。";
        case StrId::TipFeatBrakeTemp: return "仅在持续过热 (>= 196C 超过 2.5 秒) 时模拟刹车热衰减，不切断 ABS。";
        case StrId::TipFeatEngineOffBrake: return "通电但未发动时在 L2 提供无真空助力的硬刹车踏板感。";
        case StrId::TipFeatIdleTriggerSleep: return "车辆静止且 25 秒未操作时放松 L2/R2 电机，一碰立即恢复。";
        case StrId::TipFeatParkBrake: return "拉手刹产生棘轮卡扣顿挫，松开产生放气感，未松手刹踩油门触发 R2 抖动。";
        case StrId::TipFeatThrottle: return "随车速、转速与负载递增的 R2 渐进式油门踏板阻力。";
        case StrId::TipFeatCruiseControl: return "ETS2 定速巡航激活时完全释放 R2 阻力；踩油门超车时平滑恢复。";
        case StrId::TipFeatTwoStagePedals: return "开启索尼原生 10 区回馈模式 (0x21): 前段轻柔，越过分段点后变硬且无杂音。";
        case StrId::TipSliderTwoStage: return "调整越过分段点后的第二段踏板硬度。";
        case StrId::TipSliderTwoStageSplit: return "设置从第一段过渡到第二段的扳机行程百分比 (20%-90%)。";
        case StrId::TipFeatHillStrain: return "爬坡负载下转速 <= 550 RPM 拖挡时以 15 Hz 震动 R2。";
        case StrId::TipFeatWheelspin: return "驱动轮空转打滑时以 55 Hz 震动 R2 提醒。";
        case StrId::TipFeatClutchShift: return "按住 R1 作为离合: R2 (升挡) 和 L2 (降挡) 提供机械破壁手感和顿挫。";
        case StrId::TipFeatL1SingleStep: return "当挡位步进为 2 或 3 时，按住 R1+L1 可临时单步 ±1 换挡且不破坏 L1 宏。";
        case StrId::TipFeatControllerMacros: return "驾驶时: 按住 L1+右摇杆右推 (流畅转头看右后视镜) 或左推 (流畅转头向左后看，松开平滑回正，R3 随时可缩放)，上下轻推切换相机 1-8。菜单 X/O 由 ETS2 原生单击处理。";
        case StrId::TipShiftUpSteps: return "每次按 R1+R2 / R1+L2 切换的挡位数 (1、2 或 3 挡，45ms 触发)。";
        case StrId::TipFeatHighRpm: return "踩油门达到 >= 2600 RPM 时触发断油抖动与 R2 脉冲。";
        case StrId::TipFeatEngineHum: return "三段式柴油机物理: 怠速气缸脉冲、高速平顺巡航与重载低频扭矩。";
        case StrId::TipFeatStarter: return "打火时的起动机压缩顿挫以及着车瞬间的车身震动。";
        case StrId::TipFeatSurface: return "行驶在草地、砂石、泥路和减速带时随速度变化的路面纹理。";
        case StrId::TipFeatRoadBumps: return "过滤平路噪点，精准还原桥接缝、路肩与坑洼冲击。";
        case StrId::TipFeatTrailer: return "挂/甩车时模拟第五轮锁销的两段式金属咔嗒落锁感。";
        case StrId::TipFeatCrash: return "检测到车损激增或剧烈减速时发出单次重撞震动。";
        case StrId::TipFeatBlinker: return "转向灯在左/右马达定向闪烁咔嗒，双闪为两侧均衡脉冲。";
        case StrId::TipFeatRefuel: return "加油时模拟燃油流动、油箱共鸣升高以及水绿色灯条效果。";
        case StrId::TipFeatAudioSync: return "通过 WASAPI 仅捕获 ETS2/ATS 游戏音频 (忽略音乐/语音) 增强低频体感。";
        case StrId::TipFeatLeds: return "按转速显示灯条颜色，休息时柔光呼吸，5 颗白灯指示剩余油量。";
        case StrId::TipFeatSpeedLimitAlert: return "超过限速 (+2 km/h) 时灯条闪烁两次醒目提醒 (默认电光品红 #FF00BE)。";
        case StrId::TipFeatNotificationLeds: return "收费站、渡轮/火车、交付完成与取消各有独立灯色，所有交通违章均闪烁红蓝警灯。";
        case StrId::TipFeatMicWarnings: return "发生严重车损、缺气或水温过高时点亮/闪烁橙色麦克风指示灯。";
        case StrId::TipRescan: return "重新扫描 Steam 库中的 ETS2 目录并刷新本地与云存档。";
        case StrId::TipTargetProfile: return "选择要写入控制预设或恢复备份的 ETS2 存档。";
        case StrId::TipInstallSelected: return "先保存当前快照 (.prev_bak) 与原始备份 (.orig_bak)，安装插件并应用 L1 双层按键布局。";
        case StrId::TipSavePrevBackup: return "立即把当前的 config.cfg 和 controls.sii 备份到 .prev_bak，不满意可随时改回。";
        case StrId::TipInstallAll: return "一键向所有检测到的 ETS2 存档写入完整 DualSense L1 宏设置与安全备份。";
        case StrId::TipRestorePrevBackup: return "把 config.cfg 和 controls.sii 还原到上次保存的 .prev_bak 快照。";
        case StrId::TipRestoreBackup: return "恢复所选存档中未被修改过的初始 .orig_bak 原始文件。";

        case StrId::TelGear: return "挡位";
        case StrId::TelSpeed: return "车速";
        case StrId::TelSpeedUnit: return "km/h";
        case StrId::TelRpm: return "引擎";
        case StrId::TelAir: return "气压";
        case StrId::TelFuel: return "油量";
        case StrId::TelBrakeTemp: return "刹车";
        case StrId::TelCruise: return "巡航";
        case StrId::TelSurface: return "路面";
        case StrId::TelTrailer: return "挂车";
        case StrId::TelClutch: return "离合";
        case StrId::AudioBassLabel: return "深沉低音 (LFE)";
        case StrId::AudioTextureLabel: return "路面与驾驶室纹理";
        case StrId::ActuatorLeftLabel: return "左马达 (低频重击)";
        case StrId::ActuatorRightLabel: return "右马达 (路感纹理)";
        case StrId::CardLedPreview: return "手柄 LED 实时遥测";
        case StrId::LedBandLegendTitle: return "转速灯条区间";
        case StrId::CardDrivetrainLive: return "实时换挡与引擎状态";
        case StrId::CardSetupLog: return "部署日志与备份安全";
        case StrId::FooterNote: return "设置与运行日志会自动保存在程序同目录下。";

        case StrId::OpenColorStudioBtn: return "自定义全部 LED 颜色 ->";
        case StrId::ColorSectionDriveRpm: return "驾驶与转速区间";
        case StrId::ColorSectionEventsAlerts: return "事件与通知灯效";
        case StrId::ResetAllColorsBtn: return "全部重置为默认";
        case StrId::ResetSingleColorBtn: return "默认";
        case StrId::DefaultLabel: return "默认";
        case StrId::CurrentLabel: return "当前";
        case StrId::ApplyColorCodeBtn: return "应用";
        case StrId::HexCodeLabel: return "HEX 代码 (#RRGGBB)";
        case StrId::RgbCodeLabel: return "RGB (0-255)";

        case StrId::LedRoleRpmLow: return "0 - 1000 RPM (怠速 / 低转)";
        case StrId::LedRoleRpmMid: return "1000 - 2000 RPM (巡航区间)";
        case StrId::LedRoleRpmHigh: return "2000 - 2600 RPM (高扭矩)";
        case StrId::LedRoleRpmRedline: return "2600+ RPM (断油红线)";
        case StrId::LedRoleBlinker: return "转向灯与双闪";
        case StrId::LedRoleSpeedLimit: return "超速提醒 (双闪)";
        case StrId::LedRoleFinePrimary: return "违章警灯 1 (蓝)";
        case StrId::LedRoleFineSecondary: return "违章警灯 2 (红)";
        case StrId::LedRoleSleep: return "休息 / 睡眠 (柔和呼吸)";
        case StrId::LedRoleRefuel: return "加油中 (加油站脉冲)";
        case StrId::LedRoleTollgate: return "通过收费站";
        case StrId::LedRoleFerryTrain: return "渡轮 / 火车过渡";
        case StrId::LedRoleJobDelivered: return "货运任务完成";
        case StrId::LedRoleJobCancelled: return "任务已取消警报";

        case StrId::ShortcutsLayerNormal: return "常规 (第1层)";
        case StrId::ShortcutsLayerL1: return "按住 L1 (第2层)";
        case StrId::ShortcutsLayerR1: return "按住 R1 (换挡)";
        case StrId::ShortcutsLayerMenu: return "菜单按键";
        case StrId::ShortcutsDiagramHint: return "ETS2 无法识别 DualSense 图标 (仅显示按钮 1/2)。在上方切换层级或悬停标签查看按键。";
        case StrId::ShortcutsL1DetailBar: return "L1 + 右摇杆:   右推 = 平滑看右镜   |   左推 = 平滑向左/后看   |   上/下 = 切换视角 1-8   |   R3 = 缩放始终有效";
        case StrId::ShortcutsR1DetailBar: return "按住 R1 离合切断油门刹车:   R2 = 升挡 (1/2/3)   |   L2 = 降挡 (N挡停止)   |   R1 + L1 = 单步换挡 (+/-1)";
        case StrId::ShortcutsMenuDetailBar: return "在 ETS2 菜单中 (无需按 L1/R1):   左摇杆 = 移动光标   |   X = 确认 / 选择 (单击)   |   O = 返回 / 取消   |   Options = 暂停菜单";

        case StrId::KeyLeftStick: return "左摇杆";
        case StrId::KeyRightStick: return "右摇杆";
        case StrId::KeyTouchpad: return "触摸板";

        case StrId::ActBrakeShort: return "刹车";
        case StrId::ActThrottleShort: return "油门";
        case StrId::ActHoldL1Layer: return "按住切至第2层";
        case StrId::ActHoldR1Clutch: return "按住: 离合 / 换挡";
        case StrId::ActModifierActive: return "已激活 (按住中)";
        case StrId::ActSteering: return "转向控制";
        case StrId::ActFreeLookShort: return "驾驶室自由视角";
        case StrId::ActL1MirrorsCam: return "左/右后视镜 · 上/下视角";
        case StrId::ActShiftUpShort: return "升挡 (1 / 2 / 3)";
        case StrId::ActShiftDownShort: return "降挡 (N挡停止)";
        case StrId::ActSingleStepShort: return "+ L1: 单步换挡 (+/-1)";
        case StrId::ActMenuSelectShort: return "菜单: 确认 / 选择";
        case StrId::ActMenuBackShort: return "菜单: 返回 / 取消";
        case StrId::ActMenuCursor: return "菜单: 移动光标";

        case StrId::ActParkingBrake: return "手刹 (Space)";
        case StrId::ActAttachTrailer: return "挂车连接 / 脱钩 (T)";
        case StrId::ActActivate: return "交互 / 确认 (Enter)";
        case StrId::ActEngineStartStop: return "启动 / 熄火发动机 (E)";
        case StrId::ActHorn: return "普通喇叭 (H)";
        case StrId::ActAirHorn: return "气喇叭 (N)";
        case StrId::ActLightHorn: return "闪灯提示 (J)";
        case StrId::ActHighBeams: return "远光灯 (K)";
        case StrId::ActLeftBlinker: return "左转向灯";
        case StrId::ActCruiseDec: return "定速巡航减速";
        case StrId::ActRightBlinker: return "右转向灯";
        case StrId::ActCruiseInc: return "定速巡航加速";
        case StrId::ActHazardLights: return "双闪警示灯 (F)";
        case StrId::ActCruiseToggle: return "定速巡航 开/关 (C)";
        case StrId::ActLightModes: return "灯光模式切换 (L)";
        case StrId::ActBeacons: return "警示闪灯 (O)";
        case StrId::ActWipers: return "雨刷器 (P)";
        case StrId::ActCruiseResume: return "恢复定速巡航";
        case StrId::ActCamZoomShort: return "视角缩放";
        case StrId::ActCamZoomL1Note: return "视角缩放 (始终有效)";
        case StrId::ActPauseMenu: return "暂停菜单 (Esc)";
        case StrId::ActAdvisorPause: return "行车顾问 / 暂停 (F1)";
        case StrId::ActWorldMap: return "世界地图 (M)";
        case StrId::ActDashboardInfo: return "仪表盘行车电脑 (I)";
        case StrId::ActRouteAdvisor: return "路线顾问 / HUD (F3)";
        case StrId::ActScreenshot: return "游戏截图 (F10)";
        case StrId::Count: return "";
    }
    return nullptr;
}

} // namespace detail
