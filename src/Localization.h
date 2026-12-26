#pragma once

namespace Localization {
// Loads AnimationInjector.json beside the DLL (flat {"English": "translation"}).
// A missing file leaves the English UI untouched.
void Load();
// Returns the translation for a_key, or a_key itself when no entry exists.
[[nodiscard]] const char* Translate(const char* a_key);
}
