# SPDX-License-Identifier: Apache-2.0
#
# PlatformIO pre-build script. PlatformIO only re-runs CMake when the root or
# src CMakeLists.txt or an sdkconfig file changes, so new images or fonts from
# an LVGL Pro export would be missing at link time ("undefined reference to
# img_..._data"). When one of the files below is newer than the last CMake run,
# drop its cache file so that PlatformIO configures the build again.
from pathlib import Path

Import("env")  # noqa: F821 (provided by PlatformIO)

project = Path(env.subst("$PROJECT_DIR"))  # noqa: F821
cache = Path(env.subst("$BUILD_DIR")) / "CMakeCache.txt"  # noqa: F821

watched = [
    project / "ui/budgie_ui/file_list_gen.cmake",
    project / "ui/budgie_ui/user_config.cmake",
    *project.glob("boards/*/board/CMakeLists.txt"),
    *project.glob("boards/*/board/idf_component.yml"),
]

if cache.is_file():
    configured = cache.stat().st_mtime
    changed = [f for f in watched if f.is_file() and f.stat().st_mtime > configured]
    if changed:
        print("Build setup changed, configuring again: " + ", ".join(f.name for f in changed))
        cache.unlink()
