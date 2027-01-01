#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/.."
if [[ -f .source-release.json ]]; then
    test -f vendor/engine/CMakeLists.txt && test -f vendor/raylib/CMakeLists.txt
else
    git submodule update --init --recursive
fi
python3 scripts/apply-patch-series.py vendor/engine \
    patches/engine-integration.patch patches/engine-build-paths.patch \
    patches/engine-audio-web.patch patches/engine-display-layout.patch \
    patches/engine-wallpaper-placement.patch patches/engine-live-controls.patch \
    patches/engine-scene-interaction.patch patches/engine-project-controls.patch \
    patches/engine-web-compatibility.patch patches/engine-sound-controls.patch \
    patches/engine-transitions-media-text.patch \
    patches/engine-stable-transitions-image-controls.patch \
    patches/engine-custom-animation-image-transform.patch \
    patches/engine-transition-handoff.patch \
    patches/engine-compositor-transitions.patch \
    patches/engine-live-audio-mute.patch \
    patches/engine-zoom-out.patch \
    patches/engine-output-hotplug.patch \
    patches/engine-visible-fullscreen.patch \
    patches/engine-fullscreen-policy.patch \
    patches/engine-native-login.patch \
    patches/engine-native-login-refinements.patch \
    patches/engine-login-session-menu.patch \
    patches/engine-efficient-rendering.patch \
    patches/engine-render-quality.patch \
    patches/engine-gpu-budget.patch \
    patches/engine-login-responsive.patch \
    patches/engine-session-audio.patch \
    patches/engine-startup-frame.patch \
    patches/engine-startup-outputs.patch \
    patches/engine-login-hotplug.patch \
    patches/engine-readiness-media.patch \
    patches/engine-web-isolation.patch \
    patches/engine-particle-shader-includes.patch \
    patches/engine-video-cadence.patch \
    patches/engine-native-image.patch \
    patches/engine-effect-trailing-commas.patch
python3 scripts/apply-patch-series.py vendor/raylib patches/raylib-app-id.patch patches/raylib-idle-wait.patch patches/raylib-input-edges.patch patches/raylib-window-init.patch patches/raylib-idle-deadline.patch \
    patches/raylib-wheel-accumulation.patch
prefix_args=()
if [[ -d local/sysroot/usr ]]; then prefix_args+=("-DCMAKE_PREFIX_PATH=$PWD/local/sysroot/usr"); fi
cmake -S vendor/engine -B build-engine -G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF "-DCMAKE_C_FLAGS=-ffile-prefix-map=\"$PWD\"=." "-DCMAKE_CXX_FLAGS=-ffile-prefix-map=\"$PWD\"=." "${prefix_args[@]}"
cmake --build build-engine --target linux-wallpaperengine-lib -j "${BUILD_JOBS:-6}"
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release "${prefix_args[@]}"
cmake --build build -j "${BUILD_JOBS:-6}"
ctest --test-dir build --output-on-failure
