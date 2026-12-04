#include "ui/HubUi.h"

#include <imgui.h>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

#include "core/HapticTypes.h"
#include "core/Settings.h"
#include "engine/HapticEngine.h"
#include "i18n/I18n.h"
#include "installer/installer.h"

namespace {

float s_dpiScale = 1.0f;
void* s_logoSrv = nullptr;
HubUi::UiFonts s_fonts{};

std::string s_ets2Path;
std::vector<Ets2ProfileEntry> s_profiles;
int s_selectedProfileIdx = 0;
std::string s_setupStatusLog;
bool s_setupStatusSuccess = true;
std::function<void()> s_onHideToTray;
int s_activeTab = 0;
int s_shortcutsLayer = 0; // 0 = Normal, 1 = L1 Held, 2 = R1 Shifter, 3 = Menu Controls
LedColorRole s_selectedColorRole = LedColorRole::Tollgate;
char s_hexInputBuf[16] = "#00CEFF";
LedColorRole s_hexSyncedRole = LedColorRole::Count;
LedColorRgb s_hexSyncedColor{};

// Editorial Midnight Studio Palette (Zero blocky bright-blue stock styling)
const ImVec4 kColBgCanvas(0.031f, 0.043f, 0.067f, 1.0f);     // #080B11
const ImVec4 kColBgPanel(0.047f, 0.063f, 0.098f, 1.0f);      // #0C1019
const ImVec4 kColBgElevated(0.071f, 0.094f, 0.145f, 1.0f);   // #121825
const ImVec4 kColHairline(0.106f, 0.137f, 0.200f, 1.0f);     // #1B2333
const ImVec4 kColHairlineSoft(0.106f, 0.137f, 0.200f, 0.55f);
const ImVec4 kColTextPrimary(0.910f, 0.941f, 0.980f, 1.0f);  // #E8F0FA
const ImVec4 kColTextMuted(0.455f, 0.514f, 0.620f, 1.0f);    // #74839E
const ImVec4 kColTextDim(0.320f, 0.376f, 0.475f, 1.0f);      // #526079
const ImVec4 kColCyan(0.000f, 0.824f, 1.000f, 1.0f);         // #00D2FF
const ImVec4 kColCyanDim(0.045f, 0.290f, 0.420f, 1.0f);
const ImVec4 kColGreen(0.145f, 0.808f, 0.545f, 1.0f);        // #25CE8B
const ImVec4 kColAmber(0.961f, 0.678f, 0.204f, 1.0f);        // #F5AD34
const ImVec4 kColRed(0.922f, 0.329f, 0.369f, 1.0f);          // #EB545E

ImU32 ToU32(const ImVec4& c, float alphaMul = 1.0f) {
    return ImGui::ColorConvertFloat4ToU32(ImVec4(c.x, c.y, c.z, std::clamp(c.w * alphaMul, 0.0f, 1.0f)));
}

void PushFontSafe(ImFont* font) {
    ImGui::PushFont(font ? font : ImGui::GetFont());
}

float CalcSmallBtnWidth(const char* label, float minW, float padX) {
    PushFontSafe(s_fonts.small ? s_fonts.small : s_fonts.body);
    const float w = std::max(minW, ImGui::CalcTextSize(label ? label : "").x + padX);
    ImGui::PopFont();
    return w;
}

void RefreshGameAndProfiles() {
    s_ets2Path = GameInstaller::AutoDetectEts2Path();
    s_profiles = GameInstaller::ScanProfiles();
    if (s_selectedProfileIdx < 0 || s_selectedProfileIdx >= static_cast<int>(s_profiles.size())) {
        s_selectedProfileIdx = 0;
    }
}

std::string FormatGearLabel(int gear) {
    if (gear == 0) return "N";
    if (gear < 0) return "R" + std::to_string(-gear);
    return std::to_string(gear);
}

void DrawHorizontalHairline(float topPad = 0.0f, float bottomPad = 0.0f, float alpha = 1.0f) {
    if (topPad > 0.0f) ImGui::Dummy(ImVec2(0.0f, topPad));
    const ImVec2 p0 = ImGui::GetCursorScreenPos();
    const float w = ImGui::GetContentRegionAvail().x;
    ImGui::GetWindowDrawList()->AddLine(
        ImVec2(p0.x, p0.y), ImVec2(p0.x + w, p0.y),
        ToU32(kColHairline, alpha), 1.0f);
    ImGui::Dummy(ImVec2(w, 1.0f + bottomPad));
}

void ShowTooltipCard(const char* desc) {
    if (!desc || desc[0] == '\0') return;
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(11.0f * s_dpiScale, 8.0f * s_dpiScale));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 6.0f * s_dpiScale);
    ImGui::PushStyleColor(ImGuiCol_PopupBg, ImVec4(0.055f, 0.075f, 0.115f, 0.98f));
    ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0.14f, 0.24f, 0.40f, 0.90f));
    ImGui::BeginTooltip();
    PushFontSafe(s_fonts.body);
    ImGui::PushTextWrapPos(ImGui::GetFontSize() * 28.0f);
    ImGui::TextColored(kColTextPrimary, "%s", desc);
    ImGui::PopTextWrapPos();
    ImGui::PopFont();
    ImGui::EndTooltip();
    ImGui::PopStyleColor(2);
    ImGui::PopStyleVar(2);
}

void DrawHelpDot(const char* desc, float sc) {
    if (!desc || desc[0] == '\0') return;
    ImGui::SameLine(0.0f, 7.0f * sc);
    const float sz = 14.0f * sc;
    const ImVec2 pos = ImGui::GetCursorScreenPos();
    const float rowH = ImGui::GetFrameHeight();
    const ImVec2 topLeft(pos.x, pos.y + std::max(0.0f, (rowH - sz) * 0.5f));

    ImGui::PushID(desc);
    ImGui::SetCursorScreenPos(topLeft);
    ImGui::InvisibleButton("##helpdot", ImVec2(sz, sz));
    const bool hovered = ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNone);
    ImGui::PopID();

    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImVec2 center(topLeft.x + sz * 0.5f, topLeft.y + sz * 0.5f);
    const ImVec4 ringCol = hovered ? kColCyan : kColTextDim;
    dl->AddCircle(center, sz * 0.46f, ToU32(ringCol, hovered ? 0.90f : 0.45f), 20, 1.0f);

    PushFontSafe(s_fonts.small ? s_fonts.small : s_fonts.body);
    const ImVec2 qSz = ImGui::CalcTextSize("?");
    dl->AddText(ImVec2(std::round(center.x - qSz.x * 0.5f), std::round(center.y - qSz.y * 0.52f)),
                ToU32(hovered ? kColCyan : kColTextMuted, hovered ? 1.0f : 0.72f), "?");
    ImGui::PopFont();

    ImGui::SetCursorScreenPos(pos);
    ImGui::Dummy(ImVec2(sz, rowH));

    if (hovered) {
        ShowTooltipCard(desc);
    }
}

float MeasureInkCenterOffsetY(ImFontBaked* baked, const char* asciiSample) {
    if (!baked || !asciiSample) return ImGui::GetTextLineHeight() * 0.5f;
    float inkTop = 1e9f;
    float inkBot = -1e9f;
    for (const char* p = asciiSample; *p != '\0'; ++p) {
        const unsigned char ch = static_cast<unsigned char>(*p);
        if (ch < 33 || ch > 126) continue;
        if (const ImFontGlyph* g = baked->FindGlyph(static_cast<ImWchar>(ch))) {
            inkTop = std::min(inkTop, g->Y0);
            inkBot = std::max(inkBot, g->Y1);
        }
    }
    if (inkTop > inkBot) return ImGui::GetTextLineHeight() * 0.5f;
    return 0.5f * (inkTop + inkBot);
}

void DrawCompactStatusChip(const char* label, const ImVec4& dotCol, float chipH, float sc) {
    ImDrawList* dl = ImGui::GetWindowDrawList();
    PushFontSafe(s_fonts.small ? s_fonts.small : s_fonts.body);
    const ImVec2 pos = ImGui::GetCursorScreenPos();
    const ImVec2 textSz = ImGui::CalcTextSize(label);
    const float padX = 10.0f * sc;
    const float dotR = 3.2f * sc;
    const float chipW = padX * 2.0f + dotR * 2.0f + 6.0f * sc + textSz.x;
    const float inkCenter = MeasureInkCenterOffsetY(ImGui::GetFontBaked(), "ETSD2");
    const float textY = std::round(pos.y + chipH * 0.5f - inkCenter);

    dl->AddRectFilled(pos, ImVec2(pos.x + chipW, pos.y + chipH),
                      ToU32(kColBgPanel, 1.0f), chipH * 0.5f);
    dl->AddRect(pos, ImVec2(pos.x + chipW, pos.y + chipH),
                ToU32(kColHairline, 1.0f), chipH * 0.5f, 0, 1.0f);
    dl->AddCircleFilled(ImVec2(pos.x + padX + dotR, pos.y + chipH * 0.5f), dotR, ToU32(dotCol));
    dl->AddText(ImVec2(std::round(pos.x + padX + dotR * 2.0f + 6.0f * sc), textY),
                ToU32(kColTextPrimary, 0.92f), label);
    ImGui::PopFont();
    ImGui::Dummy(ImVec2(chipW, chipH));
}

bool DrawPillToggle(const char* id, bool* value, float sc) {
    const float w = 30.0f * sc;
    const float h = 16.0f * sc;
    const float frameH = ImGui::GetFrameHeight();
    const ImVec2 pos = ImGui::GetCursorScreenPos();
    const ImVec2 pillPos(pos.x, pos.y + std::max(0.0f, (frameH - h) * 0.5f));

    ImGui::SetCursorScreenPos(pillPos);
    ImGui::InvisibleButton(id, ImVec2(w, h));
    const bool clicked = ImGui::IsItemClicked();
    const bool hovered = ImGui::IsItemHovered();
    if (clicked) {
        *value = !(*value);
    }

    ImDrawList* dl = ImGui::GetWindowDrawList();
    const float radius = h * 0.5f;
    const ImVec4 trackCol = *value
                                ? (hovered ? ImVec4(0.06f, 0.36f, 0.52f, 1.0f) : kColCyanDim)
                                : (hovered ? ImVec4(0.14f, 0.18f, 0.27f, 1.0f) : kColBgElevated);
    const ImVec4 borderCol = *value ? kColCyan : kColHairline;

    dl->AddRectFilled(pillPos, ImVec2(pillPos.x + w, pillPos.y + h), ToU32(trackCol), radius);
    dl->AddRect(pillPos, ImVec2(pillPos.x + w, pillPos.y + h), ToU32(borderCol, *value ? 0.65f : 1.0f), radius, 0, 1.0f);

    const float knobR = (h - 5.0f * sc) * 0.5f;
    const float knobX = *value ? (pillPos.x + w - radius) : (pillPos.x + radius);
    const float knobY = pillPos.y + radius;
    const ImVec4 knobCol = *value ? kColCyan : kColTextMuted;
    dl->AddCircleFilled(ImVec2(knobX, knobY), knobR, ToU32(knobCol), 20);

    ImGui::SetCursorScreenPos(ImVec2(pos.x, pos.y));
    ImGui::Dummy(ImVec2(w, std::max(h, frameH)));
    return clicked;
}

bool DrawStepperBtn(const char* id, const char* symbol, float btnSz, bool enabled) {
    const ImVec2 pos = ImGui::GetCursorScreenPos();
    ImGui::InvisibleButton(id, ImVec2(btnSz, btnSz));
    const bool hovered = enabled && ImGui::IsItemHovered();
    const bool active = enabled && ImGui::IsItemActive();
    const bool clicked = enabled && ImGui::IsItemClicked();

    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImVec4 bg = active ? ImVec4(0.09f, 0.24f, 0.38f, 1.0f)
                             : (hovered ? kColBgElevated : kColBgPanel);
    const ImVec4 bd = hovered ? kColCyan : kColHairline;
    const float r = 4.0f * s_dpiScale;

    dl->AddRectFilled(pos, ImVec2(pos.x + btnSz, pos.y + btnSz), ToU32(bg, enabled ? 1.0f : 0.45f), r);
    dl->AddRect(pos, ImVec2(pos.x + btnSz, pos.y + btnSz),
                ToU32(bd, hovered ? 0.80f : (enabled ? 0.90f : 0.35f)), r, 0, 1.0f);

    // Crisp vector minus / plus lines (sharper than glyph alignment at tiny sizes)
    const ImVec2 c(pos.x + btnSz * 0.5f, pos.y + btnSz * 0.5f);
    const float arm = btnSz * 0.22f;
    const ImU32 symCol = ToU32(hovered ? kColCyan : (enabled ? kColTextPrimary : kColTextDim), enabled ? 0.92f : 0.45f);
    dl->AddLine(ImVec2(c.x - arm, c.y), ImVec2(c.x + arm, c.y), symCol, 1.35f * s_dpiScale);
    if (symbol && symbol[0] == '+') {
        dl->AddLine(ImVec2(c.x, c.y - arm), ImVec2(c.x, c.y + arm), symCol, 1.35f * s_dpiScale);
    }

    return clicked;
}

bool DrawHairlineTryBtn(const char* id, const char* text, float width, float height, bool enabled) {
    const ImVec2 pos = ImGui::GetCursorScreenPos();
    ImGui::InvisibleButton(id, ImVec2(width, height));
    const bool hovered = enabled && ImGui::IsItemHovered();
    const bool active = enabled && ImGui::IsItemActive();
    const bool clicked = enabled && ImGui::IsItemClicked();

    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImVec4 bg = active ? ImVec4(0.07f, 0.24f, 0.38f, 1.0f)
                             : (hovered ? ImVec4(0.08f, 0.13f, 0.21f, 1.0f) : kColBgPanel);
    const ImVec4 bd = hovered ? kColCyan : kColHairline;
    const float r = 4.0f * s_dpiScale;

    dl->AddRectFilled(pos, ImVec2(pos.x + width, pos.y + height), ToU32(bg, enabled ? 1.0f : 0.45f), r);
    dl->AddRect(pos, ImVec2(pos.x + width, pos.y + height),
                ToU32(bd, hovered ? 0.78f : (enabled ? 0.95f : 0.35f)), r, 0, 1.0f);

    PushFontSafe(s_fonts.small ? s_fonts.small : s_fonts.body);
    const ImVec2 tSz = ImGui::CalcTextSize(text);
    const ImU32 tCol = ToU32(hovered ? kColCyan : (enabled ? kColTextPrimary : kColTextDim), enabled ? 0.92f : 0.45f);
    dl->AddText(ImVec2(std::round(pos.x + (width - tSz.x) * 0.5f), std::round(pos.y + (height - tSz.y) * 0.5f)), tCol, text);
    ImGui::PopFont();
    return clicked;
}

struct SliderEditResult {
    bool changed = false;
    bool flushImmediate = false;
};

SliderEditResult DrawPrecisionTrack(const char* id, float* val, float minVal, float maxVal, float stepVal,
                                    float trackWidth, float hitHeight, bool enabled) {
    SliderEditResult res{};
    const ImVec2 pos = ImGui::GetCursorScreenPos();
    ImGui::InvisibleButton(id, ImVec2(trackWidth, hitHeight));

    const bool hovered = enabled && ImGui::IsItemHovered();
    const bool active = enabled && ImGui::IsItemActive();
    const ImGuiIO& io = ImGui::GetIO();

    const float padX = 5.0f * s_dpiScale;
    const float usableW = std::max(10.0f, trackWidth - padX * 2.0f);
    const float minX = pos.x + padX;

    static ImGuiID s_editedTrackId = 0;
    const ImGuiID itemId = ImGui::GetItemID();
    if (active && ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
        const float t = std::clamp((io.MousePos.x - minX) / usableW, 0.0f, 1.0f);
        float raw = minVal + t * (maxVal - minVal);
        if (stepVal > 0.0f) {
            raw = std::round((raw - minVal) / stepVal) * stepVal + minVal;
        } else {
            raw = std::round(raw);
        }
        raw = std::clamp(raw, minVal, maxVal);
        if (std::abs(raw - *val) > 0.001f) {
            *val = raw;
            res.changed = true;
            s_editedTrackId = itemId;
        }
    }
    // ImGui::InvisibleButton never sets ImGuiItemStatusFlags_Edited, so flush on deactivation after edit.
    if (enabled && ImGui::IsItemDeactivated() && s_editedTrackId == itemId) {
        res.flushImmediate = true;
        s_editedTrackId = 0;
    }

    const float span = std::max(1.0f, maxVal - minVal);
    const float norm = std::clamp((*val - minVal) / span, 0.0f, 1.0f);
    const float centerY = pos.y + hitHeight * 0.5f;
    const float thumbX = minX + norm * usableW;
    const float railH = 3.0f * s_dpiScale;

    ImDrawList* dl = ImGui::GetWindowDrawList();
    dl->AddRectFilled(
        ImVec2(minX, centerY - railH * 0.5f),
        ImVec2(minX + usableW, centerY + railH * 0.5f),
        ToU32(kColBgElevated, enabled ? 1.0f : 0.45f), railH * 0.5f);

    if (norm > 0.002f) {
        dl->AddRectFilled(
            ImVec2(minX, centerY - railH * 0.5f),
            ImVec2(thumbX, centerY + railH * 0.5f),
            ToU32(kColCyan, enabled ? (active || hovered ? 1.0f : 0.85f) : 0.25f), railH * 0.5f);
    }

    const float thumbR = (active || hovered ? 5.8f : 4.8f) * s_dpiScale;
    if (hovered || active) {
        dl->AddCircleFilled(ImVec2(thumbX, centerY), thumbR + 3.5f * s_dpiScale, ToU32(kColCyan, 0.18f), 20);
    }
    dl->AddCircleFilled(ImVec2(thumbX, centerY), thumbR,
                        ToU32(enabled ? kColTextPrimary : kColTextDim, enabled ? 1.0f : 0.45f), 20);
    dl->AddCircle(ImVec2(thumbX, centerY), thumbR,
                  ToU32(enabled ? kColCyan : kColHairline, enabled ? 0.90f : 0.4f), 20, 1.1f * s_dpiScale);

    return res;
}

void BeginStudioPanel(const char* id, StrId titleId, float width = 0.0f, float height = 0.0f) {
    ImGui::PushStyleColor(ImGuiCol_ChildBg, kColBgPanel);
    ImGui::PushStyleColor(ImGuiCol_Border, kColHairline);
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 7.0f * s_dpiScale);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(14.0f * s_dpiScale, 12.0f * s_dpiScale));
    const bool autoHeight = (height <= 0.0f);
    const ImGuiChildFlags cFlags = autoHeight
                                       ? (ImGuiChildFlags_Borders | ImGuiChildFlags_AutoResizeY)
                                       : ImGuiChildFlags_Borders;
    const ImGuiWindowFlags wFlags = autoHeight
                                        ? (ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse)
                                        : ImGuiWindowFlags_None;
    ImGui::BeginChild(id, ImVec2(width, height), cFlags, wFlags);

    const ImVec2 p = ImGui::GetCursorScreenPos();
    const float lineH = ImGui::GetTextLineHeight();
    ImGui::GetWindowDrawList()->AddRectFilled(
        ImVec2(p.x, p.y + 3.0f * s_dpiScale),
        ImVec2(p.x + 2.5f * s_dpiScale, p.y + lineH - 2.0f * s_dpiScale),
        ToU32(kColCyan, 0.92f), 1.0f);

    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 9.0f * s_dpiScale);
    PushFontSafe(s_fonts.semi);
    ImGui::TextColored(kColTextPrimary, "%s", Tr(titleId));
    ImGui::PopFont();
    DrawHorizontalHairline(3.0f * s_dpiScale, 5.0f * s_dpiScale, 0.85f);
}

void EndStudioPanel() {
    ImGui::EndChild();
    ImGui::PopStyleVar(2);
    ImGui::PopStyleColor(2);
    ImGui::Dummy(ImVec2(0.0f, 7.0f * s_dpiScale));
}

struct ControlRowContext {
    Language lang;
    float sc;
    bool& changed;
    bool& flushImmediate;
};

void DrawStepperAndTrackRow(ControlRowContext& ctx, float indentX, float rightEdge,
                            bool enabled, float& valField, float minVal, float maxVal, float stepVal,
                            bool drawBottomDivider) {
    const float sc = ctx.sc;
    const float btnSz = 20.0f * sc;
    const float gap = 6.0f * sc;
    const float trackW = std::max(56.0f, rightEdge - indentX - btnSz * 2.0f - gap * 2.0f);
    const float deltaBase = (stepVal > 0.0f) ? stepVal : (ImGui::GetIO().KeyShift ? 5.0f : 1.0f);

    ImGui::SetCursorPosX(indentX);
    if (DrawStepperBtn("##dec", "-", btnSz, enabled && valField > minVal + 0.001f)) {
        valField = std::clamp(std::round(valField - deltaBase), minVal, maxVal);
        ctx.changed = true;
        ctx.flushImmediate = true;
    }
    ImGui::SameLine(0.0f, gap);
    const SliderEditResult sl = DrawPrecisionTrack("##trk", &valField, minVal, maxVal, stepVal, trackW, btnSz, enabled);
    if (sl.changed) ctx.changed = true;
    if (sl.flushImmediate) ctx.flushImmediate = true;

    ImGui::SameLine(0.0f, gap);
    if (DrawStepperBtn("##inc", "+", btnSz, enabled && valField < maxVal - 0.001f)) {
        valField = std::clamp(std::round(valField + deltaBase), minVal, maxVal);
        ctx.changed = true;
        ctx.flushImmediate = true;
    }

    if (drawBottomDivider) {
        DrawHorizontalHairline(5.0f * sc, 5.0f * sc, 0.42f);
    } else {
        ImGui::Dummy(ImVec2(0.0f, 3.0f * sc));
    }
}

void DrawSliderControlRow(ControlRowContext& ctx, const char* id, StrId labelId, StrId tipId,
                          bool& enabledField, float& valField, TestEffectType testType,
                          float minVal = 0.0f, float maxVal = 100.0f, float stepVal = 0.0f, bool drawBottomDivider = true) {
    const float sc = ctx.sc;
    ImGui::PushID(id);

    if (DrawPillToggle("##en", &enabledField, sc)) {
        ctx.changed = true;
        ctx.flushImmediate = true;
    }
    ImGui::SameLine(0.0f, 9.0f * sc);

    ImGui::TextColored(enabledField ? kColTextPrimary : kColTextDim, "%s", Tr(labelId, ctx.lang));
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal)) {
        ShowTooltipCard(Tr(tipId, ctx.lang));
    }
    DrawHelpDot(Tr(tipId, ctx.lang), sc);

    const float tryW = 50.0f * sc;
    const float rightEdge = ImGui::GetWindowContentRegionMax().x;
    const bool hasTry = (testType != TestEffectType::None);

    char pctBuf[16];
    std::snprintf(pctBuf, sizeof(pctBuf), "%.0f%%", valField);
    PushFontSafe(s_fonts.mono ? s_fonts.mono : s_fonts.body);
    const ImVec2 pctSz = ImGui::CalcTextSize(pctBuf);
    ImGui::SameLine();
    ImGui::SetCursorPosX(hasTry ? (rightEdge - tryW - 8.0f * sc - pctSz.x) : (rightEdge - pctSz.x));
    ImGui::TextColored(enabledField ? kColCyan : kColTextDim, "%s", pctBuf);
    ImGui::PopFont();

    if (hasTry) {
        ImGui::SameLine();
        ImGui::SetCursorPosX(rightEdge - tryW);
        if (DrawHairlineTryBtn("##try", Tr(StrId::TryBtn, ctx.lang), tryW, 20.0f * sc, enabledField)) {
            HapticEngine::Instance().TriggerTestEffect(testType);
        }
    }

    DrawStepperAndTrackRow(ctx, 39.0f * sc, rightEdge, enabledField, valField,
                           minVal, maxVal, stepVal, drawBottomDivider);
    ImGui::PopID();
}

void DrawSubSliderRow(ControlRowContext& ctx, const char* id, StrId labelId, StrId tipId,
                      bool activeCondition, float& valField, float minVal, float maxVal, float stepVal,
                      bool drawBottomDivider = true) {
    const float sc = ctx.sc;
    ImGui::PushID(id);

    const float indentX = 39.0f * sc;
    ImGui::SetCursorPosX(indentX);
    ImGui::TextColored(activeCondition ? kColTextPrimary : kColTextDim, "%s", Tr(labelId, ctx.lang));
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal)) {
        ShowTooltipCard(Tr(tipId, ctx.lang));
    }
    DrawHelpDot(Tr(tipId, ctx.lang), sc);

    const float rightEdge = ImGui::GetWindowContentRegionMax().x;
    char pctBuf[16];
    std::snprintf(pctBuf, sizeof(pctBuf), "%.0f%%", valField);
    PushFontSafe(s_fonts.mono ? s_fonts.mono : s_fonts.body);
    const ImVec2 pctSz = ImGui::CalcTextSize(pctBuf);
    ImGui::SameLine();
    ImGui::SetCursorPosX(rightEdge - pctSz.x);
    ImGui::TextColored(activeCondition ? kColCyan : kColTextDim, "%s", pctBuf);
    ImGui::PopFont();

    DrawStepperAndTrackRow(ctx, indentX, rightEdge, activeCondition, valField,
                           minVal, maxVal, stepVal, drawBottomDivider);
    ImGui::PopID();
}

void DrawToggleRow(ControlRowContext& ctx, const char* id, StrId labelId, StrId tipId, bool& field,
                   TestEffectType testType = TestEffectType::None, bool drawBottomDivider = true) {
    const float sc = ctx.sc;
    ImGui::PushID(id);

    if (DrawPillToggle("##chk", &field, sc)) {
        ctx.changed = true;
        ctx.flushImmediate = true;
    }
    ImGui::SameLine(0.0f, 9.0f * sc);

    ImGui::TextColored(kColTextPrimary, "%s", Tr(labelId, ctx.lang));
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal)) {
        ShowTooltipCard(Tr(tipId, ctx.lang));
    }
    DrawHelpDot(Tr(tipId, ctx.lang), sc);

    if (testType != TestEffectType::None) {
        const float tryW = 50.0f * sc;
        const float rightEdge = ImGui::GetWindowContentRegionMax().x;
        ImGui::SameLine();
        ImGui::SetCursorPosX(rightEdge - tryW);
        if (DrawHairlineTryBtn("##try", Tr(StrId::TryBtn, ctx.lang), tryW, 20.0f * sc, field)) {
            HapticEngine::Instance().TriggerTestEffect(testType);
        }
    }

    if (drawBottomDivider) {
        DrawHorizontalHairline(4.5f * sc, 4.5f * sc, 0.42f);
    } else {
        ImGui::Dummy(ImVec2(0.0f, 2.0f * sc));
    }

    ImGui::PopID();
}

void RenderTopBrandBar(const RuntimeSnapshot& snap, AppSettings& cfg, bool& changed, bool& flushImmediate, float sc) {
    const Language lang = cfg.language;

    const float barPadY = 2.0f * sc;
    ImGui::Dummy(ImVec2(0.0f, barPadY));

    // Left: Pure Transparent Logo Mark + Optically Centered Wordmark "ETS2 DualSense" + Premium [ EXTENDER ] Badge
    const float logoSz = 42.0f * sc;
    const ImVec2 startPos = ImGui::GetCursorScreenPos();
    const float headerCenterY = startPos.y + logoSz * 0.5f;
    ImDrawList* dl = ImGui::GetWindowDrawList();

    if (s_logoSrv) {
        ImGui::Image(ImTextureRef(static_cast<ImTextureID>(reinterpret_cast<uintptr_t>(s_logoSrv))),
                     ImVec2(logoSz, logoSz));
    } else {
        dl->AddRectFilled(startPos, ImVec2(startPos.x + logoSz, startPos.y + logoSz), ToU32(kColBgElevated), 8.0f * sc);
        ImGui::Dummy(ImVec2(logoSz, logoSz));
    }

    float curLeftX = startPos.x + logoSz + 12.0f * sc;
    PushFontSafe(s_fonts.display ? s_fonts.display : s_fonts.semi);
    const char* brandMain = "ETS2 DualSense";
    const ImVec2 mainSz = ImGui::CalcTextSize(brandMain);
    const float titleInkCenter = MeasureInkCenterOffsetY(ImGui::GetFontBaked(), brandMain);
    const float titleY = std::round(headerCenterY - titleInkCenter);
    dl->AddText(ImVec2(std::round(curLeftX), titleY), ToU32(kColTextPrimary), brandMain);
    curLeftX += mainSz.x + 11.0f * sc;
    ImGui::PopFont();

    // Premium Hardware-Utility EXTENDER Emblem Badge (optically centered uppercase tracked glyphs + subtle glass bevel)
    PushFontSafe(s_fonts.small ? s_fonts.small : s_fonts.semi);
    const char* badgeText = "EXTENDER";
    const int badgeLen = 8;
    const float tracking = 1.6f * sc;
    ImFontBaked* badgeBaked = ImGui::GetFontBaked();
    float badgeInkSpan = 0.0f;
    for (int i = 0; i < badgeLen; ++i) {
        if (const ImFontGlyph* g = badgeBaked->FindGlyph(static_cast<ImWchar>(badgeText[i]))) {
            badgeInkSpan += g->AdvanceX + (i + 1 < badgeLen ? tracking : 0.0f);
        }
    }
    const float badgeInkCenter = MeasureInkCenterOffsetY(badgeBaked, badgeText);
    const float badgePadX = 11.0f * sc;
    const float badgeW = std::round(badgeInkSpan + badgePadX * 2.0f);
    const float badgeH = std::round(25.0f * sc);
    const float badgeX = std::round(curLeftX);
    const float badgeY = std::round(headerCenterY - badgeH * 0.5f);
    const float badgeRad = 5.5f * sc;

    // Soft cyan aura + crisp gradient-sheen badge + sharp inner dark rim + tracked black EXTENDER glyphs
    dl->AddRectFilled(ImVec2(badgeX - 2.0f * sc, badgeY - 2.0f * sc),
                      ImVec2(badgeX + badgeW + 2.0f * sc, badgeY + badgeH + 2.0f * sc),
                      ToU32(kColCyan, 0.14f), badgeRad + 2.0f * sc);
    dl->AddRectFilled(ImVec2(badgeX, badgeY), ImVec2(badgeX + badgeW, badgeY + badgeH),
                      IM_COL32(0, 214, 255, 255), badgeRad);
    dl->AddRectFilled(ImVec2(badgeX + 2.0f * sc, badgeY + 1.0f * sc),
                      ImVec2(badgeX + badgeW - 2.0f * sc, badgeY + badgeH * 0.48f),
                      IM_COL32(255, 255, 255, 42), badgeRad * 0.75f);
    dl->AddRect(ImVec2(badgeX, badgeY), ImVec2(badgeX + badgeW, badgeY + badgeH),
                IM_COL32(80, 236, 255, 190), badgeRad, 0, 1.0f);

    float gx = badgeX + (badgeW - badgeInkSpan) * 0.5f;
    const float gy = std::round((badgeY + badgeH * 0.5f) - badgeInkCenter);
    for (int i = 0; i < badgeLen; ++i) {
        dl->AddText(ImVec2(std::round(gx), gy), IM_COL32(7, 10, 16, 255), &badgeText[i], &badgeText[i + 1]);
        if (const ImFontGlyph* g = badgeBaked->FindGlyph(static_cast<ImWchar>(badgeText[i]))) {
            gx += g->AdvanceX + tracking;
        }
    }
    ImGui::PopFont();
    const float leftEndScreenX = badgeX + badgeW;

    // Right: Explicit uniform height & pixel-aligned Y across ALL status chips, language, tray & master button
    const char* telText = Tr(snap.telemetryConnected ? StrId::TelemetryActive : StrId::TelemetryWaiting, lang);
    const char* dsText = Tr(snap.controllerConnected ? StrId::ControllerConnected : StrId::ControllerDisconnected, lang);
    const char* audioText = Tr(StrId::UsbAudioStatusHid, lang);
    ImVec4 audioDot = kColCyan;
    if (snap.usbAudioStatus == UsbAudioStatus::Active4Ch) {
        audioText = Tr(StrId::UsbAudioStatus4Ch, lang);
        audioDot = kColGreen;
    } else if (snap.usbAudioStatus == UsbAudioStatus::FallbackStereoOrMissing) {
        audioText = Tr(StrId::UsbAudioStatusFallback, lang);
        audioDot = kColAmber;
    }

    const char* hideLabel = Tr(StrId::HideToTrayBtn, lang);
    const char* masterLabel = Tr(cfg.masterEnable ? StrId::MasterOn : StrId::MasterOff, lang);

    PushFontSafe(s_fonts.small ? s_fonts.small : s_fonts.body);
    const float chipPadW = 20.0f * sc + 6.4f * sc + 6.0f * sc;
    const float c1W = ImGui::CalcTextSize(telText).x + chipPadW;
    const float c2W = ImGui::CalcTextSize(dsText).x + chipPadW;
    const float c3W = ImGui::CalcTextSize(audioText).x + chipPadW;
    const float langW = 78.0f * sc;
    const float trayW = std::max(74.0f * sc, ImGui::CalcTextSize(hideLabel).x + 20.0f * sc);
    const float masterW = std::max(114.0f * sc, ImGui::CalcTextSize(masterLabel).x + 24.0f * sc);
    const float itemH = std::max(27.0f * sc, ImGui::GetTextLineHeight() + 9.0f * sc);
    ImGui::PopFont();

    const float rightTotalW = c1W + c2W + c3W + langW + trayW + masterW + 42.0f * sc;

    const float winRightEdgeX = ImGui::GetWindowPos().x + ImGui::GetWindowContentRegionMax().x;
    float curRightX = std::max(leftEndScreenX + 20.0f * sc, winRightEdgeX - rightTotalW);
    const float barY = std::round(startPos.y + (logoSz - itemH) * 0.5f);

    ImGui::SetCursorScreenPos(ImVec2(std::round(curRightX), barY));
    DrawCompactStatusChip(telText, snap.telemetryConnected ? kColGreen : kColAmber, itemH, sc);
    curRightX += c1W + 6.0f * sc;

    ImGui::SetCursorScreenPos(ImVec2(std::round(curRightX), barY));
    DrawCompactStatusChip(dsText, snap.controllerConnected ? kColGreen : kColRed, itemH, sc);
    curRightX += c2W + 6.0f * sc;

    ImGui::SetCursorScreenPos(ImVec2(std::round(curRightX), barY));
    DrawCompactStatusChip(audioText, audioDot, itemH, sc);
    curRightX += c3W + 12.0f * sc;

    // Language Combo matched strictly to exact itemH & barY
    ImGui::SetCursorScreenPos(ImVec2(std::round(curRightX), barY));
    PushFontSafe(s_fonts.small ? s_fonts.small : s_fonts.body);
    const float comboPadY = std::max(1.0f, (itemH - ImGui::GetTextLineHeight()) * 0.5f);
    ImGui::PushStyleColor(ImGuiCol_FrameBg, kColBgPanel);
    ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, kColBgElevated);
    ImGui::PushStyleColor(ImGuiCol_Border, kColHairline);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(8.0f * sc, comboPadY));
    ImGui::PushItemWidth(langW);
    ImGui::SetNextWindowSizeConstraints(ImVec2(175.0f * sc, 0.0f), ImVec2(280.0f * sc, 360.0f * sc));
    const char* curLangCode = LanguageShortBadge(lang);
    if (ImGui::BeginCombo("##LangDropdown", curLangCode)) {
        static constexpr Language kDropdownOrder[] = {
            Language::English,
            Language::Turkish,
            Language::German,
            Language::French,
            Language::Spanish,
            Language::Russian,
            Language::Chinese,
        };
        for (const Language optLang : kDropdownOrder) {
            const bool selected = (lang == optLang);
            const char* itemLabel = (lang != Language::Chinese && optLang == Language::Chinese)
                                        ? "ZH   (Chinese)"
                                        : LanguageMenuLabel(optLang);
            if (ImGui::Selectable(itemLabel, selected)) {
                cfg.language = optLang;
                changed = true;
                flushImmediate = true;
                SettingsStore::Set(cfg);
                RefreshGameAndProfiles();
                s_setupStatusLog = Tr(StrId::InstallerReadyMsg, cfg.language);
            }
        }
        ImGui::EndCombo();
    }
    ImGui::PopItemWidth();
    ImGui::PopStyleVar();
    ImGui::PopStyleColor(3);
    ImGui::PopFont();
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal)) {
        ShowTooltipCard(Tr(StrId::TipLanguage, lang));
    }
    curRightX += langW + 8.0f * sc;

    ImGui::SetCursorScreenPos(ImVec2(std::round(curRightX), barY));
    ImGui::PushStyleColor(ImGuiCol_Button, kColBgPanel);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, kColBgElevated);
    ImGui::PushStyleColor(ImGuiCol_Border, kColHairline);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(8.0f * sc, 0.0f));
    PushFontSafe(s_fonts.small ? s_fonts.small : s_fonts.body);
    if (ImGui::Button(Tr(StrId::HideToTrayBtn, lang), ImVec2(trayW, itemH))) {
        if (s_onHideToTray) s_onHideToTray();
    }
    ImGui::PopFont();
    ImGui::PopStyleVar();
    ImGui::PopStyleColor(3);
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal)) {
        ShowTooltipCard(Tr(StrId::TipHideToTrayBtn, lang));
    }
    curRightX += trayW + 8.0f * sc;

    ImGui::SetCursorScreenPos(ImVec2(std::round(curRightX), barY));
    const ImVec4 mBg = cfg.masterEnable ? ImVec4(0.055f, 0.240f, 0.165f, 1.0f) : ImVec4(0.240f, 0.065f, 0.085f, 1.0f);
    const ImVec4 mHover = cfg.masterEnable ? ImVec4(0.075f, 0.320f, 0.220f, 1.0f) : ImVec4(0.320f, 0.085f, 0.110f, 1.0f);
    const ImVec4 mBd = cfg.masterEnable ? kColGreen : kColRed;
    ImGui::PushStyleColor(ImGuiCol_Button, mBg);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, mHover);
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, mBg);
    ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(mBd.x, mBd.y, mBd.z, 0.65f));
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(8.0f * sc, 0.0f));
    PushFontSafe(s_fonts.small ? s_fonts.small : s_fonts.semi);
    if (ImGui::Button(Tr(cfg.masterEnable ? StrId::MasterOn : StrId::MasterOff, lang), ImVec2(masterW, itemH))) {
        cfg.masterEnable = !cfg.masterEnable;
        changed = true;
        flushImmediate = true;
        if (!cfg.masterEnable) {
            HapticEngine::Instance().EmergencyResetController();
        }
    }
    ImGui::PopFont();
    ImGui::PopStyleVar();
    ImGui::PopStyleColor(4);
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal)) {
        ShowTooltipCard(Tr(StrId::TipMasterEnable, lang));
    }

    // Advance cleanly past top header row
    ImGui::SetCursorScreenPos(ImVec2(startPos.x, startPos.y + logoSz + 4.0f * sc));
}

void RenderTelemetryCell(ImDrawList* dl, float x, float y, float w, float h, const char* caption,
                         const char* value, const char* unit, const ImVec4& valCol,
                         float barFrac = -1.0f, const ImVec4& barCol = kColCyan, bool drawRightSep = true) {
    const float sc = s_dpiScale;
    const float padX = 11.0f * sc;

    PushFontSafe(s_fonts.small ? s_fonts.small : s_fonts.body);
    dl->AddText(ImVec2(std::round(x + padX), std::round(y + 6.0f * sc)), ToU32(kColTextMuted, 0.88f), caption);
    ImGui::PopFont();

    PushFontSafe(s_fonts.display ? s_fonts.display : s_fonts.semi);
    const ImVec2 valSz = ImGui::CalcTextSize(value);
    const float valY = std::round(y + 24.0f * sc);
    dl->AddText(ImVec2(std::round(x + padX), valY), ToU32(valCol), value);
    ImGui::PopFont();

    if (unit && unit[0] != '\0') {
        PushFontSafe(s_fonts.small ? s_fonts.small : s_fonts.body);
        const ImVec2 unitSz = ImGui::CalcTextSize(unit);
        dl->AddText(ImVec2(std::round(x + padX + valSz.x + 5.0f * sc),
                           std::round(valY + (valSz.y - unitSz.y) * 0.72f)),
                    ToU32(kColTextMuted, 0.88f), unit);
        ImGui::PopFont();
    }

    if (barFrac >= 0.0f) {
        const float bx0 = x + padX;
        const float bx1 = x + w - padX;
        const float by = y + h - 6.0f * sc;
        const float bh = 3.0f * sc;
        dl->AddRectFilled(ImVec2(bx0, by), ImVec2(bx1, by + bh), ToU32(kColBgElevated), bh * 0.5f);
        const float clamped = std::clamp(barFrac, 0.0f, 1.0f);
        if (clamped > 0.01f) {
            dl->AddRectFilled(ImVec2(bx0, by), ImVec2(bx0 + (bx1 - bx0) * clamped, by + bh),
                              ToU32(barCol), bh * 0.5f);
        }
    }

    if (drawRightSep) {
        dl->AddLine(ImVec2(std::round(x + w), y + 8.0f * sc), ImVec2(std::round(x + w), y + h - 8.0f * sc),
                    ToU32(kColHairline, 0.75f), 1.0f);
    }
}

void RenderTelemetryDeck(const RuntimeSnapshot& snap, Language lang, float sc) {
    const float availW = ImGui::GetContentRegionAvail().x;
    const float mainRowH = 64.0f * sc;
    const float deckH = (snap.activeTest != TestEffectType::None) ? (mainRowH + 26.0f * sc) : mainRowH;
    const ImVec2 p = ImGui::GetCursorScreenPos();
    ImDrawList* dl = ImGui::GetWindowDrawList();

    dl->AddRectFilled(p, ImVec2(p.x + availW, p.y + deckH), ToU32(kColBgPanel, 0.55f), 0.0f);

    const float weights[8] = {0.82f, 1.12f, 1.45f, 1.10f, 1.05f, 1.05f, 1.05f, 2.36f};
    float weightSum = 0.0f;
    for (float wt : weights) weightSum += wt;

    float curX = p.x;
    auto cellW = [&](int idx) { return availW * (weights[idx] / weightSum); };

    // 1. Gear
    {
        const float w = cellW(0);
        const std::string gStr = FormatGearLabel(snap.displayedGear);
        const ImVec4 gCol = (snap.displayedGear < 0) ? kColAmber : (snap.displayedGear > 0 ? kColCyan : kColTextPrimary);
        RenderTelemetryCell(dl, curX, p.y, w, mainRowH, Tr(StrId::TelGear, lang), gStr.c_str(), "", gCol);
        curX += w;
    }
    // 2. Speed
    {
        const float w = cellW(1);
        char sBuf[16];
        std::snprintf(sBuf, sizeof(sBuf), "%.0f", snap.speedKmh);
        const bool overLim = (snap.speedLimitKmh > 1.0f && snap.speedKmh > snap.speedLimitKmh + 2.0f);
        RenderTelemetryCell(dl, curX, p.y, w, mainRowH, Tr(StrId::TelSpeed, lang), sBuf,
                            Tr(StrId::TelSpeedUnit, lang), overLim ? kColCyan : kColTextPrimary);
        curX += w;
    }
    // 3. RPM
    {
        const float w = cellW(2);
        char rBuf[16];
        std::snprintf(rBuf, sizeof(rBuf), "%.0f", snap.engineRpm);
        const float maxRpm = std::max(2400.0f, snap.engineRpmMax);
        const float rpmFrac = snap.engineRpm / maxRpm;
        ImVec4 rpmCol = kColGreen;
        if (snap.engineRpm > 2600.0f) rpmCol = kColRed;
        else if (snap.engineRpm > 2000.0f) rpmCol = kColAmber;
        else if (snap.engineRpm > 1000.0f) rpmCol = ImVec4(0.95f, 0.85f, 0.25f, 1.0f);
        RenderTelemetryCell(dl, curX, p.y, w, mainRowH, Tr(StrId::TelRpm, lang), rBuf, "RPM",
                            kColTextPrimary, rpmFrac, rpmCol);
        curX += w;
    }
    // 4. Air Tank
    {
        const float w = cellW(3);
        char aBuf[16];
        std::snprintf(aBuf, sizeof(aBuf), "%.0f", snap.airPressurePsi);
        const ImVec4 aCol = (snap.telemetryConnected && snap.airPressurePsi < 75.0f) ? kColAmber : kColTextPrimary;
        RenderTelemetryCell(dl, curX, p.y, w, mainRowH, Tr(StrId::TelAir, lang), aBuf, "PSI", aCol);
        curX += w;
    }
    // 5. Fuel
    {
        const float w = cellW(4);
        char fBuf[16];
        std::snprintf(fBuf, sizeof(fBuf), "%.0f%%", snap.fuelPercent);
        const float fFrac = snap.fuelPercent / 100.0f;
        const ImVec4 fCol = (snap.telemetryConnected && snap.fuelPercent < 15.0f) ? kColAmber : kColGreen;
        RenderTelemetryCell(dl, curX, p.y, w, mainRowH, Tr(StrId::TelFuel, lang), fBuf, "",
                            kColTextPrimary, fFrac, fCol);
        curX += w;
    }
    // 6. Brake Temp
    {
        const float w = cellW(5);
        char bBuf[16];
        std::snprintf(bBuf, sizeof(bBuf), "%.0f°", snap.brakeTempC);
        const ImVec4 bCol = snap.brakeOverheatActive ? kColRed : (snap.brakeTempC > 175.0f ? kColAmber : kColTextPrimary);
        RenderTelemetryCell(dl, curX, p.y, w, mainRowH, Tr(StrId::TelBrakeTemp, lang), bBuf, "C", bCol);
        curX += w;
    }
    // 7. Cruise Control
    {
        const float w = cellW(6);
        char cBuf[16];
        if (snap.cruiseControlActive) {
            std::snprintf(cBuf, sizeof(cBuf), "%.0f", snap.cruiseControlSpeedKmh);
        } else {
            std::snprintf(cBuf, sizeof(cBuf), "--");
        }
        RenderTelemetryCell(dl, curX, p.y, w, mainRowH, Tr(StrId::TelCruise, lang), cBuf,
                            snap.cruiseControlActive ? Tr(StrId::TelSpeedUnit, lang) : "",
                            snap.cruiseControlActive ? kColCyan : kColTextMuted);
        curX += w;
    }
    // 8. Surface · Trailer · Clutch summary cell
    {
        const float w = cellW(7);
        const float padX = 11.0f * sc;
        const float trailerColOffset = 104.0f * sc;
        PushFontSafe(s_fonts.small ? s_fonts.small : s_fonts.body);
        dl->AddText(ImVec2(std::round(curX + padX), std::round(p.y + 6.0f * sc)), ToU32(kColTextMuted, 0.88f),
                    Tr(StrId::TelSurface, lang));
        dl->AddText(ImVec2(std::round(curX + padX + trailerColOffset), std::round(p.y + 6.0f * sc)), ToU32(kColTextMuted, 0.88f),
                    Tr(StrId::TelTrailer, lang));
        if (snap.r1ClutchHeld) {
            const char* r1Lbl = "R1";
            const ImVec2 rSz = ImGui::CalcTextSize(r1Lbl);
            const float bx = curX + w - rSz.x - 14.0f * sc;
            dl->AddRectFilled(ImVec2(bx - 5.0f * sc, p.y + 4.0f * sc),
                              ImVec2(bx + rSz.x + 5.0f * sc, p.y + 20.0f * sc),
                              ToU32(kColCyan, 0.22f), 4.0f * sc);
            dl->AddText(ImVec2(std::round(bx), std::round(p.y + 5.0f * sc)), ToU32(kColCyan), r1Lbl);
        }
        ImGui::PopFont();

        PushFontSafe(s_fonts.semi ? s_fonts.semi : s_fonts.body);
        const std::string surfText = snap.activeSurfaceName.empty() ? "asphalt" : snap.activeSurfaceName;
        dl->AddText(ImVec2(std::round(curX + padX), std::round(p.y + 28.0f * sc)), ToU32(kColTextPrimary), surfText.c_str());

        const char* trText = Tr(snap.trailerAttached ? StrId::TrailerAttached : StrId::TrailerDetached, lang);
        dl->AddText(ImVec2(std::round(curX + padX + trailerColOffset), std::round(p.y + 28.0f * sc)),
                    ToU32(snap.trailerAttached ? kColGreen : kColTextMuted), trText);
        ImGui::PopFont();
    }

    // Active Test Preview Strip when user presses a Try button
    if (snap.activeTest != TestEffectType::None) {
        const float subY = p.y + mainRowH;
        dl->AddLine(ImVec2(p.x, subY), ImVec2(p.x + availW, subY), ToU32(kColAmber, 0.35f), 1.0f);
        dl->AddRectFilled(ImVec2(p.x, subY + 1.0f), ImVec2(p.x + availW, p.y + deckH),
                          ToU32(ImVec4(0.24f, 0.17f, 0.05f, 0.50f)));
        const char* hint = "";
        if (snap.activeTest == TestEffectType::GearShift) hint = Tr(StrId::GearShiftTestHint, lang);
        else if (snap.activeTest == TestEffectType::TwoStagePedals) hint = Tr(StrId::TwoStageTestHint, lang);

        char msg[256];
        std::snprintf(msg, sizeof(msg), Tr(StrId::TestBannerFmt, lang), snap.testRemainingSec, hint);
        PushFontSafe(s_fonts.small ? s_fonts.small : s_fonts.body);
        dl->AddText(ImVec2(std::round(p.x + 12.0f * sc), std::round(subY + 5.0f * sc)), ToU32(kColAmber), msg);
        ImGui::PopFont();
    }

    ImGui::Dummy(ImVec2(availW, deckH));
}

void RenderUnderlineTabBar(Language lang, float sc) {
    const StrId tabIds[7] = {
        StrId::TabTriggers,
        StrId::TabShifterEngine,
        StrId::TabRoadCabinAudio,
        StrId::TabLeds,
        StrId::TabColorStudio,
        StrId::TabSetup,
        StrId::TabShortcuts
    };

    const float barH = 34.0f * sc;
    const ImVec2 basePos = ImGui::GetCursorScreenPos();
    const float fullW = ImGui::GetContentRegionAvail().x;
    ImDrawList* dl = ImGui::GetWindowDrawList();

    float curX = basePos.x;
    PushFontSafe(s_fonts.semi ? s_fonts.semi : s_fonts.body);
    for (int i = 0; i < 7; ++i) {
        const char* label = Tr(tabIds[i], lang);
        const ImVec2 tSz = ImGui::CalcTextSize(label);
        const float itemW = tSz.x + 18.0f * sc;

        ImGui::SetCursorScreenPos(ImVec2(curX, basePos.y));
        char btnId[24];
        std::snprintf(btnId, sizeof(btnId), "##tab_%d", i);
        ImGui::InvisibleButton(btnId, ImVec2(itemW, barH));

        const bool hovered = ImGui::IsItemHovered();
        const bool isActive = (s_activeTab == i);
        if (ImGui::IsItemClicked()) {
            s_activeTab = i;
        }

        const ImVec4 txtCol = isActive ? kColTextPrimary : (hovered ? kColTextPrimary : kColTextMuted);
        dl->AddText(ImVec2(std::round(curX + 9.0f * sc), std::round(basePos.y + (barH - tSz.y) * 0.45f)), ToU32(txtCol), label);

        if (isActive) {
            dl->AddRectFilled(
                ImVec2(curX + 5.0f * sc, basePos.y + barH - 2.0f * sc),
                ImVec2(curX + itemW - 5.0f * sc, basePos.y + barH),
                ToU32(kColCyan), 1.0f);
        }
        curX += itemW + 3.0f * sc;
    }
    ImGui::PopFont();

    dl->AddLine(ImVec2(basePos.x, basePos.y + barH), ImVec2(basePos.x + fullW, basePos.y + barH),
                ToU32(kColHairline, 0.95f), 1.0f);

    ImGui::SetCursorScreenPos(ImVec2(basePos.x, basePos.y + barH + 10.0f * sc));
}

void DrawLiveLevelMeter(const char* label, float value01, const ImVec4& fillCol, float sc) {
    const float availW = ImGui::GetContentRegionAvail().x;
    PushFontSafe(s_fonts.small ? s_fonts.small : s_fonts.body);
    ImGui::TextColored(kColTextMuted, "%s", label);
    ImGui::SameLine();
    char pct[16];
    std::snprintf(pct, sizeof(pct), "%.0f%%", std::clamp(value01, 0.0f, 1.0f) * 100.0f);
    const float pW = ImGui::CalcTextSize(pct).x;
    ImGui::SetCursorPosX(ImGui::GetWindowContentRegionMax().x - pW);
    ImGui::TextColored(kColTextPrimary, "%s", pct);
    ImGui::PopFont();

    const ImVec2 pos = ImGui::GetCursorScreenPos();
    const float h = 5.0f * sc;
    ImDrawList* dl = ImGui::GetWindowDrawList();
    dl->AddRectFilled(pos, ImVec2(pos.x + availW, pos.y + h), ToU32(kColBgElevated), h * 0.5f);
    const float cl = std::clamp(value01, 0.0f, 1.0f);
    if (cl > 0.01f) {
        dl->AddRectFilled(pos, ImVec2(pos.x + availW * cl, pos.y + h), ToU32(fillCol), h * 0.5f);
    }
    ImGui::Dummy(ImVec2(availW, h + 6.0f * sc));
}

ImVec4 LedRgbToVec4(LedColorRgb c, float alpha = 1.0f) {
    return ImVec4(static_cast<float>(c.r) / 255.0f,
                  static_cast<float>(c.g) / 255.0f,
                  static_cast<float>(c.b) / 255.0f,
                  alpha);
}

StrId LedRoleLabelId(LedColorRole role) {
    switch (role) {
        case LedColorRole::RpmLow:        return StrId::LedRoleRpmLow;
        case LedColorRole::RpmMid:        return StrId::LedRoleRpmMid;
        case LedColorRole::RpmHigh:       return StrId::LedRoleRpmHigh;
        case LedColorRole::RpmRedline:    return StrId::LedRoleRpmRedline;
        case LedColorRole::Blinker:       return StrId::LedRoleBlinker;
        case LedColorRole::SpeedLimit:    return StrId::LedRoleSpeedLimit;
        case LedColorRole::FinePrimary:   return StrId::LedRoleFinePrimary;
        case LedColorRole::FineSecondary: return StrId::LedRoleFineSecondary;
        case LedColorRole::Sleep:         return StrId::LedRoleSleep;
        case LedColorRole::Refuel:        return StrId::LedRoleRefuel;
        case LedColorRole::Tollgate:      return StrId::LedRoleTollgate;
        case LedColorRole::FerryTrain:    return StrId::LedRoleFerryTrain;
        case LedColorRole::JobDelivered:  return StrId::LedRoleJobDelivered;
        case LedColorRole::JobCancelled:  return StrId::LedRoleJobCancelled;
        default:                          return StrId::LedRoleRpmLow;
    }
}

void SyncHexBuffer(LedColorRole role, LedColorRgb color) {
    const std::string hex = LedColorToHex(color);
    std::snprintf(s_hexInputBuf, sizeof(s_hexInputBuf), "%s", hex.c_str());
    s_hexSyncedRole = role;
    s_hexSyncedColor = color;
}

void RenderLedTelemetryVisualizer(const RuntimeSnapshot& snap, const AppSettings& cfg, Language lang, float colW, float sc) {
    BeginStudioPanel("PanelLedPreview", StrId::CardLedPreview, colW);

    const float availW = ImGui::GetContentRegionAvail().x;
    const float padH = 112.0f * sc;
    const ImVec2 pos = ImGui::GetCursorScreenPos();
    ImDrawList* dl = ImGui::GetWindowDrawList();

    // Minimalist DualSense Touchpad + Lightbar + 5 Player Fuel LED vector outline
    dl->AddRectFilled(pos, ImVec2(pos.x + availW, pos.y + padH), ToU32(kColBgCanvas, 0.90f), 8.0f * sc);
    dl->AddRect(pos, ImVec2(pos.x + availW, pos.y + padH), ToU32(kColHairline), 8.0f * sc, 0, 1.0f);

    // Determine live lightbar preview color matching user's configured LedColorScheme
    ImVec4 barCol = kColCyan;
    if (!cfg.masterEnable || !cfg.enableLeds) {
        barCol = ImVec4(0.16f, 0.20f, 0.28f, 1.0f);
    } else if (snap.refuelingActive || snap.activeTest == TestEffectType::Refuel) {
        barCol = LedRgbToVec4(cfg.ledColors.refuel);
    } else if (snap.telemetryConnected) {
        if (snap.speedLimitKmh > 1.0f && snap.speedKmh > snap.speedLimitKmh + 2.0f && cfg.enableSpeedLimitAlert) {
            barCol = LedRgbToVec4(cfg.ledColors.speedLimit);
        } else if (snap.engineRpm <= 1000.0f) {
            barCol = LedRgbToVec4(cfg.ledColors.rpmLow);
        } else if (snap.engineRpm <= 2000.0f) {
            barCol = LedRgbToVec4(cfg.ledColors.rpmMid);
        } else if (snap.engineRpm <= 2600.0f) {
            barCol = LedRgbToVec4(cfg.ledColors.rpmHigh);
        } else {
            barCol = LedRgbToVec4(cfg.ledColors.rpmRedline);
        }
    }

    const float br = std::clamp(cfg.lightbarBrightness / 100.0f, 0.18f, 1.0f);
    const ImVec4 glowCol(barCol.x, barCol.y, barCol.z, (cfg.enableLeds && cfg.masterEnable) ? (0.35f + 0.65f * br) : 0.20f);

    const float tpW = 190.0f * sc;
    const float tpH = 68.0f * sc;
    const float tpX = pos.x + (availW - tpW) * 0.5f;
    const float tpY = pos.y + 18.0f * sc;

    // Subtle soft glow + crisp touchpad trapezoid-ish outline
    dl->AddRectFilled(ImVec2(tpX - 2.0f * sc, tpY - 1.0f * sc),
                      ImVec2(tpX + tpW + 2.0f * sc, tpY + tpH + 1.0f * sc),
                      ToU32(kColBgElevated, 0.90f), 10.0f * sc);
    // Left & Right DualSense Lightbar strips flanking the touchpad
    dl->AddRectFilled(ImVec2(tpX - 4.0f * sc, tpY + 6.0f * sc),
                      ImVec2(tpX - 1.0f * sc, tpY + tpH - 6.0f * sc),
                      ToU32(glowCol), 2.0f * sc);
    dl->AddRectFilled(ImVec2(tpX + tpW + 1.0f * sc, tpY + 6.0f * sc),
                      ImVec2(tpX + tpW + 4.0f * sc, tpY + tpH - 6.0f * sc),
                      ToU32(glowCol), 2.0f * sc);
    dl->AddRect(ImVec2(tpX, tpY), ImVec2(tpX + tpW, tpY + tpH), ToU32(glowCol, 0.85f), 9.0f * sc, 0, 1.4f * sc);

    // 5 Player Fuel LEDs centered along bottom of touchpad
    const int litCount = cfg.enableLeds && cfg.masterEnable
                             ? (snap.telemetryConnected ? std::clamp(static_cast<int>(std::ceil(snap.fuelPercent / 20.0f)), 0, 5) : 3)
                             : 0;
    const float ledSpacing = 12.0f * sc;
    const float ledStartX = tpX + tpW * 0.5f - (2.0f * ledSpacing);
    const float ledY = tpY + tpH - 11.0f * sc;
    for (int i = 0; i < 5; ++i) {
        const bool on = (i < litCount);
        dl->AddCircleFilled(ImVec2(ledStartX + i * ledSpacing, ledY),
                            (on ? 2.4f : 1.7f) * sc,
                            ToU32(on ? kColTextPrimary : kColTextDim, on ? 0.95f : 0.35f), 12);
    }

    // Center DualSense Mic Warning LED dot below touchpad
    const float micY = tpY + tpH + 10.0f * sc;
    const bool micOn = (cfg.enableMicWarnings && cfg.masterEnable && snap.criticalWarningActive);
    dl->AddRectFilled(ImVec2(pos.x + availW * 0.5f - 8.0f * sc, micY),
                      ImVec2(pos.x + availW * 0.5f + 8.0f * sc, micY + 3.0f * sc),
                      ToU32(micOn ? kColAmber : kColTextDim, micOn ? 1.0f : 0.40f), 1.5f);

    ImGui::Dummy(ImVec2(availW, padH + 6.0f * sc));

    PushFontSafe(s_fonts.small ? s_fonts.small : s_fonts.body);
    ImGui::TextColored(kColTextMuted, "%s", Tr(StrId::LedBandLegendTitle, lang));
    const ImVec4 bandCols[4] = {
        LedRgbToVec4(cfg.ledColors.rpmLow),
        LedRgbToVec4(cfg.ledColors.rpmMid),
        LedRgbToVec4(cfg.ledColors.rpmHigh),
        LedRgbToVec4(cfg.ledColors.rpmRedline)
    };
    const char* bandLabels[4] = {"0-1000", "1000-2000", "2000-2600", "2600+"};
    for (int b = 0; b < 4; ++b) {
        if (b > 0) ImGui::SameLine(0.0f, 14.0f * sc);
        const ImVec2 cp = ImGui::GetCursorScreenPos();
        dl->AddCircleFilled(ImVec2(cp.x + 4.0f * sc, cp.y + 7.0f * sc), 3.5f * sc, ToU32(bandCols[b]));
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 11.0f * sc);
        ImGui::TextColored(kColTextMuted, "%s", bandLabels[b]);
    }
    ImGui::PopFont();

    DrawHorizontalHairline(6.0f * sc, 6.0f * sc, 0.50f);
    const float customBtnW = std::min(availW, 240.0f * sc);
    if (DrawHairlineTryBtn("##open_color_studio", Tr(StrId::OpenColorStudioBtn, lang), customBtnW, 25.0f * sc, true)) {
        s_activeTab = 4;
    }

    EndStudioPanel();
}

void RenderTriggersTab(ControlRowContext& ctx, AppSettings& cfg, float colW, float sc) {
    // Balanced 2-Column Studio Grid: Braking & Safety (Left) | Throttle & Two-Stage (Right)
    ImGui::BeginGroup();
    BeginStudioPanel("CardBraking", StrId::CardBrakingSafety, colW);
    DrawSliderControlRow(ctx, "brk", StrId::FeatBrake, StrId::TipFeatBrake, cfg.enableBrake, cfg.brakeStiffness, TestEffectType::BrakeStiffness);
    DrawSliderControlRow(ctx, "abs", StrId::FeatAbs, StrId::TipFeatAbs, cfg.enableAbs, cfg.absIntensity, TestEffectType::AbsIntensity);
    DrawSliderControlRow(ctx, "engoff", StrId::FeatEngineOffBrake, StrId::TipFeatEngineOffBrake, cfg.enableEngineOffBrake, cfg.engineOffBrakeStiffness, TestEffectType::EngineOffBrake);
    DrawSliderControlRow(ctx, "park", StrId::FeatParkBrake, StrId::TipFeatParkBrake, cfg.enableParkBrake, cfg.parkBrakeIntensity, TestEffectType::ParkBrake);
    DrawToggleRow(ctx, "air", StrId::FeatAirPressure, StrId::TipFeatAirPressure, cfg.enableAirPressure);
    DrawToggleRow(ctx, "brktmp", StrId::FeatBrakeTemp, StrId::TipFeatBrakeTemp, cfg.enableBrakeTemp);
    DrawToggleRow(ctx, "idlesleep", StrId::FeatIdleTriggerSleep, StrId::TipFeatIdleTriggerSleep, cfg.enableIdleTriggerSleep, TestEffectType::None, false);
    EndStudioPanel();
    ImGui::EndGroup();

    ImGui::SameLine(0.0f, 12.0f * sc);

    ImGui::BeginGroup();
    BeginStudioPanel("CardThrottle", StrId::CardThrottleTraction, colW);
    DrawSliderControlRow(ctx, "thr", StrId::FeatThrottle, StrId::TipFeatThrottle, cfg.enableThrottle, cfg.throttleResistance, TestEffectType::ThrottleResistance);
    DrawSliderControlRow(ctx, "hill", StrId::FeatHillStrain, StrId::TipFeatHillStrain, cfg.enableHillStrain, cfg.hillStrainIntensity, TestEffectType::HillStrain);
    DrawSliderControlRow(ctx, "spin", StrId::FeatWheelspin, StrId::TipFeatWheelspin, cfg.enableWheelspin, cfg.wheelspinIntensity, TestEffectType::Wheelspin);
    DrawToggleRow(ctx, "cc", StrId::FeatCruiseControl, StrId::TipFeatCruiseControl, cfg.enableCruiseControl, TestEffectType::None, false);
    EndStudioPanel();

    BeginStudioPanel("CardTwoStage", StrId::CardTwoStage, colW);
    DrawToggleRow(ctx, "twostg", StrId::FeatTwoStagePedals, StrId::TipFeatTwoStagePedals, cfg.enableTwoStagePedals, TestEffectType::TwoStagePedals);
    DrawSubSliderRow(ctx, "twostg_stiff", StrId::LabelTwoStageStiffness, StrId::TipSliderTwoStage, cfg.enableTwoStagePedals, cfg.twoStageStiffness, 0.0f, 100.0f, 0.0f);
    DrawSubSliderRow(ctx, "twostg_split", StrId::LabelTwoStageSplit, StrId::TipSliderTwoStageSplit, cfg.enableTwoStagePedals, cfg.twoStageSplitPct, 20.0f, 90.0f, 10.0f, false);
    EndStudioPanel();
    ImGui::EndGroup();
}

void RenderShifterEngineTab(ControlRowContext& ctx, const RuntimeSnapshot& snap, AppSettings& cfg, float colW, float sc) {
    ImGui::BeginGroup();
    BeginStudioPanel("CardShifter", StrId::CardSequentialShifter, colW);
    DrawSliderControlRow(ctx, "shift", StrId::FeatClutchShift, StrId::TipFeatClutchShift, cfg.enableShift, cfg.shiftIntensity, TestEffectType::GearShift);

    ImGui::BeginDisabled(!cfg.enableShift);
    ImGui::TextColored(cfg.enableShift ? kColTextPrimary : kColTextDim, "%s", Tr(StrId::LabelShiftUpSteps, ctx.lang));
    DrawHelpDot(Tr(StrId::TipShiftUpSteps, ctx.lang), sc);

    const float rightEdge = ImGui::GetWindowContentRegionMax().x;
    const float btnW = 34.0f * sc;
    const float groupW = btnW * 3.0f + 10.0f * sc;
    ImGui::SameLine();
    ImGui::SetCursorPosX(rightEdge - groupW);

    for (int stepOpt = 1; stepOpt <= 3; ++stepOpt) {
        if (stepOpt > 1) ImGui::SameLine(0.0f, 5.0f * sc);
        const bool activeOpt = (cfg.shiftUpSteps == stepOpt);
        ImGui::PushStyleColor(ImGuiCol_Button, activeOpt ? kColCyanDim : kColBgPanel);
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, kColBgElevated);
        ImGui::PushStyleColor(ImGuiCol_Border, activeOpt ? kColCyan : kColHairline);
        ImGui::PushStyleColor(ImGuiCol_Text, activeOpt ? kColCyan : kColTextPrimary);
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(0.0f, 2.0f * sc));
        char btnLbl[20];
        std::snprintf(btnLbl, sizeof(btnLbl), "%d##step%d", stepOpt, stepOpt);
        if (ImGui::Button(btnLbl, ImVec2(btnW, 22.0f * sc))) {
            cfg.shiftUpSteps = stepOpt;
            ctx.changed = true;
            ctx.flushImmediate = true;
        }
        ImGui::PopStyleVar();
        ImGui::PopStyleColor(4);
    }
    ImGui::EndDisabled();

    DrawHorizontalHairline(5.0f * sc, 5.0f * sc, 0.42f);
    DrawToggleRow(ctx, "l1single", StrId::FeatL1SingleStep, StrId::TipFeatL1SingleStep, cfg.enableL1SingleStep);
    DrawToggleRow(ctx, "ctrlmacro", StrId::FeatControllerMacros, StrId::TipFeatControllerMacros, cfg.enableControllerMacros, TestEffectType::None, false);
    EndStudioPanel();
    ImGui::EndGroup();

    ImGui::SameLine(0.0f, 12.0f * sc);

    ImGui::BeginGroup();
    BeginStudioPanel("CardEngine", StrId::CardEngineStarter, colW);
    DrawSliderControlRow(ctx, "eng", StrId::FeatEngineHum, StrId::TipFeatEngineHum, cfg.enableEngine, cfg.engineIntensity, TestEffectType::EngineHum);
    DrawSliderControlRow(ctx, "start", StrId::FeatStarter, StrId::TipFeatStarter, cfg.enableStarter, cfg.starterIntensity, TestEffectType::StarterCrank);
    DrawSliderControlRow(ctx, "hirpm", StrId::FeatHighRpm, StrId::TipFeatHighRpm, cfg.enableHighRpm, cfg.highRpmIntensity, TestEffectType::HighRpmChop, 0.0f, 100.0f, 0.0f, false);
    EndStudioPanel();

    BeginStudioPanel("CardDrivetrainLive", StrId::CardDrivetrainLive, colW);
    DrawLiveLevelMeter(Tr(StrId::ActuatorLeftLabel, ctx.lang), static_cast<float>(snap.outLeftRumble) / 255.0f, kColCyan, sc);
    DrawLiveLevelMeter(Tr(StrId::ActuatorRightLabel, ctx.lang), static_cast<float>(snap.outRightRumble) / 255.0f, kColGreen, sc);
    PushFontSafe(s_fonts.small ? s_fonts.small : s_fonts.body);
    ImGui::TextColored(kColTextMuted, "%s: %s", Tr(StrId::TelClutch, ctx.lang),
                       Tr(snap.r1ClutchHeld ? StrId::R1Held : StrId::R1Free, ctx.lang));
    ImGui::PopFont();
    EndStudioPanel();
    ImGui::EndGroup();
}

void RenderRoadCabinAudioTab(ControlRowContext& ctx, const RuntimeSnapshot& snap, AppSettings& cfg, float colW, float sc) {
    ImGui::BeginGroup();
    BeginStudioPanel("CardRoad", StrId::CardRoadChassis, colW);
    DrawSliderControlRow(ctx, "surf", StrId::FeatSurface, StrId::TipFeatSurface, cfg.enableSurface, cfg.surfaceIntensity, TestEffectType::SurfaceRumble);
    DrawSliderControlRow(ctx, "bumps", StrId::FeatRoadBumps, StrId::TipFeatRoadBumps, cfg.enableRoadBumps, cfg.roadBumpIntensity, TestEffectType::RoadBumps);
    DrawSliderControlRow(ctx, "trailer", StrId::FeatTrailer, StrId::TipFeatTrailer, cfg.enableTrailer, cfg.trailerIntensity, TestEffectType::TrailerCoupling);
    DrawSliderControlRow(ctx, "crash", StrId::FeatCrash, StrId::TipFeatCrash, cfg.enableCrash, cfg.crashIntensity, TestEffectType::CrashImpact, 0.0f, 100.0f, 0.0f, false);
    EndStudioPanel();
    ImGui::EndGroup();

    ImGui::SameLine(0.0f, 12.0f * sc);

    ImGui::BeginGroup();
    BeginStudioPanel("CardCabin", StrId::CardCabinAux, colW);
    DrawSliderControlRow(ctx, "refuel", StrId::FeatRefuel, StrId::TipFeatRefuel, cfg.enableRefuel, cfg.refuelIntensity, TestEffectType::Refuel);
    DrawSliderControlRow(ctx, "blink", StrId::FeatBlinker, StrId::TipFeatBlinker, cfg.enableBlinker, cfg.blinkerIntensity, TestEffectType::Blinker, 0.0f, 100.0f, 0.0f, false);
    EndStudioPanel();

    BeginStudioPanel("CardAudioOut", StrId::CardAudioOutput, colW);
    ImGui::TextColored(kColTextMuted, "%s", Tr(StrId::OutputModeLabel, ctx.lang));
    DrawHelpDot(Tr(StrId::TipOutputMode, ctx.lang), sc);

    const float testBtnW = CalcSmallBtnWidth(Tr(StrId::UsbAudioTestBtn, ctx.lang), 92.0f * sc, 18.0f * sc);
    const float comboW = std::max(140.0f, ImGui::GetContentRegionAvail().x - testBtnW - 8.0f * sc);
    ImGui::PushStyleColor(ImGuiCol_FrameBg, kColBgCanvas);
    ImGui::PushStyleColor(ImGuiCol_Border, kColHairline);
    ImGui::PushItemWidth(comboW);
    const char* modeItems[2] = {
        Tr(StrId::OutputModeHid, ctx.lang),
        Tr(StrId::OutputModeUsbAudio, ctx.lang)
    };
    int modeIdx = (cfg.outputMode == HapticOutputMode::UsbAudio) ? 1 : 0;
    if (ImGui::Combo("##OutputModeCombo", &modeIdx, modeItems, 2)) {
        cfg.outputMode = (modeIdx == 1) ? HapticOutputMode::UsbAudio : HapticOutputMode::Hid;
        ctx.changed = true;
        ctx.flushImmediate = true;
    }
    ImGui::PopItemWidth();
    ImGui::PopStyleColor(2);

    ImGui::SameLine(0.0f, 8.0f * sc);
    if (DrawHairlineTryBtn("##ch34test", Tr(StrId::UsbAudioTestBtn, ctx.lang), testBtnW, ImGui::GetFrameHeight(), true)) {
        HapticEngine::Instance().TriggerTestEffect(TestEffectType::UsbAudioCh34Test);
    }
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal)) {
        ShowTooltipCard(Tr(StrId::TipUsbAudioTest, ctx.lang));
    }

    DrawHorizontalHairline(7.0f * sc, 7.0f * sc, 0.55f);
    DrawSliderControlRow(ctx, "audiosync", StrId::FeatAudioSync, StrId::TipFeatAudioSync,
                         cfg.enableAudioSync, cfg.audioSyncStrength, TestEffectType::AudioSyncPreview);

    DrawLiveLevelMeter(Tr(StrId::AudioBassLabel, ctx.lang), snap.audio.lowBand01, kColCyan, sc);
    DrawLiveLevelMeter(Tr(StrId::AudioTextureLabel, ctx.lang), snap.audio.midBand01, kColGreen, sc);

    PushFontSafe(s_fonts.small ? s_fonts.small : s_fonts.body);
    if (cfg.enableAudioSync && snap.audio.captureReady) {
        ImGui::TextColored(kColGreen, Tr(StrId::AudioSyncDiagOn, ctx.lang),
                           snap.audio.lowBand01 * 100.0f, snap.audio.midBand01 * 100.0f);
    } else {
        ImGui::TextColored(kColTextMuted, "%s", Tr(StrId::AudioSyncDiagOff, ctx.lang));
    }
    ImGui::PopFont();
    EndStudioPanel();
    ImGui::EndGroup();
}

void RenderLedsTab(ControlRowContext& ctx, const RuntimeSnapshot& snap, AppSettings& cfg, float colW, float sc) {
    ImGui::BeginGroup();
    BeginStudioPanel("CardLeds", StrId::CardLedsAlerts, colW);
    DrawSliderControlRow(ctx, "leds", StrId::FeatLeds, StrId::TipFeatLeds, cfg.enableLeds, cfg.lightbarBrightness, TestEffectType::LightbarSweep);
    DrawToggleRow(ctx, "spdlim", StrId::FeatSpeedLimitAlert, StrId::TipFeatSpeedLimitAlert, cfg.enableSpeedLimitAlert);
    DrawToggleRow(ctx, "notif", StrId::FeatNotificationLeds, StrId::TipFeatNotificationLeds, cfg.enableNotificationLeds);
    DrawToggleRow(ctx, "micwarn", StrId::FeatMicWarnings, StrId::TipFeatMicWarnings, cfg.enableMicWarnings, TestEffectType::None, false);
    EndStudioPanel();
    ImGui::EndGroup();

    ImGui::SameLine(0.0f, 12.0f * sc);

    ImGui::BeginGroup();
    RenderLedTelemetryVisualizer(snap, cfg, ctx.lang, colW, sc);
    ImGui::EndGroup();
}

void RenderColorStudioTab(ControlRowContext& ctx, AppSettings& cfg, float colW, float sc) {
    const Language lang = ctx.lang;

    const LedColorRole driveRoles[5] = {
        LedColorRole::RpmLow,
        LedColorRole::RpmMid,
        LedColorRole::RpmHigh,
        LedColorRole::RpmRedline,
        LedColorRole::Blinker
    };
    const LedColorRole eventRoles[9] = {
        LedColorRole::SpeedLimit,
        LedColorRole::FinePrimary,
        LedColorRole::FineSecondary,
        LedColorRole::Sleep,
        LedColorRole::Refuel,
        LedColorRole::Tollgate,
        LedColorRole::FerryTrain,
        LedColorRole::JobDelivered,
        LedColorRole::JobCancelled
    };

    bool anyColorModified = false;
    for (int i = 0; i < static_cast<int>(LedColorRole::Count); ++i) {
        if (!IsLedColorDefault(cfg.ledColors, static_cast<LedColorRole>(i))) {
            anyColorModified = true;
            break;
        }
    }

    auto drawColorRow = [&](LedColorRole role, bool drawDivider) {
        ImDrawList* dl = ImGui::GetWindowDrawList();
        const int idx = static_cast<int>(role);
        ImGui::PushID(idx);

        const LedColorRgb col = GetLedColor(cfg.ledColors, role);
        const bool isDefault = IsLedColorDefault(cfg.ledColors, role);
        const bool isSelected = (s_selectedColorRole == role);

        const float rowH = 26.0f * sc;
        const float availW = ImGui::GetContentRegionAvail().x;
        const float swW = 22.0f * sc;
        const float swH = 14.0f * sc;
        const float hexW = 62.0f * sc;
        const float tryW = CalcSmallBtnWidth(Tr(StrId::TryBtn, lang), 48.0f * sc, 16.0f * sc);
        const float rstW = CalcSmallBtnWidth(Tr(StrId::ResetSingleColorBtn, lang), 62.0f * sc, 16.0f * sc);
        const float gap = 6.0f * sc;
        const float labelColW = std::max(140.0f, availW - swW - hexW - tryW - rstW - gap * 4.0f);
        const float selectW = labelColW + gap + swW + 4.0f * sc;

        const ImVec2 rowPos = ImGui::GetCursorScreenPos();
        if (isSelected) {
            dl->AddRectFilled(
                ImVec2(rowPos.x - 4.0f * sc, rowPos.y - 1.0f * sc),
                ImVec2(rowPos.x + availW + 4.0f * sc, rowPos.y + rowH + 1.0f * sc),
                ToU32(kColCyanDim, 0.32f), 5.0f * sc);
            dl->AddRect(
                ImVec2(rowPos.x - 4.0f * sc, rowPos.y - 1.0f * sc),
                ImVec2(rowPos.x + availW + 4.0f * sc, rowPos.y + rowH + 1.0f * sc),
                ToU32(kColCyan, 0.55f), 5.0f * sc, 0, 1.0f);
        }

        ImGui::InvisibleButton("##selrow", ImVec2(selectW, rowH));
        const bool rowHovered = ImGui::IsItemHovered();
        if (ImGui::IsItemClicked()) {
            s_selectedColorRole = role;
            SyncHexBuffer(role, col);
        }
        if (rowHovered && !isSelected) {
            dl->AddRectFilled(
                ImVec2(rowPos.x - 4.0f * sc, rowPos.y - 1.0f * sc),
                ImVec2(rowPos.x + selectW, rowPos.y + rowH + 1.0f * sc),
                ToU32(kColBgElevated, 0.65f), 4.0f * sc);
        }

        // Role Name / Purpose clearly on the LEFT of its Color Box
        const char* roleName = Tr(LedRoleLabelId(role), lang);
        const ImVec2 nameSz = ImGui::CalcTextSize(roleName);
        dl->AddText(ImVec2(std::round(rowPos.x + 6.0f * sc),
                           std::round(rowPos.y + (rowH - nameSz.y) * 0.5f)),
                    ToU32(kColTextPrimary, isSelected ? 1.0f : 0.90f),
                    roleName);

        // Color Swatch Box immediately to the RIGHT of the description
        const float swX = rowPos.x + labelColW + gap;
        const float swY = rowPos.y + (rowH - swH) * 0.5f;
        dl->AddRectFilled(ImVec2(swX, swY), ImVec2(swX + swW, swY + swH),
                          ToU32(LedRgbToVec4(col)), 3.0f * sc);
        dl->AddRect(ImVec2(swX, swY), ImVec2(swX + swW, swY + swH),
                    ToU32(isSelected ? kColCyan : kColTextPrimary, isSelected ? 0.95f : 0.40f), 3.0f * sc, 0, 1.0f);

        // Hex label
        const std::string hexStr = LedColorToHex(col);
        PushFontSafe(s_fonts.mono ? s_fonts.mono : s_fonts.body);
        const ImVec2 hSz = ImGui::CalcTextSize(hexStr.c_str());
        const float hexX = swX + swW + gap;
        dl->AddText(ImVec2(std::round(hexX), std::round(rowPos.y + (rowH - hSz.y) * 0.5f)),
                    ToU32(isSelected ? kColCyan : kColTextMuted, 0.92f), hexStr.c_str());
        ImGui::PopFont();

        // Try button (animated preview on physical DualSense)
        const float btnH = 21.0f * sc;
        const float btnY = rowPos.y + (rowH - btnH) * 0.5f;
        ImGui::SetCursorScreenPos(ImVec2(hexX + hexW + gap, btnY));
        if (DrawHairlineTryBtn("##trycol", Tr(StrId::TryBtn, lang), tryW, btnH, true)) {
            s_selectedColorRole = role;
            SyncHexBuffer(role, col);
            HapticEngine::Instance().TriggerColorPreview(role, false);
        }

        // Per-color Default Reset button (active only if modified from factory default)
        ImGui::SetCursorScreenPos(ImVec2(hexX + hexW + gap + tryW + gap, btnY));
        if (DrawHairlineTryBtn("##rstcol", Tr(StrId::ResetSingleColorBtn, lang), rstW, btnH, !isDefault)) {
            ResetLedColorToDefault(cfg.ledColors, role);
            s_selectedColorRole = role;
            const LedColorRgb defCol = GetLedColor(cfg.ledColors, role);
            SyncHexBuffer(role, defCol);
            ctx.changed = true;
            ctx.flushImmediate = true;
            HapticEngine::Instance().TriggerColorPreview(role, true);
        }

        ImGui::SetCursorScreenPos(ImVec2(rowPos.x, rowPos.y + rowH));
        ImGui::Dummy(ImVec2(availW, 1.0f * sc));
        if (drawDivider) {
            DrawHorizontalHairline(2.0f * sc, 2.0f * sc, 0.36f);
        } else {
            ImGui::Dummy(ImVec2(0.0f, 1.0f * sc));
        }

        ImGui::PopID();
    };

    // --- LEFT COLUMN: Complete Color Map (Description on Left + Color Swatch + Hex + Try + Per-Color Reset) ---
    ImGui::BeginGroup();
    BeginStudioPanel("CardColorList", StrId::CardColorPaletteList, colW);

    PushFontSafe(s_fonts.small ? s_fonts.small : s_fonts.body);
    ImGui::TextColored(kColCyan, "%s", Tr(StrId::ColorSectionDriveRpm, lang));
    ImGui::SameLine();
    const float rstAllW = CalcSmallBtnWidth(Tr(StrId::ResetAllColorsBtn, lang), 130.0f * sc, 18.0f * sc);
    ImGui::SetCursorPosX(ImGui::GetWindowContentRegionMax().x - rstAllW);
    if (DrawHairlineTryBtn("##reset_all_colors", Tr(StrId::ResetAllColorsBtn, lang), rstAllW, 21.0f * sc, anyColorModified)) {
        cfg.ledColors = LedColorScheme{};
        SyncHexBuffer(s_selectedColorRole, GetLedColor(cfg.ledColors, s_selectedColorRole));
        ctx.changed = true;
        ctx.flushImmediate = true;
        HapticEngine::Instance().TriggerColorPreview(s_selectedColorRole, true);
    }
    ImGui::PopFont();
    ImGui::Dummy(ImVec2(0.0f, 3.0f * sc));

    for (int i = 0; i < 5; ++i) {
        drawColorRow(driveRoles[i], i < 4);
    }

    DrawHorizontalHairline(5.0f * sc, 6.0f * sc, 0.60f);
    PushFontSafe(s_fonts.small ? s_fonts.small : s_fonts.body);
    ImGui::TextColored(kColCyan, "%s", Tr(StrId::ColorSectionEventsAlerts, lang));
    ImGui::PopFont();
    ImGui::Dummy(ImVec2(0.0f, 3.0f * sc));

    for (int i = 0; i < 9; ++i) {
        drawColorRow(eventRoles[i], i < 8);
    }

    EndStudioPanel();
    ImGui::EndGroup();

    ImGui::SameLine(0.0f, 12.0f * sc);

    // --- RIGHT COLUMN: Square-Only Color Picker + Exact Color Code Input (Hex & RGB) ---
    ImGui::BeginGroup();
    {
        BeginStudioPanel("CardColorEditor", StrId::CardColorEditor, colW);
        ImDrawList* dl = ImGui::GetWindowDrawList();

        LedColorRgb activeCol = GetLedColor(cfg.ledColors, s_selectedColorRole);
        const LedColorRgb defCol = GetDefaultLedColor(s_selectedColorRole);
        const bool isDefault = (activeCol == defCol);
        if (s_hexSyncedRole != s_selectedColorRole || s_hexSyncedColor != activeCol) {
            SyncHexBuffer(s_selectedColorRole, activeCol);
        }

        // Active Role Banner + Active vs Default Swatches (labels on left of swatches)
        PushFontSafe(s_fonts.semi ? s_fonts.semi : s_fonts.body);
        ImGui::TextColored(kColTextPrimary, "%s", Tr(LedRoleLabelId(s_selectedColorRole), lang));
        ImGui::PopFont();

        const float rightEdge = ImGui::GetWindowContentRegionMax().x;
        const float tryBtnW = CalcSmallBtnWidth(Tr(StrId::TryBtn, lang), 54.0f * sc, 16.0f * sc);
        const float rstBtnW = CalcSmallBtnWidth(Tr(StrId::ResetSingleColorBtn, lang), 74.0f * sc, 18.0f * sc);
        ImGui::SameLine();
        ImGui::SetCursorPosX(rightEdge - tryBtnW - rstBtnW - 6.0f * sc);
        if (DrawHairlineTryBtn("##ed_try", Tr(StrId::TryBtn, lang), tryBtnW, 22.0f * sc, true)) {
            HapticEngine::Instance().TriggerColorPreview(s_selectedColorRole, false);
        }
        ImGui::SameLine(0.0f, 6.0f * sc);
        if (DrawHairlineTryBtn("##ed_rst", Tr(StrId::ResetSingleColorBtn, lang), rstBtnW, 22.0f * sc, !isDefault)) {
            ResetLedColorToDefault(cfg.ledColors, s_selectedColorRole);
            activeCol = defCol;
            SyncHexBuffer(s_selectedColorRole, activeCol);
            ctx.changed = true;
            ctx.flushImmediate = true;
            HapticEngine::Instance().TriggerColorPreview(s_selectedColorRole, true);
        }

        PushFontSafe(s_fonts.small ? s_fonts.small : s_fonts.body);
        ImGui::TextColored(kColTextMuted, "%s:", Tr(StrId::CurrentLabel, lang));
        ImGui::SameLine(0.0f, 5.0f * sc);
        {
            const ImVec2 swP = ImGui::GetCursorScreenPos();
            dl->AddRectFilled(ImVec2(swP.x, swP.y + 3.0f * sc),
                              ImVec2(swP.x + 14.0f * sc, swP.y + 13.0f * sc),
                              ToU32(LedRgbToVec4(activeCol)), 3.0f * sc);
            ImGui::Dummy(ImVec2(15.0f * sc, 15.0f * sc));
        }
        ImGui::SameLine(0.0f, 4.0f * sc);
        ImGui::TextColored(kColCyan, "%s", LedColorToHex(activeCol).c_str());

        ImGui::SameLine(0.0f, 16.0f * sc);
        ImGui::TextColored(kColTextMuted, "%s:", Tr(StrId::DefaultLabel, lang));
        ImGui::SameLine(0.0f, 5.0f * sc);
        {
            const ImVec2 defSwP = ImGui::GetCursorScreenPos();
            dl->AddRectFilled(ImVec2(defSwP.x, defSwP.y + 3.0f * sc),
                              ImVec2(defSwP.x + 14.0f * sc, defSwP.y + 13.0f * sc),
                              ToU32(LedRgbToVec4(defCol)), 3.0f * sc);
            ImGui::Dummy(ImVec2(15.0f * sc, 15.0f * sc));
        }
        ImGui::SameLine(0.0f, 4.0f * sc);
        ImGui::TextColored(kColTextMuted, "%s", LedColorToHex(defCol).c_str());
        ImGui::PopFont();

        DrawHorizontalHairline(6.0f * sc, 10.0f * sc, 0.55f);

        // Split Editor Body: Left = Square Color Picker (No Triangle), Right = Hex & RGB Code Inputs
        const float pickerColW = 216.0f * sc;
        const float codeColW = std::max(160.0f, ImGui::GetContentRegionAvail().x - pickerColW - 18.0f * sc);

        // Sub-Column A: Square Visual Picker ONLY (ImGuiColorEditFlags_PickerHueBar)
        ImGui::BeginGroup();
        {
            float col3[3] = {
                static_cast<float>(activeCol.r) / 255.0f,
                static_cast<float>(activeCol.g) / 255.0f,
                static_cast<float>(activeCol.b) / 255.0f
            };
            const ImGuiColorEditFlags pickerFlags =
                ImGuiColorEditFlags_NoInputs |
                ImGuiColorEditFlags_NoSidePreview |
                ImGuiColorEditFlags_NoLabel |
                ImGuiColorEditFlags_NoAlpha |
                ImGuiColorEditFlags_PickerHueBar;
            ImGui::PushItemWidth(pickerColW);
            if (ImGui::ColorPicker3("##ManualSquarePicker", col3, pickerFlags)) {
                const LedColorRgb updated{
                    static_cast<uint8_t>(std::clamp(std::lround(col3[0] * 255.0f), 0l, 255l)),
                    static_cast<uint8_t>(std::clamp(std::lround(col3[1] * 255.0f), 0l, 255l)),
                    static_cast<uint8_t>(std::clamp(std::lround(col3[2] * 255.0f), 0l, 255l))
                };
                if (updated != activeCol) {
                    SetLedColor(cfg.ledColors, s_selectedColorRole, updated);
                    activeCol = updated;
                    SyncHexBuffer(s_selectedColorRole, updated);
                    ctx.changed = true;
                    HapticEngine::Instance().TriggerColorPreview(s_selectedColorRole, true);
                }
            }
            if (ImGui::IsItemDeactivatedAfterEdit()) {
                ctx.flushImmediate = true;
            }
            ImGui::PopItemWidth();
        }
        ImGui::EndGroup();

        ImGui::SameLine(0.0f, 18.0f * sc);

        // Sub-Column B: Color Code Entry (HEX + R/G/B)
        ImGui::BeginGroup();
        {
            PushFontSafe(s_fonts.small ? s_fonts.small : s_fonts.body);
            ImGui::TextColored(kColTextMuted, "%s", Tr(StrId::HexCodeLabel, lang));
            ImGui::PopFont();

            const float applyW = CalcSmallBtnWidth(Tr(StrId::ApplyColorCodeBtn, lang), 68.0f * sc, 18.0f * sc);
            const float hexInputW = std::max(90.0f * sc, codeColW - applyW - 6.0f * sc);
            ImGui::PushStyleColor(ImGuiCol_FrameBg, kColBgCanvas);
            ImGui::PushStyleColor(ImGuiCol_Border, kColHairline);
            PushFontSafe(s_fonts.mono ? s_fonts.mono : s_fonts.body);
            ImGui::PushItemWidth(hexInputW);
            const bool enterPressed = ImGui::InputText("##HexCodeInput", s_hexInputBuf, sizeof(s_hexInputBuf),
                                                       ImGuiInputTextFlags_CharsUppercase |
                                                       ImGuiInputTextFlags_EnterReturnsTrue);
            const bool hexFocused = ImGui::IsItemActive();
            const bool hexEdited = ImGui::IsItemEdited();
            ImGui::PopItemWidth();
            ImGui::PopFont();
            ImGui::PopStyleColor(2);

            ImGui::SameLine(0.0f, 6.0f * sc);
            const bool applyClicked = DrawHairlineTryBtn("##apply_hex", Tr(StrId::ApplyColorCodeBtn, lang),
                                                         applyW, ImGui::GetFrameHeight(), true);

            if (enterPressed || applyClicked || (hexEdited && std::strlen(s_hexInputBuf) >= 6)) {
                LedColorRgb parsed{};
                if (ParseHexLedColor(s_hexInputBuf, parsed)) {
                    if (parsed != activeCol) {
                        SetLedColor(cfg.ledColors, s_selectedColorRole, parsed);
                        activeCol = parsed;
                        ctx.changed = true;
                        ctx.flushImmediate = true;
                        HapticEngine::Instance().TriggerColorPreview(s_selectedColorRole, true);
                    }
                    if (enterPressed || applyClicked) {
                        SyncHexBuffer(s_selectedColorRole, parsed);
                    }
                }
            } else if (!hexFocused && s_hexSyncedColor != activeCol) {
                SyncHexBuffer(s_selectedColorRole, activeCol);
            }

            ImGui::Dummy(ImVec2(0.0f, 10.0f * sc));
            PushFontSafe(s_fonts.small ? s_fonts.small : s_fonts.body);
            ImGui::TextColored(kColTextMuted, "%s", Tr(StrId::RgbCodeLabel, lang));
            ImGui::PopFont();

            int rgb[3] = {activeCol.r, activeCol.g, activeCol.b};
            const char* chLbl[3] = {"R", "G", "B"};
            const ImVec4 chCol[3] = {kColRed, kColGreen, kColCyan};
            const float boxW = std::max(46.0f * sc, (codeColW - 12.0f * sc) / 3.0f);
            bool rgbEdited = false;
            bool rgbDeactivated = false;
            for (int c = 0; c < 3; ++c) {
                if (c > 0) ImGui::SameLine(0.0f, 6.0f * sc);
                ImGui::PushID(c);
                ImGui::PushStyleColor(ImGuiCol_FrameBg, kColBgCanvas);
                ImGui::PushStyleColor(ImGuiCol_Border, kColHairline);
                ImGui::PushStyleColor(ImGuiCol_Text, chCol[c]);
                PushFontSafe(s_fonts.mono ? s_fonts.mono : s_fonts.body);
                ImGui::PushItemWidth(boxW);
                char fmt[16];
                std::snprintf(fmt, sizeof(fmt), "%s: %%d", chLbl[c]);
                if (ImGui::DragInt("##c", &rgb[c], 0.8f, 0, 255, fmt)) {
                    rgbEdited = true;
                }
                if (ImGui::IsItemDeactivatedAfterEdit()) {
                    rgbDeactivated = true;
                }
                ImGui::PopItemWidth();
                ImGui::PopFont();
                ImGui::PopStyleColor(3);
                ImGui::PopID();
            }
            if (rgbEdited) {
                const LedColorRgb updated{
                    static_cast<uint8_t>(std::clamp(rgb[0], 0, 255)),
                    static_cast<uint8_t>(std::clamp(rgb[1], 0, 255)),
                    static_cast<uint8_t>(std::clamp(rgb[2], 0, 255))
                };
                if (updated != activeCol) {
                    SetLedColor(cfg.ledColors, s_selectedColorRole, updated);
                    activeCol = updated;
                    SyncHexBuffer(s_selectedColorRole, updated);
                    ctx.changed = true;
                    HapticEngine::Instance().TriggerColorPreview(s_selectedColorRole, true);
                }
            }
            if (rgbDeactivated) {
                ctx.flushImmediate = true;
            }
        }
        ImGui::EndGroup();

        EndStudioPanel();
    }
    ImGui::EndGroup();
}

void RenderSetupTab(const AppSettings& cfg, float colW, float sc) {
    const Language lang = cfg.language;
    static auto s_lastProcCheck = std::chrono::steady_clock::now() - std::chrono::seconds(2);
    static bool s_ets2Running = false;
    const auto now = std::chrono::steady_clock::now();
    if (now - s_lastProcCheck > std::chrono::milliseconds(800)) {
        s_lastProcCheck = now;
        s_ets2Running = GameInstaller::IsEts2Running();
    }

    ImGui::BeginGroup();
    BeginStudioPanel("CardSetup", StrId::CardInstaller, colW);

    PushFontSafe(s_fonts.small ? s_fonts.small : s_fonts.body);
    ImGui::TextColored(kColTextMuted, Tr(StrId::DetectedEts2PathFmt, lang),
                       s_ets2Path.empty() ? Tr(StrId::PathNotFound, lang) : s_ets2Path.c_str());
    ImGui::PopFont();

    ImGui::Dummy(ImVec2(0.0f, 3.0f * sc));
    const float rescanW = CalcSmallBtnWidth(Tr(StrId::RescanBtn, lang), 108.0f * sc, 20.0f * sc);
    if (DrawHairlineTryBtn("##rescan", Tr(StrId::RescanBtn, lang), rescanW, 23.0f * sc, true)) {
        RefreshGameAndProfiles();
    }
    DrawHelpDot(Tr(StrId::TipRescan, lang), sc);

    DrawHorizontalHairline(8.0f * sc, 8.0f * sc, 0.55f);

    ImGui::TextColored(kColTextPrimary, "%s", Tr(StrId::TargetProfileLabel, lang));
    DrawHelpDot(Tr(StrId::TipTargetProfile, lang), sc);

    ImGui::PushStyleColor(ImGuiCol_FrameBg, kColBgCanvas);
    ImGui::PushStyleColor(ImGuiCol_Border, kColHairline);
    ImGui::PushItemWidth(ImGui::GetContentRegionAvail().x);
    const char* targetPreview = s_profiles.empty()
                                    ? Tr(StrId::ProfileNotFound, lang)
                                    : s_profiles[s_selectedProfileIdx].displayName.c_str();
    if (ImGui::BeginCombo("##TargetProfileCombo", targetPreview)) {
        for (int i = 0; i < static_cast<int>(s_profiles.size()); ++i) {
            const bool isSelected = (s_selectedProfileIdx == i);
            if (ImGui::Selectable(s_profiles[i].displayName.c_str(), isSelected)) {
                s_selectedProfileIdx = i;
            }
            if (isSelected) {
                ImGui::SetItemDefaultFocus();
            }
        }
        ImGui::EndCombo();
    }
    ImGui::PopItemWidth();
    ImGui::PopStyleColor(2);

    if (s_ets2Running) {
        ImGui::Dummy(ImVec2(0.0f, 6.0f * sc));
        ImGui::TextWrapped("%s", Tr(StrId::Ets2RunningWarning, lang));
    }

    ImGui::Dummy(ImVec2(0.0f, 10.0f * sc));
    ImGui::BeginDisabled(s_ets2Running);
    {
        const std::string targetPath = (!s_profiles.empty() && s_selectedProfileIdx >= 0 &&
                                        s_selectedProfileIdx < static_cast<int>(s_profiles.size()))
                                           ? s_profiles[s_selectedProfileIdx].folderPath
                                           : "";
        const float availW = ImGui::GetContentRegionAvail().x;
        const float helpDotW = 20.0f * sc;
        const float pairGap = 8.0f * sc;
        const float fullBtnW = availW - helpDotW - 4.0f * sc;
        const float halfBtnW = std::max(120.0f * sc, (availW - pairGap - helpDotW * 2.0f - 4.0f * sc) * 0.5f);

        // Row 1: Apply DualSense Preset + Save Previous Settings (.prev_bak) side-by-side
        ImGui::PushStyleColor(ImGuiCol_Button, kColCyanDim);
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.07f, 0.38f, 0.56f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(kColCyan.x, kColCyan.y, kColCyan.z, 0.65f));
        if (ImGui::Button(Tr(StrId::InstallAndPatchBtn, lang), ImVec2(halfBtnW, 30.0f * sc))) {
            s_setupStatusSuccess = GameInstaller::ApplySetupAndPatch(
                s_ets2Path, targetPath, cfg.shiftUpKey, cfg.shiftDownKey, s_setupStatusLog);
            RefreshGameAndProfiles();
        }
        ImGui::PopStyleColor(3);
        DrawHelpDot(Tr(StrId::TipInstallSelected, lang), sc);

        ImGui::SameLine(0.0f, pairGap);
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.24f, 0.19f, 0.06f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.34f, 0.27f, 0.08f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(kColAmber.x, kColAmber.y, kColAmber.z, 0.60f));
        if (ImGui::Button(Tr(StrId::SavePrevBackupBtn, lang), ImVec2(halfBtnW, 30.0f * sc))) {
            s_setupStatusSuccess = GameInstaller::SavePreviousBackup(targetPath, s_setupStatusLog);
            RefreshGameAndProfiles();
        }
        ImGui::PopStyleColor(3);
        DrawHelpDot(Tr(StrId::TipSavePrevBackup, lang), sc);

        ImGui::Dummy(ImVec2(0.0f, 4.0f * sc));
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.06f, 0.25f, 0.17f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.08f, 0.34f, 0.23f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(kColGreen.x, kColGreen.y, kColGreen.z, 0.55f));
        if (ImGui::Button(Tr(StrId::InstallAllProfilesBtn, lang), ImVec2(fullBtnW, 30.0f * sc))) {
            std::vector<std::string> allPaths;
            allPaths.reserve(s_profiles.size());
            for (const auto& p : s_profiles) {
                allPaths.push_back(p.folderPath);
            }
            s_setupStatusSuccess = GameInstaller::ApplySetupToAllProfiles(
                s_ets2Path, allPaths, cfg.shiftUpKey, cfg.shiftDownKey, s_setupStatusLog);
            RefreshGameAndProfiles();
        }
        ImGui::PopStyleColor(3);
        DrawHelpDot(Tr(StrId::TipInstallAll, lang), sc);

        ImGui::Dummy(ImVec2(0.0f, 4.0f * sc));
        // Row 3: Revert Saved Previous (.prev_bak) + Restore Original (.orig_bak) side-by-side
        ImGui::PushStyleColor(ImGuiCol_Button, kColBgElevated);
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.16f, 0.19f, 0.28f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_Border, kColHairline);
        if (ImGui::Button(Tr(StrId::RestorePrevBackupBtn, lang), ImVec2(halfBtnW, 28.0f * sc))) {
            s_setupStatusSuccess = GameInstaller::RestorePreviousBackup(targetPath, s_setupStatusLog);
            RefreshGameAndProfiles();
        }
        ImGui::PopStyleColor(3);
        DrawHelpDot(Tr(StrId::TipRestorePrevBackup, lang), sc);

        ImGui::SameLine(0.0f, pairGap);
        ImGui::PushStyleColor(ImGuiCol_Button, kColBgElevated);
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.14f, 0.17f, 0.25f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_Border, kColHairline);
        if (ImGui::Button(Tr(StrId::RestoreBackupBtn, lang), ImVec2(halfBtnW, 28.0f * sc))) {
            s_setupStatusSuccess = GameInstaller::RestoreOriginalBackup(targetPath, s_setupStatusLog);
            RefreshGameAndProfiles();
        }
        ImGui::PopStyleColor(3);
        DrawHelpDot(Tr(StrId::TipRestoreBackup, lang), sc);
    }
    ImGui::EndDisabled();
    EndStudioPanel();
    ImGui::EndGroup();

    ImGui::SameLine(0.0f, 12.0f * sc);

    ImGui::BeginGroup();
    BeginStudioPanel("CardSetupLog", StrId::CardSetupLog, colW, 300.0f * sc);
    PushFontSafe(s_fonts.mono ? s_fonts.mono : s_fonts.body);
    const ImVec4 logCol = s_setupStatusSuccess ? kColGreen : kColRed;
    ImGui::TextColored(logCol, "%s", Tr(StrId::StatusPrefixFmt, lang));
    ImGui::PushStyleColor(ImGuiCol_Text, kColTextPrimary);
    ImGui::TextWrapped("%s", s_setupStatusLog.c_str());
    ImGui::PopStyleColor();
    ImGui::PopFont();
    EndStudioPanel();
    ImGui::EndGroup();
}

enum class DsIconKind : int {
    Text = 0,
    Tri,
    Cir,
    Sqr,
    Crs,
    ArrowUp,
    ArrowDown,
    ArrowLeft,
    ArrowRight
};

void DrawPsSymbol(ImDrawList* dl, DsIconKind kind, ImVec2 c, float r, ImU32 col, float thickness) {
    switch (kind) {
        case DsIconKind::Tri: {
            const ImVec2 p0(c.x, c.y - r * 0.88f);
            const ImVec2 p1(c.x + r * 0.86f, c.y + r * 0.68f);
            const ImVec2 p2(c.x - r * 0.86f, c.y + r * 0.68f);
            dl->AddTriangle(p0, p1, p2, col, thickness);
            break;
        }
        case DsIconKind::Cir:
            dl->AddCircle(c, r * 0.80f, col, 24, thickness);
            break;
        case DsIconKind::Sqr:
            dl->AddRect(ImVec2(c.x - r * 0.72f, c.y - r * 0.72f),
                        ImVec2(c.x + r * 0.72f, c.y + r * 0.72f), col, 0.8f, 0, thickness);
            break;
        case DsIconKind::Crs: {
            const float d = r * 0.68f;
            dl->AddLine(ImVec2(c.x - d, c.y - d), ImVec2(c.x + d, c.y + d), col, thickness);
            dl->AddLine(ImVec2(c.x + d, c.y - d), ImVec2(c.x - d, c.y + d), col, thickness);
            break;
        }
        case DsIconKind::ArrowUp:
            dl->AddTriangleFilled(ImVec2(c.x, c.y - r * 0.72f),
                                  ImVec2(c.x + r * 0.68f, c.y + r * 0.52f),
                                  ImVec2(c.x - r * 0.68f, c.y + r * 0.52f), col);
            break;
        case DsIconKind::ArrowDown:
            dl->AddTriangleFilled(ImVec2(c.x, c.y + r * 0.72f),
                                  ImVec2(c.x + r * 0.68f, c.y - r * 0.52f),
                                  ImVec2(c.x - r * 0.68f, c.y - r * 0.52f), col);
            break;
        case DsIconKind::ArrowLeft:
            dl->AddTriangleFilled(ImVec2(c.x - r * 0.72f, c.y),
                                  ImVec2(c.x + r * 0.52f, c.y - r * 0.68f),
                                  ImVec2(c.x + r * 0.52f, c.y + r * 0.68f), col);
            break;
        case DsIconKind::ArrowRight:
            dl->AddTriangleFilled(ImVec2(c.x + r * 0.72f, c.y),
                                  ImVec2(c.x - r * 0.52f, c.y - r * 0.68f),
                                  ImVec2(c.x - r * 0.52f, c.y + r * 0.68f), col);
            break;
        default:
            break;
    }
}

void AddDualSenseOuterPath(ImDrawList* dl, float cx, float cy, float u) {
    auto pt = [&](float nx, float ny) { return ImVec2(cx + nx * u, cy + ny * u); };
    dl->PathClear();
    dl->PathLineTo(pt(-0.37f, -0.45f));
    dl->PathLineTo(pt(0.37f, -0.45f));
    dl->PathBezierCubicCurveTo(pt(0.60f, -0.45f), pt(0.76f, -0.35f), pt(0.84f, -0.15f), 14);
    dl->PathBezierCubicCurveTo(pt(0.93f, 0.14f), pt(0.95f, 0.44f), pt(0.83f, 0.62f), 14);
    dl->PathBezierCubicCurveTo(pt(0.75f, 0.72f), pt(0.62f, 0.70f), pt(0.54f, 0.56f), 12);
    dl->PathBezierCubicCurveTo(pt(0.47f, 0.43f), pt(0.42f, 0.34f), pt(0.32f, 0.31f), 10);
    dl->PathBezierCubicCurveTo(pt(0.16f, 0.34f), pt(-0.16f, 0.34f), pt(-0.32f, 0.31f), 10);
    dl->PathBezierCubicCurveTo(pt(-0.42f, 0.34f), pt(-0.47f, 0.43f), pt(-0.54f, 0.56f), 10);
    dl->PathBezierCubicCurveTo(pt(-0.62f, 0.70f), pt(-0.75f, 0.72f), pt(-0.83f, 0.62f), 12);
    dl->PathBezierCubicCurveTo(pt(-0.95f, 0.44f), pt(-0.93f, 0.14f), pt(-0.84f, -0.15f), 14);
    dl->PathBezierCubicCurveTo(pt(-0.76f, -0.35f), pt(-0.60f, -0.45f), pt(-0.37f, -0.45f), 14);
}

void AddDualSenseCorePath(ImDrawList* dl, float cx, float cy, float u) {
    auto pt = [&](float nx, float ny) { return ImVec2(cx + nx * u, cy + ny * u); };
    dl->PathClear();
    dl->PathLineTo(pt(-0.27f, -0.07f));
    dl->PathLineTo(pt(0.27f, -0.07f));
    dl->PathBezierCubicCurveTo(pt(0.40f, -0.04f), pt(0.47f, 0.08f), pt(0.45f, 0.24f), 10);
    dl->PathBezierCubicCurveTo(pt(0.43f, 0.32f), pt(0.38f, 0.33f), pt(0.32f, 0.31f), 8);
    dl->PathBezierCubicCurveTo(pt(0.16f, 0.34f), pt(-0.16f, 0.34f), pt(-0.32f, 0.31f), 10);
    dl->PathBezierCubicCurveTo(pt(-0.38f, 0.33f), pt(-0.43f, 0.32f), pt(-0.45f, 0.24f), 8);
    dl->PathBezierCubicCurveTo(pt(-0.47f, 0.08f), pt(-0.40f, -0.04f), pt(-0.27f, -0.07f), 10);
}

void RenderShortcutsTab(Language lang, float totalW, float bodyH, float sc) {
    const float cardW = std::max(720.0f * sc, totalW - 4.0f * sc);
    const float cardH = std::max(470.0f * sc, bodyH - 8.0f * sc);

    ImGui::PushStyleColor(ImGuiCol_ChildBg, kColBgPanel);
    ImGui::PushStyleColor(ImGuiCol_Border, kColHairline);
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 7.0f * sc);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(14.0f * sc, 10.0f * sc));
    ImGui::BeginChild("CardScVisualMap", ImVec2(cardW, cardH),
                      ImGuiChildFlags_Borders, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);

    const ImVec4 kColViolet(0.56f, 0.49f, 1.00f, 1.0f); // #8F7DFF for Menu Controls layer
    const ImVec4 layerAccents[4] = {kColCyan, kColAmber, kColGreen, kColViolet};
    const StrId layerLabels[4] = {
        StrId::ShortcutsLayerNormal,
        StrId::ShortcutsLayerL1,
        StrId::ShortcutsLayerR1,
        StrId::ShortcutsLayerMenu,
    };
    const int layer = std::clamp(s_shortcutsLayer, 0, 3);
    const ImVec4 activeAccent = layerAccents[layer];

    // --- 1. Top Segmented Layer Switcher (4 Dedicated Unambiguous Layers) ---
    const float pillH = 27.0f * sc;
    const float pillGap = 8.0f * sc;
    float btnWidths[4]{};
    float totalSwitchW = 0.0f;
    PushFontSafe(s_fonts.semi ? s_fonts.semi : s_fonts.body);
    for (int i = 0; i < 4; ++i) {
        btnWidths[i] = std::max(126.0f * sc, ImGui::CalcTextSize(Tr(layerLabels[i], lang)).x + 32.0f * sc);
        totalSwitchW += btnWidths[i];
    }
    ImGui::PopFont();
    totalSwitchW += pillGap * 3.0f;

    const float availInnerW = ImGui::GetContentRegionAvail().x;
    const float switchStartX = ImGui::GetCursorPosX() + std::max(0.0f, (availInnerW - totalSwitchW) * 0.5f);
    ImGui::SetCursorPosX(switchStartX);

    ImDrawList* dl = ImGui::GetWindowDrawList();
    for (int i = 0; i < 4; ++i) {
        if (i > 0) ImGui::SameLine(0.0f, pillGap);
        ImGui::PushID(i + 700);
        const ImVec2 p = ImGui::GetCursorScreenPos();
        ImGui::InvisibleButton("##layerBtn", ImVec2(btnWidths[i], pillH));
        const bool hov = ImGui::IsItemHovered();
        if (ImGui::IsItemClicked()) {
            s_shortcutsLayer = i;
        }
        const bool sel = (s_shortcutsLayer == i);
        const ImVec4 acc = layerAccents[i];
        const ImU32 bgCol = sel ? ToU32(ImVec4(acc.x * 0.18f, acc.y * 0.18f, acc.z * 0.18f, 0.96f))
                                : ToU32(hov ? kColBgElevated : kColBgCanvas, 0.95f);
        const ImU32 bdCol = sel ? ToU32(acc, 0.90f) : ToU32(hov ? acc : kColHairline, hov ? 0.55f : 0.95f);
        dl->AddRectFilled(p, ImVec2(p.x + btnWidths[i], p.y + pillH), bgCol, 5.0f * sc);
        dl->AddRect(p, ImVec2(p.x + btnWidths[i], p.y + pillH), bdCol, 5.0f * sc, 0, sel ? 1.5f : 1.0f);

        const float dotX = p.x + 12.0f * sc;
        const float dotY = p.y + pillH * 0.5f;
        dl->AddCircleFilled(ImVec2(dotX, dotY), 3.8f * sc, ToU32(acc, sel ? 1.0f : 0.45f), 12);

        PushFontSafe(s_fonts.semi ? s_fonts.semi : s_fonts.body);
        const char* lbl = Tr(layerLabels[i], lang);
        const ImVec2 tSz = ImGui::CalcTextSize(lbl);
        dl->AddText(ImVec2(std::round(dotX + 9.0f * sc), std::round(p.y + (pillH - tSz.y) * 0.5f)),
                    ToU32(sel ? kColTextPrimary : kColTextMuted, sel ? 1.0f : 0.92f), lbl);
        ImGui::PopFont();
        ImGui::PopID();
    }

    // --- 2. Interactive Visual DualSense Diagram Canvas ---
    ImGui::Dummy(ImVec2(0.0f, 3.0f * sc));
    const float detailBarH = 26.0f * sc;
    const float canvasW = ImGui::GetContentRegionAvail().x;
    const float canvasH = std::max(360.0f * sc, ImGui::GetContentRegionAvail().y - detailBarH - 6.0f * sc);
    const ImVec2 canvasMin = ImGui::GetCursorScreenPos();
    const ImVec2 canvasMax(canvasMin.x + canvasW, canvasMin.y + canvasH);
    ImGui::InvisibleButton("##dsVisualCanvas", ImVec2(canvasW, canvasH));
    const bool canvasClicked = ImGui::IsItemClicked();

    // Subtle recessed studio blueprint background
    dl->AddRectFilled(canvasMin, canvasMax, ToU32(ImVec4(0.033f, 0.045f, 0.072f, 1.0f)), 6.0f * sc);
    dl->AddRect(canvasMin, canvasMax, ToU32(kColHairline, 0.60f), 6.0f * sc, 0, 1.0f);

    const float padX = 12.0f * sc;
    const float padY = 8.0f * sc;
    const float sideColW = std::clamp(canvasW * 0.285f, 205.0f * sc, 330.0f * sc);
    const float leftColX0 = canvasMin.x + padX;
    const float leftColX1 = leftColX0 + sideColW;
    const float rightColX1 = canvasMax.x - padX;
    const float rightColX0 = rightColX1 - sideColW;
    const float centerZoneW = std::max(160.0f * sc, rightColX0 - leftColX1);

    const float topTouchReserve = 42.0f * sc;
    const float cx = canvasMin.x + canvasW * 0.5f;
    const float cy = canvasMin.y + topTouchReserve + (canvasH - topTouchReserve) * 0.49f;
    const float u = std::min(centerZoneW * 0.455f, (canvasH - topTouchReserve - 16.0f * sc) * 0.64f);
    auto dsPt = [&](float nx, float ny) { return ImVec2(cx + nx * u, cy + ny * u); };

    // Soft ambient studio glow behind controller matching active layer color
    dl->AddCircleFilled(ImVec2(cx, cy), u * 0.92f, ToU32(activeAccent, 0.045f), 40);
    dl->AddCircleFilled(ImVec2(cx, cy - u * 0.12f), u * 0.52f, ToU32(activeAccent, 0.055f), 36);

    // 19 indexed DualSense controls
    enum DsBtn : int {
        BtnL2 = 0, BtnL1, BtnCreate, BtnDpadUp, BtnDpadLeft, BtnDpadRight, BtnDpadDown, BtnLStick, BtnL3,
        BtnTouchpad,
        BtnR2, BtnR1, BtnOptions, BtnTri, BtnCir, BtnSqr, BtnCrs, BtnRStick, BtnR3,
        BtnCount
    };

    const ImVec2 btnAnchor[BtnCount] = {
        dsPt(-0.56f, -0.58f), // L2
        dsPt(-0.57f, -0.49f), // L1
        dsPt(-0.37f, -0.34f), // Create
        dsPt(-0.56f, -0.24f), // DpadUp
        dsPt(-0.66f, -0.14f), // DpadLeft
        dsPt(-0.46f, -0.14f), // DpadRight
        dsPt(-0.56f, -0.04f), // DpadDown
        dsPt(-0.26f,  0.12f), // LStick
        dsPt(-0.26f,  0.22f), // L3
        dsPt( 0.00f, -0.27f), // Touchpad
        dsPt( 0.56f, -0.58f), // R2
        dsPt( 0.57f, -0.49f), // R1
        dsPt( 0.37f, -0.34f), // Options
        dsPt( 0.56f, -0.275f),// Triangle
        dsPt( 0.695f,-0.14f), // Circle
        dsPt( 0.425f,-0.14f), // Square
        dsPt( 0.56f, -0.005f),// Cross
        dsPt( 0.26f,  0.12f), // RStick
        dsPt( 0.26f,  0.22f), // R3
    };

    const float btnHitR[BtnCount] = {
        u * 0.11f, u * 0.10f, u * 0.06f, u * 0.065f, u * 0.065f, u * 0.065f, u * 0.065f, u * 0.11f, u * 0.08f,
        u * 0.20f,
        u * 0.11f, u * 0.10f, u * 0.06f, u * 0.07f,  u * 0.07f,  u * 0.07f,  u * 0.07f,  u * 0.11f, u * 0.08f,
    };

    struct CalloutSpec {
        DsIconKind iconKind;
        const char* badgeText;
        ImVec4 symbolCol;
        const char* actionText;
        bool activeInLayer;
        bool emphasize;
    };

    const ImVec4 kPsTriCol(0.24f, 0.88f, 0.69f, 1.0f);
    const ImVec4 kPsCirCol(1.00f, 0.42f, 0.42f, 1.0f);
    const ImVec4 kPsSqrCol(0.90f, 0.48f, 0.91f, 1.0f);
    const ImVec4 kPsCrsCol(0.36f, 0.72f, 1.00f, 1.0f);

    const char* dash = "-";
    CalloutSpec specs[BtnCount]{};
    auto setSpec = [&](int idx, DsIconKind k, const char* bTxt, ImVec4 sCol, const char* act, bool actIn, bool emph = false) {
        specs[idx] = CalloutSpec{k, bTxt, sCol, act, actIn, emph};
    };

    if (layer == 0) {
        // Layer 0: Normal (Layer 1)
        setSpec(BtnL2,       DsIconKind::Text,       "L2",        kColTextPrimary, Tr(StrId::ActBrakeShort, lang),      true);
        setSpec(BtnL1,       DsIconKind::Text,       "L1",        kColAmber,       Tr(StrId::ActHoldL1Layer, lang),     true, true);
        setSpec(BtnCreate,   DsIconKind::Text,       "Create",    kColTextPrimary, Tr(StrId::ActRouteAdvisor, lang),    true);
        setSpec(BtnDpadUp,   DsIconKind::ArrowUp,    "",          kColTextPrimary, Tr(StrId::ActHazardLights, lang),    true);
        setSpec(BtnDpadLeft, DsIconKind::ArrowLeft,  "",          kColTextPrimary, Tr(StrId::ActLeftBlinker, lang),     true);
        setSpec(BtnDpadRight,DsIconKind::ArrowRight, "",          kColTextPrimary, Tr(StrId::ActRightBlinker, lang),    true);
        setSpec(BtnDpadDown, DsIconKind::ArrowDown,  "",          kColTextPrimary, Tr(StrId::ActLightModes, lang),      true);
        setSpec(BtnLStick,   DsIconKind::Text,       Tr(StrId::KeyLeftStick, lang), kColTextPrimary, Tr(StrId::ActSteering, lang), true);
        setSpec(BtnL3,       DsIconKind::Text,       "L3",        kColTextPrimary, Tr(StrId::ActWipers, lang),          true);

        setSpec(BtnTouchpad, DsIconKind::Text,       Tr(StrId::KeyTouchpad, lang), kColTextPrimary, Tr(StrId::ActWorldMap, lang), true);

        setSpec(BtnR2,       DsIconKind::Text,       "R2",        kColTextPrimary, Tr(StrId::ActThrottleShort, lang),   true);
        setSpec(BtnR1,       DsIconKind::Text,       "R1",        kColGreen,       Tr(StrId::ActHoldR1Clutch, lang),    true, true);
        setSpec(BtnOptions,  DsIconKind::Text,       "Options",   kColTextPrimary, Tr(StrId::ActPauseMenu, lang),       true);
        setSpec(BtnTri,      DsIconKind::Tri,        "",          kPsTriCol,       Tr(StrId::ActLightHorn, lang),       true);
        setSpec(BtnCir,      DsIconKind::Cir,        "",          kPsCirCol,       Tr(StrId::ActActivate, lang),        true);
        setSpec(BtnSqr,      DsIconKind::Sqr,        "",          kPsSqrCol,       Tr(StrId::ActHorn, lang),            true);
        setSpec(BtnCrs,      DsIconKind::Crs,        "",          kPsCrsCol,       Tr(StrId::ActParkingBrake, lang),    true);
        setSpec(BtnRStick,   DsIconKind::Text,       Tr(StrId::KeyRightStick, lang), kColTextPrimary, Tr(StrId::ActFreeLookShort, lang), true);
        setSpec(BtnR3,       DsIconKind::Text,       "R3",        kColCyan,        Tr(StrId::ActCamZoomShort, lang),    true);
    } else if (layer == 1) {
        // Layer 1: Hold L1 (Layer 2 — strictly L1 combinations)
        setSpec(BtnL2,       DsIconKind::Text,       "L2",        kColTextDim,     dash,                                false);
        setSpec(BtnL1,       DsIconKind::Text,       "L1",        kColAmber,       Tr(StrId::ActModifierActive, lang),  true, true);
        setSpec(BtnCreate,   DsIconKind::Text,       "Create",    kColAmber,       Tr(StrId::ActScreenshot, lang),      true);
        setSpec(BtnDpadUp,   DsIconKind::ArrowUp,    "",          kColAmber,       Tr(StrId::ActCruiseToggle, lang),    true);
        setSpec(BtnDpadLeft, DsIconKind::ArrowLeft,  "",          kColAmber,       Tr(StrId::ActCruiseDec, lang),       true);
        setSpec(BtnDpadRight,DsIconKind::ArrowRight, "",          kColAmber,       Tr(StrId::ActCruiseInc, lang),       true);
        setSpec(BtnDpadDown, DsIconKind::ArrowDown,  "",          kColAmber,       Tr(StrId::ActBeacons, lang),         true);
        setSpec(BtnLStick,   DsIconKind::Text,       Tr(StrId::KeyLeftStick, lang), kColTextDim, dash,                  false);
        setSpec(BtnL3,       DsIconKind::Text,       "L3",        kColAmber,       Tr(StrId::ActCruiseResume, lang),    true);

        setSpec(BtnTouchpad, DsIconKind::Text,       Tr(StrId::KeyTouchpad, lang), kColAmber, Tr(StrId::ActDashboardInfo, lang), true);

        setSpec(BtnR2,       DsIconKind::Text,       "R2",        kColTextDim,     dash,                                false);
        setSpec(BtnR1,       DsIconKind::Text,       "R1",        kColTextDim,     dash,                                false);
        setSpec(BtnOptions,  DsIconKind::Text,       "Options",   kColAmber,       Tr(StrId::ActAdvisorPause, lang),    true);
        setSpec(BtnTri,      DsIconKind::Tri,        "",          kPsTriCol,       Tr(StrId::ActHighBeams, lang),       true);
        setSpec(BtnCir,      DsIconKind::Cir,        "",          kPsCirCol,       Tr(StrId::ActEngineStartStop, lang), true, true);
        setSpec(BtnSqr,      DsIconKind::Sqr,        "",          kPsSqrCol,       Tr(StrId::ActAirHorn, lang),         true);
        setSpec(BtnCrs,      DsIconKind::Crs,        "",          kPsCrsCol,       Tr(StrId::ActAttachTrailer, lang),   true, true);
        setSpec(BtnRStick,   DsIconKind::Text,       Tr(StrId::KeyRightStick, lang), kColAmber, Tr(StrId::ActL1MirrorsCam, lang), true, true);
        setSpec(BtnR3,       DsIconKind::Text,       "R3",        kColAmber,       Tr(StrId::ActCamZoomL1Note, lang),   true, true);
    } else if (layer == 2) {
        // Layer 2: Hold R1 (Clutch & Sequential Shifter ONLY — zero menu clutter!)
        setSpec(BtnL2,       DsIconKind::Text,       "L2",        kColGreen,       Tr(StrId::ActShiftDownShort, lang),  true, true);
        setSpec(BtnL1,       DsIconKind::Text,       "L1",        kColGreen,       Tr(StrId::ActSingleStepShort, lang), true, true);
        setSpec(BtnCreate,   DsIconKind::Text,       "Create",    kColTextDim,     dash,                                false);
        setSpec(BtnDpadUp,   DsIconKind::ArrowUp,    "",          kColTextDim,     dash,                                false);
        setSpec(BtnDpadLeft, DsIconKind::ArrowLeft,  "",          kColTextDim,     dash,                                false);
        setSpec(BtnDpadRight,DsIconKind::ArrowRight, "",          kColTextDim,     dash,                                false);
        setSpec(BtnDpadDown, DsIconKind::ArrowDown,  "",          kColTextDim,     dash,                                false);
        setSpec(BtnLStick,   DsIconKind::Text,       Tr(StrId::KeyLeftStick, lang), kColTextDim, dash,                  false);
        setSpec(BtnL3,       DsIconKind::Text,       "L3",        kColTextDim,     dash,                                false);

        setSpec(BtnTouchpad, DsIconKind::Text,       Tr(StrId::KeyTouchpad, lang), kColTextDim, dash,                    false);

        setSpec(BtnR2,       DsIconKind::Text,       "R2",        kColGreen,       Tr(StrId::ActShiftUpShort, lang),    true, true);
        setSpec(BtnR1,       DsIconKind::Text,       "R1",        kColGreen,       Tr(StrId::ActModifierActive, lang),  true, true);
        setSpec(BtnOptions,  DsIconKind::Text,       "Options",   kColTextDim,     dash,                                false);
        setSpec(BtnTri,      DsIconKind::Tri,        "",          kColTextDim,     dash,                                false);
        setSpec(BtnCir,      DsIconKind::Cir,        "",          kColTextDim,     dash,                                false);
        setSpec(BtnSqr,      DsIconKind::Sqr,        "",          kColTextDim,     dash,                                false);
        setSpec(BtnCrs,      DsIconKind::Crs,        "",          kColTextDim,     dash,                                false);
        setSpec(BtnRStick,   DsIconKind::Text,       Tr(StrId::KeyRightStick, lang), kColTextDim, dash,                  false);
        setSpec(BtnR3,       DsIconKind::Text,       "R3",        kColTextDim,     dash,                                false);
    } else {
        // Layer 3: ETS2 Menu Controls ONLY (no L1 / R1 modifier required!)
        setSpec(BtnL2,       DsIconKind::Text,       "L2",        kColTextDim,     dash,                                false);
        setSpec(BtnL1,       DsIconKind::Text,       "L1",        kColTextDim,     dash,                                false);
        setSpec(BtnCreate,   DsIconKind::Text,       "Create",    kColTextDim,     dash,                                false);
        setSpec(BtnDpadUp,   DsIconKind::ArrowUp,    "",          kColTextDim,     dash,                                false);
        setSpec(BtnDpadLeft, DsIconKind::ArrowLeft,  "",          kColTextDim,     dash,                                false);
        setSpec(BtnDpadRight,DsIconKind::ArrowRight, "",          kColTextDim,     dash,                                false);
        setSpec(BtnDpadDown, DsIconKind::ArrowDown,  "",          kColTextDim,     dash,                                false);
        setSpec(BtnLStick,   DsIconKind::Text,       Tr(StrId::KeyLeftStick, lang), kColViolet, Tr(StrId::ActMenuCursor, lang), true, true);
        setSpec(BtnL3,       DsIconKind::Text,       "L3",        kColTextDim,     dash,                                false);

        setSpec(BtnTouchpad, DsIconKind::Text,       Tr(StrId::KeyTouchpad, lang), kColTextDim, dash,                    false);

        setSpec(BtnR2,       DsIconKind::Text,       "R2",        kColTextDim,     dash,                                false);
        setSpec(BtnR1,       DsIconKind::Text,       "R1",        kColTextDim,     dash,                                false);
        setSpec(BtnOptions,  DsIconKind::Text,       "Options",   kColViolet,      Tr(StrId::ActPauseMenu, lang),       true, true);
        setSpec(BtnTri,      DsIconKind::Tri,        "",          kColTextDim,     dash,                                false);
        setSpec(BtnCir,      DsIconKind::Cir,        "",          kPsCirCol,       Tr(StrId::ActMenuBackShort, lang),   true, true);
        setSpec(BtnSqr,      DsIconKind::Sqr,        "",          kColTextDim,     dash,                                false);
        setSpec(BtnCrs,      DsIconKind::Crs,        "",          kPsCrsCol,       Tr(StrId::ActMenuSelectShort, lang), true, true);
        setSpec(BtnRStick,   DsIconKind::Text,       Tr(StrId::KeyRightStick, lang), kColTextDim, dash,                  false);
        setSpec(BtnR3,       DsIconKind::Text,       "R3",        kColTextDim,     dash,                                false);
    }

    // Compute exact pill bounding boxes for Left 9, Top Touchpad, and Right 9
    const float rowSpanH = canvasH - padY * 2.0f;
    const float rowStep = rowSpanH / 9.0f;
    const float rowPillH = std::clamp(rowStep - 6.0f * sc, 24.0f * sc, 34.0f * sc);

    ImVec2 pillMin[BtnCount]{};
    ImVec2 pillMax[BtnCount]{};
    for (int r = 0; r < 9; ++r) {
        const float yCenter = canvasMin.y + padY + (static_cast<float>(r) + 0.5f) * rowStep;
        pillMin[r] = ImVec2(leftColX0, yCenter - rowPillH * 0.5f);
        pillMax[r] = ImVec2(leftColX1, yCenter + rowPillH * 0.5f);

        const int rIdx = BtnR2 + r;
        pillMin[rIdx] = ImVec2(rightColX0, yCenter - rowPillH * 0.5f);
        pillMax[rIdx] = ImVec2(rightColX1, yCenter + rowPillH * 0.5f);
    }
    {
        const float tpPillW = std::clamp(centerZoneW * 0.68f, 200.0f * sc, 320.0f * sc);
        const float tpPillH = std::min(rowPillH, 28.0f * sc);
        const float tpY = canvasMin.y + padY;
        pillMin[BtnTouchpad] = ImVec2(cx - tpPillW * 0.5f, tpY);
        pillMax[BtnTouchpad] = ImVec2(cx + tpPillW * 0.5f, tpY + tpPillH);
    }

    // Detect hover across both pills and physical DualSense buttons
    const ImVec2 mousePos = ImGui::GetIO().MousePos;
    int hoveredBtn = -1;
    for (int i = 0; i < BtnCount; ++i) {
        if (mousePos.x >= pillMin[i].x && mousePos.x <= pillMax[i].x &&
            mousePos.y >= pillMin[i].y && mousePos.y <= pillMax[i].y) {
            hoveredBtn = i;
            break;
        }
    }
    if (hoveredBtn < 0) {
        float bestDist = 1e9f;
        for (int i = 0; i < BtnCount; ++i) {
            const float dx = mousePos.x - btnAnchor[i].x;
            const float dy = mousePos.y - btnAnchor[i].y;
            const float d = std::sqrt(dx * dx + dy * dy);
            if (d <= btnHitR[i] && d < bestDist) {
                bestDist = d;
                hoveredBtn = i;
            }
        }
    }

    // Interactive click on L1 or R1 button/pill toggles directly into its layer!
    if (canvasClicked && hoveredBtn == BtnL1) {
        s_shortcutsLayer = (s_shortcutsLayer == 1) ? 0 : 1;
    } else if (canvasClicked && hoveredBtn == BtnR1) {
        s_shortcutsLayer = (s_shortcutsLayer == 2) ? 0 : 2;
    }

    // --- 3. Draw Sculpted PS5 DualSense Controller ---
    auto drawShoulder = [&](float dir, bool l2Active, bool l1Active, bool l2Hov, bool l1Hov, ImVec4 l1GlowCol) {
        // L2 / R2 outer trigger silhouette peeking behind top edge
        const ImVec2 trigPts[4] = {
            dsPt(dir * 0.45f, -0.50f),
            dsPt(dir * 0.68f, -0.50f),
            dsPt(dir * 0.64f, -0.65f),
            dsPt(dir * 0.49f, -0.64f),
        };
        const ImU32 trigFill = (l2Hov || l2Active)
                                   ? ToU32(activeAccent, l2Hov ? 0.55f : 0.28f)
                                   : ToU32(ImVec4(0.11f, 0.14f, 0.21f, 1.0f));
        const ImU32 trigBd = (l2Hov || l2Active)
                                 ? ToU32(activeAccent, l2Hov ? 1.0f : 0.72f)
                                 : ToU32(ImVec4(0.24f, 0.30f, 0.42f, 0.95f));
        dl->AddConvexPolyFilled(trigPts, 4, trigFill);
        dl->AddPolyline(trigPts, 4, trigBd, ImDrawFlags_Closed, l2Hov ? 2.0f : 1.2f);

        // L1 / R1 sleek bumper strip
        const ImVec2 bumpPts[4] = {
            dsPt(dir * 0.41f, -0.44f),
            dsPt(dir * 0.72f, -0.42f),
            dsPt(dir * 0.70f, -0.53f),
            dsPt(dir * 0.43f, -0.54f),
        };
        const ImU32 bumpFill = (l1Hov || l1Active)
                                   ? ToU32(l1GlowCol, l1Hov ? 0.65f : 0.40f)
                                   : ToU32(ImVec4(0.14f, 0.18f, 0.26f, 1.0f));
        const ImU32 bumpBd = (l1Hov || l1Active)
                                 ? ToU32(l1GlowCol, 1.0f)
                                 : ToU32(ImVec4(0.28f, 0.35f, 0.48f, 0.95f));
        dl->AddConvexPolyFilled(bumpPts, 4, bumpFill);
        dl->AddPolyline(bumpPts, 4, bumpBd, ImDrawFlags_Closed, (l1Hov || l1Active) ? 2.0f : 1.2f);
    };

    const bool l1LayerOn = (layer == 1);
    const bool r1LayerOn = (layer == 2);
    drawShoulder(-1.0f, r1LayerOn, l1LayerOn || r1LayerOn, hoveredBtn == BtnL2, hoveredBtn == BtnL1,
                 r1LayerOn ? kColGreen : kColAmber);
    drawShoulder( 1.0f, r1LayerOn, r1LayerOn, hoveredBtn == BtnR2, hoveredBtn == BtnR1, kColGreen);

    // Outer DualSense drop shadow
    AddDualSenseOuterPath(dl, cx, cy + 6.0f * sc, u);
    dl->PathFillConcave(ToU32(ImVec4(0.0f, 0.0f, 0.0f, 0.42f)));

    // Outer PS5 two-tone slate-pearl shell
    AddDualSenseOuterPath(dl, cx, cy, u);
    dl->PathFillConcave(ToU32(ImVec4(0.125f, 0.160f, 0.235f, 1.0f)));
    AddDualSenseOuterPath(dl, cx, cy, u);
    dl->PathStroke(ToU32(ImVec4(0.27f, 0.34f, 0.47f, 0.95f)), ImDrawFlags_Closed, 1.6f * sc);

    // Inner obsidian-black center bridge surrounding twin sticks
    AddDualSenseCorePath(dl, cx, cy, u);
    dl->PathFillConcave(ToU32(ImVec4(0.045f, 0.058f, 0.092f, 1.0f)));
    AddDualSenseCorePath(dl, cx, cy, u);
    dl->PathStroke(ToU32(ImVec4(0.20f, 0.26f, 0.38f, 0.90f)), ImDrawFlags_Closed, 1.2f * sc);

    // Trapezoid Touchpad + Iconic DualSense Glowing Lightbar Strips
    const ImVec2 tpPts[4] = {
        dsPt(-0.30f, -0.44f),
        dsPt( 0.30f, -0.44f),
        dsPt( 0.26f, -0.10f),
        dsPt(-0.26f, -0.10f),
    };
    const bool tpHov = (hoveredBtn == BtnTouchpad);
    dl->AddConvexPolyFilled(tpPts, 4, ToU32(tpHov ? ImVec4(0.11f, 0.18f, 0.28f, 1.0f) : ImVec4(0.075f, 0.100f, 0.155f, 1.0f)));
    dl->AddPolyline(tpPts, 4, ToU32(tpHov ? activeAccent : ImVec4(0.24f, 0.31f, 0.44f, 0.95f)), ImDrawFlags_Closed, tpHov ? 2.0f : 1.2f);
    // Glowing Lightbar flanking touchpad edges
    dl->AddLine(dsPt(-0.305f, -0.42f), dsPt(-0.268f, -0.12f), ToU32(activeAccent, 0.26f), 6.0f * sc);
    dl->AddLine(dsPt( 0.305f, -0.42f), dsPt( 0.268f, -0.12f), ToU32(activeAccent, 0.26f), 6.0f * sc);
    dl->AddLine(dsPt(-0.305f, -0.42f), dsPt(-0.268f, -0.12f), ToU32(activeAccent, 0.95f), 2.1f * sc);
    dl->AddLine(dsPt( 0.305f, -0.42f), dsPt( 0.268f, -0.12f), ToU32(activeAccent, 0.95f), 2.1f * sc);
    // 5 micro player/fuel LEDs below touchpad
    for (int p = -2; p <= 2; ++p) {
        dl->AddCircleFilled(dsPt(static_cast<float>(p) * 0.045f, -0.055f), 1.6f * sc, ToU32(activeAccent, 0.72f), 8);
    }

    // Create & Options slim pill buttons
    auto drawMiniPill = [&](ImVec2 c, bool hov) {
        const float pw = u * 0.028f;
        const float ph = u * 0.052f;
        dl->AddRectFilled(ImVec2(c.x - pw, c.y - ph), ImVec2(c.x + pw, c.y + ph),
                          ToU32(hov ? activeAccent : ImVec4(0.18f, 0.23f, 0.33f, 1.0f), hov ? 0.85f : 1.0f), pw);
        dl->AddRect(ImVec2(c.x - pw, c.y - ph), ImVec2(c.x + pw, c.y + ph),
                    ToU32(hov ? kColTextPrimary : ImVec4(0.32f, 0.40f, 0.54f, 0.95f)), pw, 0, 1.0f);
    };
    drawMiniPill(btnAnchor[BtnCreate], hoveredBtn == BtnCreate);
    drawMiniPill(btnAnchor[BtnOptions], hoveredBtn == BtnOptions);

    // Sculpted 4-way D-Pad (Left)
    auto drawDpadKey = [&](int btnIdx, DsIconKind arrowKind) {
        const ImVec2 c = btnAnchor[btnIdx];
        const bool hov = (hoveredBtn == btnIdx);
        const bool act = specs[btnIdx].activeInLayer;
        const float rx = (arrowKind == DsIconKind::ArrowLeft || arrowKind == DsIconKind::ArrowRight) ? u * 0.058f : u * 0.044f;
        const float ry = (arrowKind == DsIconKind::ArrowUp || arrowKind == DsIconKind::ArrowDown) ? u * 0.058f : u * 0.044f;
        const ImU32 fill = hov ? ToU32(activeAccent, 0.45f)
                               : ToU32(ImVec4(0.08f, 0.11f, 0.17f, 1.0f), act ? 1.0f : 0.60f);
        const ImU32 bd = hov ? ToU32(activeAccent, 1.0f)
                             : ToU32(act ? ImVec4(0.28f, 0.36f, 0.50f, 0.95f) : kColHairline, act ? 0.95f : 0.45f);
        dl->AddRectFilled(ImVec2(c.x - rx, c.y - ry), ImVec2(c.x + rx, c.y + ry), fill, 3.0f * sc);
        dl->AddRect(ImVec2(c.x - rx, c.y - ry), ImVec2(c.x + rx, c.y + ry), bd, 3.0f * sc, 0, hov ? 1.8f : 1.1f);
        DrawPsSymbol(dl, arrowKind, c, u * 0.025f, ToU32(hov ? kColTextPrimary : (act ? kColTextMuted : kColTextDim)), 1.2f);
    };
    drawDpadKey(BtnDpadUp,    DsIconKind::ArrowUp);
    drawDpadKey(BtnDpadLeft,  DsIconKind::ArrowLeft);
    drawDpadKey(BtnDpadRight, DsIconKind::ArrowRight);
    drawDpadKey(BtnDpadDown,  DsIconKind::ArrowDown);

    // Authentic PlayStation Face Buttons (Right)
    auto drawFaceBtn = [&](int btnIdx, DsIconKind sym, ImVec4 symCol) {
        const ImVec2 c = btnAnchor[btnIdx];
        const bool hov = (hoveredBtn == btnIdx);
        const bool act = specs[btnIdx].activeInLayer;
        const float r = u * 0.062f;
        dl->AddCircleFilled(c, r, ToU32(hov ? ImVec4(symCol.x * 0.25f, symCol.y * 0.25f, symCol.z * 0.25f, 1.0f)
                                            : ImVec4(0.075f, 0.100f, 0.155f, 1.0f)), 24);
        dl->AddCircle(c, r, ToU32(hov ? symCol : (act ? ImVec4(0.26f, 0.34f, 0.48f, 0.95f) : kColHairline), act || hov ? 0.95f : 0.40f),
                      24, hov ? 2.0f * sc : 1.15f * sc);
        DrawPsSymbol(dl, sym, c, r * 0.56f, ToU32(symCol, act || hov ? 0.96f : 0.28f), 1.65f * sc);
    };
    drawFaceBtn(BtnTri, DsIconKind::Tri, kPsTriCol);
    drawFaceBtn(BtnCir, DsIconKind::Cir, kPsCirCol);
    drawFaceBtn(BtnSqr, DsIconKind::Sqr, kPsSqrCol);
    drawFaceBtn(BtnCrs, DsIconKind::Crs, kPsCrsCol);

    // Twin Symmetrical Thumbsticks (Left & Right)
    auto drawStick = [&](ImVec2 c, int stickIdx, int pressIdx) {
        const bool hov = (hoveredBtn == stickIdx || hoveredBtn == pressIdx);
        const float wellR = u * 0.140f;
        const float capR = u * 0.102f;
        dl->AddCircleFilled(c, wellR, ToU32(ImVec4(0.025f, 0.033f, 0.055f, 1.0f)), 28);
        dl->AddCircle(c, wellR, ToU32(hov ? activeAccent : ImVec4(0.22f, 0.29f, 0.42f, 0.90f)), 28, hov ? 1.8f * sc : 1.1f * sc);
        dl->AddCircleFilled(c, capR, ToU32(ImVec4(0.115f, 0.145f, 0.210f, 1.0f)), 28);
        dl->AddCircle(c, capR * 0.72f, ToU32(ImVec4(0.20f, 0.26f, 0.38f, 0.75f)), 24, 1.2f * sc);
        if (hoveredBtn == pressIdx) {
            dl->AddCircle(c, capR * 0.42f, ToU32(activeAccent, 0.95f), 20, 1.8f * sc);
        }
    };
    drawStick(dsPt(-0.26f, 0.13f), BtnLStick, BtnL3);
    drawStick(dsPt( 0.26f, 0.13f), BtnRStick, BtnR3);

    // Center PS Emblem & Mute Mic bar
    dl->AddCircleFilled(dsPt(0.0f, 0.12f), u * 0.044f, ToU32(ImVec4(0.10f, 0.13f, 0.20f, 1.0f)), 20);
    dl->AddCircle(dsPt(0.0f, 0.12f), u * 0.044f, ToU32(ImVec4(0.25f, 0.32f, 0.45f, 0.75f)), 20, 1.0f);
    dl->AddRectFilled(dsPt(-0.042f, 0.215f), dsPt(0.042f, 0.238f), ToU32(kColAmber, 0.45f), 2.0f * sc);

    // --- 4. Draw Clean Non-Crossing Leader Lines (Inactive first, Hovered glowing on top) ---
    auto drawLeader = [&](int i, bool isHov) {
        const bool active = specs[i].activeInLayer;
        const bool dimOthers = (hoveredBtn >= 0 && !isHov);
        const ImVec4 baseCol = isHov ? activeAccent
                                     : (specs[i].emphasize ? activeAccent : (active ? ImVec4(0.42f, 0.56f, 0.74f, 1.0f) : kColHairline));
        const float alpha = isHov ? 1.0f : (dimOthers ? (active ? 0.20f : 0.08f) : (active ? (specs[i].emphasize ? 0.78f : 0.48f) : 0.18f));
        const float thick = isHov ? (2.2f * sc) : (specs[i].emphasize ? (1.45f * sc) : (1.15f * sc));
        const ImU32 lineCol = ToU32(baseCol, alpha);
        const ImU32 glowCol = ToU32(baseCol, 0.22f);

        std::vector<ImVec2> pts;
        const ImVec2 anc = btnAnchor[i];
        if (i == BtnTouchpad) {
            pts.push_back(ImVec2(cx, pillMax[i].y));
            pts.push_back(anc);
        } else if (i < BtnTouchpad) {
            // Left column -> PCB-staggered non-crossing leader routing to each DualSense button
            const float px = pillMax[i].x;
            const float py = (pillMin[i].y + pillMax[i].y) * 0.5f;
            pts.push_back(ImVec2(px, py));
            if (i == BtnL2) {
                pts.push_back(ImVec2(px + 34.0f * sc, py));
                pts.push_back(ImVec2(px + 54.0f * sc, anc.y));
            } else if (i == BtnL1) {
                pts.push_back(ImVec2(px + 22.0f * sc, py));
                pts.push_back(ImVec2(px + 40.0f * sc, anc.y));
            } else if (i == BtnCreate) {
                pts.push_back(ImVec2(px + 12.0f * sc, py));
                pts.push_back(ImVec2(px + 28.0f * sc, anc.y));
            } else if (i == BtnDpadUp) {
                pts.push_back(ImVec2(px + 10.0f * sc, py));
                pts.push_back(ImVec2(px + 22.0f * sc, anc.y));
            } else if (i == BtnDpadLeft) {
                pts.push_back(ImVec2(px + 10.0f * sc, py));
                pts.push_back(ImVec2(px + 22.0f * sc, anc.y));
            } else if (i == BtnDpadRight) {
                const float midY = dsPt(-0.56f, -0.095f).y;
                pts.push_back(ImVec2(px + 18.0f * sc, py));
                pts.push_back(ImVec2(px + 36.0f * sc, midY));
                pts.push_back(dsPt(-0.56f, -0.095f));
            } else if (i == BtnDpadDown) {
                pts.push_back(ImVec2(px + 34.0f * sc, py));
                pts.push_back(ImVec2(px + 54.0f * sc, anc.y));
            } else if (i == BtnLStick) {
                pts.push_back(ImVec2(cx - 0.45f * u, py));
            } else if (i == BtnL3) {
                pts.push_back(ImVec2(cx - 0.34f * u, py));
            }
            pts.push_back(anc);
        } else {
            // Right column -> mirrored PCB-staggered non-crossing leader routing
            const float px = pillMin[i].x;
            const float py = (pillMin[i].y + pillMax[i].y) * 0.5f;
            pts.push_back(ImVec2(px, py));
            if (i == BtnR2) {
                pts.push_back(ImVec2(px - 34.0f * sc, py));
                pts.push_back(ImVec2(px - 54.0f * sc, anc.y));
            } else if (i == BtnR1) {
                pts.push_back(ImVec2(px - 22.0f * sc, py));
                pts.push_back(ImVec2(px - 40.0f * sc, anc.y));
            } else if (i == BtnOptions) {
                pts.push_back(ImVec2(px - 12.0f * sc, py));
                pts.push_back(ImVec2(px - 28.0f * sc, anc.y));
            } else if (i == BtnTri) {
                pts.push_back(ImVec2(px - 10.0f * sc, py));
                pts.push_back(ImVec2(px - 22.0f * sc, anc.y));
            } else if (i == BtnCir) {
                pts.push_back(ImVec2(px - 10.0f * sc, py));
                pts.push_back(ImVec2(px - 22.0f * sc, anc.y));
            } else if (i == BtnSqr) {
                const float midY = dsPt(0.56f, -0.075f).y;
                pts.push_back(ImVec2(px - 18.0f * sc, py));
                pts.push_back(ImVec2(px - 36.0f * sc, midY));
                pts.push_back(dsPt(0.56f, -0.075f));
            } else if (i == BtnCrs) {
                pts.push_back(ImVec2(px - 34.0f * sc, py));
                pts.push_back(ImVec2(px - 54.0f * sc, anc.y));
            } else if (i == BtnRStick) {
                pts.push_back(ImVec2(cx + 0.45f * u, py));
            } else if (i == BtnR3) {
                pts.push_back(ImVec2(cx + 0.34f * u, py));
            }
            pts.push_back(anc);
        }

        if (isHov) {
            dl->AddPolyline(pts.data(), static_cast<int>(pts.size()), glowCol, ImDrawFlags_None, 5.5f * sc);
        }
        dl->AddPolyline(pts.data(), static_cast<int>(pts.size()), lineCol, ImDrawFlags_None, thick);

        // Endpoint dot directly on the DualSense button (+ glowing halo on hover)
        if (isHov) {
            dl->AddCircle(anc, 9.5f * sc, ToU32(activeAccent, 0.35f), 20, 2.2f * sc);
            dl->AddCircle(anc, 6.2f * sc, ToU32(activeAccent, 0.95f), 20, 1.6f * sc);
        }
        dl->AddCircleFilled(anc, isHov ? (3.5f * sc) : (2.3f * sc), lineCol, 12);
    };

    for (int i = 0; i < BtnCount; ++i) {
        if (i != hoveredBtn) drawLeader(i, false);
    }
    if (hoveredBtn >= 0) {
        drawLeader(hoveredBtn, true);
    }

    // --- 5. Draw Crisp Callout Pills (Keycap / Vector Icon + Localized Action Text) ---
    PushFontSafe(s_fonts.small ? s_fonts.small : s_fonts.body);
    for (int i = 0; i < BtnCount; ++i) {
        const CalloutSpec& sp = specs[i];
        const bool isHov = (i == hoveredBtn);
        const bool dimOthers = (hoveredBtn >= 0 && !isHov);
        const ImVec2 p0 = pillMin[i];
        const ImVec2 p1 = pillMax[i];
        const float ph = p1.y - p0.y;

        const float visAlpha = isHov ? 1.0f : (dimOthers ? (sp.activeInLayer ? 0.55f : 0.30f) : (sp.activeInLayer ? 1.0f : 0.42f));
        const ImVec4 pillBg = isHov
                                  ? ImVec4(activeAccent.x * 0.16f, activeAccent.y * 0.16f, activeAccent.z * 0.16f, 0.96f)
                                  : (sp.emphasize ? ImVec4(activeAccent.x * 0.08f, activeAccent.y * 0.08f, activeAccent.z * 0.08f, 0.94f)
                                                  : ImVec4(0.055f, 0.075f, 0.118f, 0.95f));
        const ImVec4 pillBd = isHov ? activeAccent : (sp.emphasize ? activeAccent : kColHairline);
        const float bdAlpha = isHov ? 0.95f : (sp.emphasize ? 0.58f : 0.85f) * visAlpha;

        dl->AddRectFilled(p0, p1, ToU32(pillBg, visAlpha), 5.0f * sc);
        dl->AddRect(p0, p1, ToU32(pillBd, bdAlpha), 5.0f * sc, 0, isHov ? 1.5f : 1.0f);

        // Compute inner micro-badge width (symbol or concise keycap text)
        const bool isSymbol = (sp.iconKind != DsIconKind::Text);
        const float badgeH = ph - 6.0f * sc;
        const float badgeW = isSymbol
                                 ? std::max(24.0f * sc, badgeH + 4.0f * sc)
                                 : std::clamp(ImGui::CalcTextSize(sp.badgeText).x + 12.0f * sc, 28.0f * sc, 78.0f * sc);

        ImVec2 bMin{}, bMax{};
        ImVec2 txtMin{}, txtMax{};
        bool alignRight = false;
        if (i < BtnTouchpad) {
            // Left column: [Action Text (right-aligned)] [Keycap Badge] -> leader line
            bMax = ImVec2(p1.x - 4.0f * sc, p1.y - 3.0f * sc);
            bMin = ImVec2(bMax.x - badgeW, p0.y + 3.0f * sc);
            txtMin = ImVec2(p0.x + 8.0f * sc, p0.y);
            txtMax = ImVec2(bMin.x - 7.0f * sc, p1.y);
            alignRight = true;
        } else {
            // Right column & Touchpad: leader line <- [Keycap Badge] [Action Text (left-aligned)]
            bMin = ImVec2(p0.x + 4.0f * sc, p0.y + 3.0f * sc);
            bMax = ImVec2(bMin.x + badgeW, p1.y - 3.0f * sc);
            txtMin = ImVec2(bMax.x + 8.0f * sc, p0.y);
            txtMax = ImVec2(p1.x - 7.0f * sc, p1.y);
            alignRight = false;
        }

        // Draw keycap badge
        const ImVec4 capBg = isHov ? ImVec4(activeAccent.x * 0.25f, activeAccent.y * 0.25f, activeAccent.z * 0.25f, 1.0f)
                                   : kColBgElevated;
        dl->AddRectFilled(bMin, bMax, ToU32(capBg, visAlpha), 4.0f * sc);
        dl->AddRect(bMin, bMax, ToU32(isHov ? activeAccent : sp.symbolCol, (isHov ? 0.85f : 0.42f) * visAlpha), 4.0f * sc, 0, 1.0f);

        const ImVec2 bCenter((bMin.x + bMax.x) * 0.5f, (bMin.y + bMax.y) * 0.5f);
        if (isSymbol) {
            DrawPsSymbol(dl, sp.iconKind, bCenter, std::min(badgeW, badgeH) * 0.30f, ToU32(sp.symbolCol, visAlpha), 1.55f * sc);
        } else {
            const ImVec2 btSz = ImGui::CalcTextSize(sp.badgeText);
            dl->AddText(ImVec2(std::round(bCenter.x - btSz.x * 0.5f), std::round(bCenter.y - btSz.y * 0.5f)),
                        ToU32(isHov ? kColTextPrimary : sp.symbolCol, visAlpha), sp.badgeText);
        }

        // Draw action text cleanly clipped inside pill
        const ImVec2 atSz = ImGui::CalcTextSize(sp.actionText);
        const float textY = std::round(p0.y + (ph - atSz.y) * 0.5f);
        float textX = alignRight ? std::max(txtMin.x, txtMax.x - atSz.x) : txtMin.x;
        const ImVec4 txtCol = isHov ? kColTextPrimary : (sp.emphasize ? activeAccent : (sp.activeInLayer ? kColTextPrimary : kColTextMuted));
        dl->PushClipRect(txtMin, txtMax, true);
        dl->AddText(ImVec2(std::round(textX), textY), ToU32(txtCol, visAlpha), sp.actionText);
        dl->PopClipRect();
    }
    ImGui::PopFont();

    // --- 6. Bottom Contextual Info / Mirror, Shifter & Menu Detail Bar ---
    ImGui::Dummy(ImVec2(0.0f, 3.0f * sc));
    const ImVec2 barP0 = ImGui::GetCursorScreenPos();
    const ImVec2 barP1(barP0.x + canvasW, barP0.y + detailBarH);
    const StrId barTextIds[4] = {
        StrId::ShortcutsDiagramHint,
        StrId::ShortcutsL1DetailBar,
        StrId::ShortcutsR1DetailBar,
        StrId::ShortcutsMenuDetailBar,
    };
    const StrId barTextId = barTextIds[layer];
    const ImVec4 barAccent = (layer == 0) ? kColTextMuted : activeAccent;
    dl->AddRectFilled(barP0, barP1,
                      ToU32((layer == 0) ? kColBgCanvas
                                         : ImVec4(activeAccent.x * 0.10f, activeAccent.y * 0.10f, activeAccent.z * 0.10f, 0.92f)),
                      4.0f * sc);
    dl->AddRect(barP0, barP1, ToU32(barAccent, (layer == 0) ? 0.30f : 0.48f), 4.0f * sc, 0, 1.0f);

    PushFontSafe(s_fonts.small ? s_fonts.small : s_fonts.body);
    const char* barTxt = Tr(barTextId, lang);
    const ImVec2 barTSz = ImGui::CalcTextSize(barTxt);
    const float barTx = std::round(barP0.x + std::max(10.0f * sc, (canvasW - barTSz.x) * 0.5f));
    const float barTy = std::round(barP0.y + (detailBarH - barTSz.y) * 0.5f);
    dl->PushClipRect(ImVec2(barP0.x + 6.0f * sc, barP0.y), ImVec2(barP1.x - 6.0f * sc, barP1.y), true);
    dl->AddText(ImVec2(barTx, barTy), ToU32((layer == 0) ? kColTextMuted : kColTextPrimary, 0.95f), barTxt);
    dl->PopClipRect();
    ImGui::PopFont();
    ImGui::Dummy(ImVec2(canvasW, detailBarH));

    ImGui::EndChild();
    ImGui::PopStyleVar(2);
    ImGui::PopStyleColor(2);
}

} // namespace

void HubUi::SetHideToTrayCallback(std::function<void()> onHideToTray) {
    s_onHideToTray = std::move(onHideToTray);
}

void HubUi::Initialize(float dpiScale, void* logoSrv, const UiFonts& fonts) {
    s_dpiScale = (dpiScale > 0.5f) ? dpiScale : 1.0f;
    s_logoSrv = logoSrv;
    s_fonts = fonts;

    ImGuiStyle& style = ImGui::GetStyle();
    ImGui::StyleColorsDark(&style);
    style.WindowRounding = 0.0f;
    style.ChildRounding = 6.0f;
    style.FrameRounding = 4.0f;
    style.GrabRounding = 4.0f;
    style.PopupRounding = 6.0f;
    style.ScrollbarRounding = 4.0f;
    style.TabRounding = 0.0f;
    style.WindowBorderSize = 0.0f;
    style.ChildBorderSize = 1.0f;
    style.FrameBorderSize = 1.0f;
    style.PopupBorderSize = 1.0f;
    style.WindowPadding = ImVec2(16.0f, 12.0f);
    style.FramePadding = ImVec2(9.0f, 5.0f);
    style.ItemSpacing = ImVec2(8.0f, 6.0f);
    style.ScrollbarSize = 11.0f;
    style.ScaleAllSizes(s_dpiScale);

    style.Colors[ImGuiCol_Text] = kColTextPrimary;
    style.Colors[ImGuiCol_TextDisabled] = kColTextDim;
    style.Colors[ImGuiCol_WindowBg] = kColBgCanvas;
    style.Colors[ImGuiCol_ChildBg] = ImVec4(0.0f, 0.0f, 0.0f, 0.0f);
    style.Colors[ImGuiCol_PopupBg] = ImVec4(0.055f, 0.075f, 0.115f, 0.98f);
    style.Colors[ImGuiCol_Border] = kColHairline;
    style.Colors[ImGuiCol_BorderShadow] = ImVec4(0.0f, 0.0f, 0.0f, 0.0f);
    style.Colors[ImGuiCol_FrameBg] = kColBgPanel;
    style.Colors[ImGuiCol_FrameBgHovered] = kColBgElevated;
    style.Colors[ImGuiCol_FrameBgActive] = kColCyanDim;
    style.Colors[ImGuiCol_Button] = kColBgPanel;
    style.Colors[ImGuiCol_ButtonHovered] = kColBgElevated;
    style.Colors[ImGuiCol_ButtonActive] = kColCyanDim;
    style.Colors[ImGuiCol_Header] = kColCyanDim;
    style.Colors[ImGuiCol_HeaderHovered] = ImVec4(0.07f, 0.34f, 0.50f, 0.85f);
    style.Colors[ImGuiCol_HeaderActive] = kColCyanDim;
    style.Colors[ImGuiCol_Separator] = kColHairline;
    style.Colors[ImGuiCol_ScrollbarBg] = ImVec4(0.03f, 0.04f, 0.06f, 0.45f);
    style.Colors[ImGuiCol_ScrollbarGrab] = kColHairline;
    style.Colors[ImGuiCol_ScrollbarGrabHovered] = kColCyanDim;

    RefreshGameAndProfiles();
    s_setupStatusLog = Tr(StrId::InstallerReadyMsg);
}

void HubUi::SetFonts(const UiFonts& fonts) {
    s_fonts = fonts;
}

void HubUi::RenderFrame() {
    const float sc = s_dpiScale;
    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(viewport->Pos);
    ImGui::SetNextWindowSize(viewport->Size);

    const ImGuiWindowFlags winFlags = ImGuiWindowFlags_NoTitleBar |
                                      ImGuiWindowFlags_NoResize |
                                      ImGuiWindowFlags_NoMove |
                                      ImGuiWindowFlags_NoCollapse |
                                      ImGuiWindowFlags_NoBringToFrontOnFocus;

    ImGui::Begin("ETS2_DualSense_Extender_Main", nullptr, winFlags);
    PushFontSafe(s_fonts.body);

    const RuntimeSnapshot snap = HapticEngine::Instance().GetSnapshot();
    AppSettings cfg = SettingsStore::Get();
    const Language lang = cfg.language;
    bool changed = false;
    bool flushImmediate = false;

    RenderTopBrandBar(snap, cfg, changed, flushImmediate, sc);
    DrawHorizontalHairline(4.0f * sc, 0.0f, 0.95f);

    RenderTelemetryDeck(snap, lang, sc);
    DrawHorizontalHairline(0.0f, 2.0f * sc, 0.95f);

    RenderUnderlineTabBar(lang, sc);

    const float footerH = 38.0f * sc;
    const float bodyH = std::max(240.0f * sc, ImGui::GetContentRegionAvail().y - footerH);
    const float totalW = ImGui::GetContentRegionAvail().x;
    const float colW = std::max(430.0f * sc, (totalW - 22.0f * sc) * 0.5f);

    ImGui::BeginChild("WorkspaceBody", ImVec2(0.0f, bodyH), ImGuiChildFlags_None);
    {
        ControlRowContext ctx{lang, sc, changed, flushImmediate};
        switch (s_activeTab) {
            case 0: RenderTriggersTab(ctx, cfg, colW, sc); break;
            case 1: RenderShifterEngineTab(ctx, snap, cfg, colW, sc); break;
            case 2: RenderRoadCabinAudioTab(ctx, snap, cfg, colW, sc); break;
            case 3: RenderLedsTab(ctx, snap, cfg, colW, sc); break;
            case 4: RenderColorStudioTab(ctx, cfg, colW, sc); break;
            case 5: RenderSetupTab(cfg, colW, sc); break;
            case 6: RenderShortcutsTab(lang, totalW, bodyH, sc); break;
            default: s_activeTab = 0; break;
        }
    }
    ImGui::EndChild();

    if (changed) {
        SettingsStore::Set(cfg);
    }
    if (flushImmediate) {
        SettingsStore::SaveIfDirty();
    }

    // Quiet slim utility footer separated by crisp 1px hairline
    DrawHorizontalHairline(2.0f * sc, 5.0f * sc, 0.85f);
    PushFontSafe(s_fonts.small ? s_fonts.small : s_fonts.body);
    ImGui::TextColored(kColTextMuted, "%s", Tr(StrId::FooterNote, lang));
    ImGui::PopFont();

    const float resetW = CalcSmallBtnWidth(Tr(StrId::ResetDefaultsBtn, lang), 146.0f * sc, 22.0f * sc);
    ImGui::SameLine();
    ImGui::SetCursorPosX(ImGui::GetWindowContentRegionMax().x - resetW - 24.0f * sc);
    if (DrawHairlineTryBtn("##reset", Tr(StrId::ResetDefaultsBtn, lang), resetW, 22.0f * sc, true)) {
        const Language keepLang = cfg.language;
        cfg = AppSettings{};
        cfg.language = keepLang;
        SettingsStore::Set(cfg);
        SettingsStore::SaveIfDirty();
    }
    DrawHelpDot(Tr(StrId::TipResetDefaults, lang), sc);

    ImGui::PopFont();
    ImGui::End();
}
