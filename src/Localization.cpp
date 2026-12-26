#include "PCH.h"
#include "Localization.h"
#include <mutex>
// Windows.h (via the PCH) defines GetObject as a macro; RapidJSON's Document::GetObject() needs the name.
#undef GetObject
#include <rapidjson/document.h>

namespace {
struct TransparentStringHash {
    using is_transparent = void;
    std::size_t operator()(std::string_view a_text) const noexcept {
        return std::hash<std::string_view>{}(a_text);
    }
};
std::mutex s_lock;
std::unordered_map<std::string, std::string, TransparentStringHash, std::equal_to<>> s_cache;
bool s_loaded = false;
bool s_failed = false;

std::filesystem::path TranslationPath() {
    wchar_t path[MAX_PATH]{};
    const HMODULE module = ::GetModuleHandleW(L"AnimationInjector.dll");
    if (!module || !::GetModuleFileNameW(module, path, MAX_PATH)) return {};
    std::filesystem::path result{path};
    result.replace_extension(L".json");
    return result;
}
}  // namespace

namespace Localization {
void Load() {
    std::lock_guard lock{s_lock};
    if (s_loaded || s_failed) return;
    s_loaded = true;

    const auto path = TranslationPath();
    if (path.empty()) {
        s_failed = true;
        return;
    }
    std::error_code error;
    if (!std::filesystem::exists(path, error)) {
        logger::info("[Localization] AnimationInjector.json not found; English UI");
        return;
    }
    std::ifstream in{path, std::ios::binary};
    if (!in) {
        logger::warn("[Localization] cannot open AnimationInjector.json; English UI");
        s_failed = true;
        return;
    }
    std::string content{std::istreambuf_iterator<char>{in}, std::istreambuf_iterator<char>{}};
    if (content.size() >= 3 && static_cast<unsigned char>(content[0]) == 0xEF &&
        static_cast<unsigned char>(content[1]) == 0xBB && static_cast<unsigned char>(content[2]) == 0xBF)
        content.erase(0, 3);

    rapidjson::Document doc;
    if (doc.Parse(content.data(), content.size()).HasParseError() || !doc.IsObject()) {
        logger::error("[Localization] AnimationInjector.json parse error at offset {}; English UI", doc.GetErrorOffset());
        s_failed = true;
        return;
    }
    for (const auto& member : doc.GetObject()) {
        if (!member.value.IsString()) continue;
        const std::string key{member.name.GetString(), member.name.GetStringLength()};
        const std::string value{member.value.GetString(), member.value.GetStringLength()};
        if (!s_cache.emplace(key, value).second)
            logger::warn("[Localization] duplicate key in AnimationInjector.json: {}", key);
    }
    logger::info("[Localization] loaded {} entries", s_cache.size());
}

const char* Translate(const char* a_key) {
    if (!a_key) return a_key;
    std::lock_guard lock{s_lock};
    const auto it = s_cache.find(a_key);
    return it != s_cache.end() ? it->second.c_str() : a_key;
}
}  // namespace Localization
