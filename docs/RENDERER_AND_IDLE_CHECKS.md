# Renderer readiness, transitions and idle CPU

These opt-in checks use hidden windows on a graphical Linux session. Keep
the executable and its matching engine library together. With an unstaged
build, set `LD_LIBRARY_PATH` to that build's runtime directories. Never point
one build at another build's engine when comparing revisions.

## Reproduce the checks

Use Python 3, Pillow, FFmpeg, dbus-run-session, dbus-python and PyGObject.
The renderer fixtures generate local video, audio and scene files. The private
bus has no service activation directories. The scripts do not apply a desktop
wallpaper or send input to the user's desktop.

```sh
app=build/wallpaper-lab
python3 tests/renderer_readiness_media.py --app "$app" --output local/readiness
python3 tests/renderer_readiness_media.py --app "$app" --output local/transitions --transition-repeats 3
python3 tests/selector_idle_benchmark.py --app "$app" --output local/selector-idle
```

The optional script callback check additionally needs Wallpaper Engine's base
assets, including `models/util/solidlayer.json`. Set `WALLPAPER_LAB_TEST_ASSETS`
if the default Steam asset directory differs.

```sh
python3 tests/media_metadata_integration.py "$app" local/media-script
```

## Local measurements on 2026-12-26

This is a small laboratory sample from one NVIDIA Wayland session. Compare
like workloads on the same host. The numbers are observations, not release
thresholds or estimates for other hardware.

| Renderer metric | Before | After |
| --- | ---: | ---: |
| Invalid projects signaling ready, out of 3 | 3 | 0 |
| Scene position reads over 4.5 seconds, player available and access allowed | 269 | 3 |
| Median frames per transition | 19 | 43 |
| Median of the largest frame gap in each transition | 40.02 ms | 17.28 ms |
| Worst observed frame gap | 224.75 ms | 18.02 ms |
| Median transition duration, 700 ms requested | 720.02 ms | 705.93 ms |

The renderer used a 320 × 180 hidden window, 60 FPS limit, zero volume and
audio processing disabled. The transition comparison alternated the previous
and updated renderers for three passes over eight effects per build, using a
green snapshot and a red 25 FPS clip. The final pixel was checked for every
run. The trace measures compositor timing inside the renderer. It cannot
measure monitor presentation, end-to-end application latency or audio sync.

The invalid inputs were empty, corrupt and audio-only MP4 files. Each exited
with an error before writing a readiness PID. The valid video rendered and
made no MPRIS requests even with metadata enabled. A default scene ignored
a stale environment variable, and an opted-in scene continued without a bus.
A separate test delayed the first position response for 1.6 seconds. The
700 ms transition completed while the response was still pending. The
script fixture verified multilingual track data and timeline values in
seconds. No live player or personal media was used.

| Hidden selector CPU, percent of one logical core | Before | After |
| --- | ---: | ---: |
| Normal | 5.6% | 0.8% |
| Simple | 5.4% | 0.8% |

Each mode used 100 synthetic projects with static 320 × 180 previews,
a 1440 × 900 library window, design 0, palette 14, one page and state
tracing enabled. The harness waited three seconds after the first state
snapshot, then sampled process user and system ticks for five seconds.
The renderer was inactive. The test verifies that the idle selector still
publishes timer-driven updates. A separate hidden GLFW check woke a
500 ms wait with a posted empty event. Visible-window input latency,
GPU power and multi-monitor behavior need separate measurements.
