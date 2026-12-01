# Third-party licenses

Frame Mic Tuner's own code is MIT licensed (see [LICENSE](LICENSE)). That license does not cover the third-party parts listed below.

## Bundled in this repository

### OpenVR header (`third_party/openvr/openvr.h`)

- From the [OpenVR SDK](https://github.com/ValveSoftware/openvr) 2.15.6 (tag `v2.15.6`, `headers/openvr.h`), unchanged
- License: BSD-3-Clause, Copyright (c) 2015, Valve Corporation
- Full text: [third_party/openvr/LICENSE](third_party/openvr/LICENSE) (the SDK's `LICENSE` at that tag)

The BSD-3-Clause license does not allow using Valve's name to endorse or promote this project. Frame Mic Tuner is not affiliated with or endorsed by Valve Corporation.

### Language icon (`assets/heroicons-language-16-solid.svg`)

- The `language` icon (16 × 16, solid) from [Heroicons](https://github.com/tailwindlabs/heroicons) by Tailwind Labs, taken from [Iconify](https://icon-sets.iconify.design/heroicons/language-16-solid/) (`heroicons:language-16-solid`), unchanged. Its path data is also built into the program (`src/mic_panel.cpp`), which draws it next to the language menu at the bottom left
- License: MIT, Copyright (c) Tailwind Labs, Inc.
- Full text:

```
MIT License

Copyright (c) Tailwind Labs, Inc.

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```

### Update helper (`vendor/frame-updater/`)

- A copy of the author's own update helper, shared with the author's other Steam Frame apps. It is not third-party code
- License: MIT, the same as this repository ([LICENSE](LICENSE))

### Shared UI parts (`vendor/frame-ui/`)

- A copy of the author's own UI parts (colors, sizes, buttons, cards and the text tables), shared with the author's other Steam Frame panels. It is not third-party code
- License: MIT, the same as this repository ([LICENSE](LICENSE))

### List of the author's other apps (`vendor/frame-apps/`)

- A copy of the author's own code for the "Apps & updates" list of the author's other Steam Frame apps, shared with those apps. It includes the icon PNGs of those apps, which are built into the program. It is not third-party code
- License: MIT, the same as this repository ([LICENSE](LICENSE))

### Echo canceller settings (`contrib/denoise/frame-mic-denoise.conf`)

- The `aec.args` values of the second echo canceller (the WebRTC options, such as the `webrtc.aec3.*` filter lengths) were copied from SteamOS's own echo canceller config on the headset (`/etc/pipewire/microphone-filter-chain/microphone-filter-chain-echo-cancel-cpu.conf`, the main `echo_cancel_*` canceller), with only `webrtc.gain_control2.enabled` changed to `false`, so that it behaves like SteamOS's apart from the automatic gain control. Only these setting names and values were copied, not the file. The rest of the config is this project's own (MIT)

## Not bundled: libraries used from the headset

The build links dynamically against these libraries, which are already installed on SteamOS (or come with SteamVR). None of their code is included in this repository or in the release tar.gz: the prebuilt binary in a release (`frame-mic-tuner-<version>.tar.gz`) links to the copies already on the headset and ships with this file, [LICENSE](LICENSE) and [third_party/openvr/LICENSE](third_party/openvr/LICENSE). The licenses below were checked against the packages installed on a Steam Frame (SteamOS, `pacman -Qi`, 2026-09-27).

| Library | Provided by | License |
|---|---|---|
| `libopenvr_api.so` | SteamVR (`/opt/steamvr/bin/linuxarm64/`), installed on the headset as part of SteamVR | Part of SteamVR, used under Valve's terms. The same library in the OpenVR SDK is BSD-3-Clause |
| cairo | SteamOS package `cairo` 1.18.0 | LGPL-2.1-only OR MPL-1.1 |
| FreeType | SteamOS package `freetype2` 2.13.2 | FreeType License (FTL) OR GPL-2.0-or-later (the package metadata says "GPL"; FreeType is dual-licensed, see its `LICENSE.TXT`) |
| libpipewire-0.3 | SteamOS package `libpipewire` 1.6.8 | MIT |
| Vulkan loader (`libvulkan.so.1`) | SteamOS package `vulkan-icd-loader` 1.4.309 | Apache-2.0 |

cairo is only linked dynamically, which keeps its LGPL option satisfied.

The steady-noise remover (`frame-mic-denoise.so`, from `src/denoise/`) is this project's own code. It is a LADSPA 1.1 plugin: the plugin interface's structures and constants are declared in `src/denoise/ladspa_denoise.cpp` to match that format, and no code or header from the LADSPA SDK is included. It is loaded by PipeWire's filter-chain module (`/usr/bin/pipewire`, already on the headset).

## Not bundled: font

The panel is drawn with the headset's own Noto Sans CJK (`/usr/share/fonts/noto-cjk/`, SteamOS package `noto-fonts-cjk`), licensed under the SIL Open Font License 1.1. No font files are included in this repository.

## Programs called at run time

The app runs `wpctl`, `pw-link`, `pw-dump`, `pw-cli`, `pw-metadata` (part of PipeWire / WirePlumber), `systemctl` (systemd, including `systemctl --user is-active` for the list of the author's other apps), `curl` (to fetch that list and the apps' icons from frame.sasaken1102s.net) and `konsole` (which runs `sh -c` with an installer command, only after you confirm installing another app) as separate programs with fixed arguments (`vendor/frame-apps/cpp/frame_apps.cpp`). The bundled update script (`vendor/frame-updater/`, by the same author and covered by this repository's MIT license) runs `curl`, `tar`, `sha256sum` and `systemd-run`. None of them are linked or bundled.
