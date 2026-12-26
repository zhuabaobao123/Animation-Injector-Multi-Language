# Localization build — modifications

This tree is based on **Animation Injector 1.2.4** (upstream commit
`a6e84423979283a4c61235af7c4925aba35c1b82`) and is distributed under the same
license, **GNU GPL-3.0-or-later** (see `LICENSE`).

Changes made for the multi-language localization release:

- Added `src/Localization.h` and `src/Localization.cpp`: reads a flat
  `AnimationInjector.json` placed next to `AnimationInjector.dll` and returns
  the original English key when a translation or the file is missing.
- `src/PCH.h`: added the `_T(s)` macro; `src/main.cpp`: loads the JSON after
  logging is set up.
- `src/ui/SettingsMenu.cpp`, `src/ui/LoadingMenu.cpp`, `src/ui/QteMenu.cpp`:
  wrapped visible strings for translation (`_T()`, `FormatText()`), without
  translating key names, log lines or internal identifiers.
- `CMakeLists.txt`: added RapidJSON and `/utf-8` for the main target.
- `vcpkg.json`: added `rapidjson`.
- `dist/lang/`: translations for English, Simplified Chinese,
  Traditional Chinese, Japanese, Korean, Russian, French, German and Spanish.

Release page: https://www.nexusmods.com/skyrimspecialedition/mods/205476

No gameplay logic, record data or hook addresses were changed from 1.2.4.
