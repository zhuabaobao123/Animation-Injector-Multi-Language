#include "PCH.h"
#include "ui/SettingsMenu.h"
#include "Settings.h"
#include "runtime/ActionLinks.h"
#include "runtime/InputSink.h"
#include <cstring>

namespace AnimationInjector::SettingsMenu {
namespace {
// The framework's exports (3.x): its own AddSectionItem, and Dear ImGui under cimgui's names.
struct Api {
    void (*AddSectionItem)(const char* path, void (*render)());
    void (*SeparatorText)(const char* label);
    void (*TextDisabled)(const char* format, ...);
    bool (*Checkbox)(const char* label, bool* value);
    bool (*Combo)(const char* label, int* current, const char* itemsSeparatedByZeros, int maxHeightInItems);
    bool (*SliderFloat)(const char* label, float* value, float min, float max, const char* format, int flags);
    bool (*IsItemDeactivatedAfterEdit)();
    bool (*IsItemHovered)(int flags);
    void (*SetTooltip)(const char* format, ...);

    bool Load() {
        const auto module = ::GetModuleHandleW(L"SKSEMenuFramework.dll");
        if (!module) return false;
        const auto find = [&](auto& function, const char* name) {
            function = reinterpret_cast<std::remove_reference_t<decltype(function)>>(
                reinterpret_cast<void*>(::GetProcAddress(module, name)));
            if (!function) logger::warn("[Menu] SKSE Menu Framework has no {}: no settings page", name);
            return function != nullptr;
        };
        return find(AddSectionItem, "AddSectionItem") && find(SeparatorText, "igSeparatorText") &&
               find(TextDisabled, "igTextDisabled") && find(Checkbox, "igCheckbox") && find(Combo, "igCombo_Str") &&
               find(SliderFloat, "igSliderFloat") && find(IsItemDeactivatedAfterEdit, "igIsItemDeactivatedAfterEdit") &&
               find(IsItemHovered, "igIsItemHovered") && find(SetTooltip, "igSetTooltip");
    }
};
Api api{};
constexpr int kAlwaysClamp = 1 << 4;  // ImGuiSliderFlags_AlwaysClamp: a typed number keeps to the range

// The page is drawn on the render thread: a change is applied, and the file written, on the main thread.
void Change(const SettingItem& item, float value) {
    SKSE::GetTaskInterface()->AddTask([&item, value] {
        FrameworkSettings::Get().Set(item, value);
        ApplyPressTiming();
    });
}
void Save(const SettingItem& item) {
    SKSE::GetTaskInterface()->AddTask([&item] { FrameworkSettings::Get().Save(item); });
}
std::string TranslateChoices(const char* choices) {
    std::string result;
    for (const char* text = choices; *text; text += std::strlen(text) + 1) {
        result += _T(text);
        result.push_back('\0');
    }
    return result;
}
void Render() {
    const auto& settings = FrameworkSettings::Get();
    for (const auto& item : FrameworkSettings::Items()) {
        if (item.group) api.SeparatorText(_T(item.group));
        const float value = settings.Value(item);
        if (item.choices) {
            int choice = static_cast<int>(value);
            if (api.Combo(_T(item.label), &choice, TranslateChoices(item.choices).c_str(), -1)) {
                Change(item, static_cast<float>(choice));
                Save(item);
            }
        } else if (item.IsFlag()) {
            bool on = value != 0.0f;
            if (api.Checkbox(_T(item.label), &on)) {
                Change(item, on ? 1.0f : 0.0f);
                Save(item);
            }
        } else {
            float number = value;
            if (api.SliderFloat(_T(item.label), &number, item.min, item.max, _T("%.2f s"), kAlwaysClamp))
                Change(item, number);
            if (api.IsItemDeactivatedAfterEdit()) Save(item);  // once let go, not at every step
        }
        if (api.IsItemHovered(0)) api.SetTooltip("%s", _T(item.help));
    }
    api.TextDisabled("%s", _T("* Applies after restarting the game"));
}
}

void ApplyPressTiming() {
    const PressKinds::Timing timing{FrameworkSettings::Get().pressHoldTime, FrameworkSettings::Get().pressDoubleWindow};
    InputSink::Get()->SetPressTiming(timing);
    // A running action's key transitions tell their presses apart with the same times.
    ActionLinks::SetPressTiming(timing);
}
void Register() {
    if (!api.Load()) return;
    api.AddSectionItem(_T("Animation Injector/Settings"), Render);
    logger::info("[Menu] settings page added to SKSE Menu Framework");
}
}  // namespace AnimationInjector::SettingsMenu
