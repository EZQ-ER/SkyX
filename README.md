<p align="center"><img src="brand/skyx-app-icon-512.png" alt="SkyX app icon" width="128" height="128"></p>

<h1 align="center">SkyX</h1>

<p align="center"><b>Native Xbox Cloud Gaming and Remote Play on smart TVs. One pure C++17 engine, zero browser UI.</b></p>

<p align="center">
  <a href="LICENSE"><img alt="MIT licence" src="https://img.shields.io/badge/licence-MIT-2ea44f.svg"></a>
  <img alt="C++17" src="https://img.shields.io/badge/C%2B%2B-17-00599C.svg">
  <img alt="webOS 3.5 to 11.x" src="https://img.shields.io/badge/webOS-3.5%20to%2011.x-0B1115.svg">
  <img alt="Tizen 5.5+" src="https://img.shields.io/badge/Tizen-5.5%2B-0B1115.svg">
  <img alt="Android 5.0+ / Android TV" src="https://img.shields.io/badge/Android%20TV-API%2021%2B-0B1115.svg">
  <img alt="0% telemetry" src="https://img.shields.io/badge/telemetry-0%25-2ea44f.svg">
  <img alt="webOS IPK ~4.7 MB" src="https://img.shields.io/badge/webOS%20IPK-~4.7%20MB-0B1115.svg">
  <img alt="Tizen WGT ~2.7 MB" src="https://img.shields.io/badge/Tizen%20WGT-~2.7%20MB-0B1115.svg">
  <img alt="Android APK ~33 MB" src="https://img.shields.io/badge/Android%20APK-~33%20MB-0B1115.svg">
</p>

<p align="center">
  <a href="#screenshots">Screenshots</a> |
  <a href="#lg-webos-35-to-11x">Install (LG webOS)</a> |
  <a href="#samsung-tizen-55-2020-tvs">Install (Samsung Tizen)</a> |
  <a href="#android-tv-google-tv-and-android-50">Install (Android TV)</a> |
  <a href="#why-skyx">Why SkyX</a> |
  <a href="#compatibility">Compatibility</a> |
  <a href="#build-from-source">Build from source</a>
</p>

Most TV streaming clients ship a browser engine to a television with a 1 GHz ARMv7 core and
call it an app. SkyX skips the browser stack and runs one pure C++17 native engine as
close to bare metal as each TV OS allows. On **LG webOS**, it ships as an ARMv7 ELF binary
(**~4.7 MB** IPK, `< 5 MB`, zero Chromium) using SDL2, `libdatachannel` WebRTC, Opus audio, raw Linux
evdev controllers, and NDL/SS4S hardware H.264 decode. On **Samsung Tizen 5.5+**, the same
C++17 core, UI, and WebRTC stack compiles to a **~2.7 MB** signed WebAssembly `.wgt` using
Samsung's EMSS `kLowLatency` hardware decode and Tizen Sockets, with zero React or DOM web
UI. On **Android TV, Google TV, Fire TV, Nvidia Shield, Sony Bravia, and Android 5.0+**, the
same C++17 engine compiles natively (`armeabi-v7a`, `arm64-v8a`, `x86_64`) into a **~33 MB**
universal signed `.apk` with Android NDK `AMediaCodec` hardware H.264 decode, SDL2 GLES2 UI +
AAudio/OpenSL ES audio, and a bundled Mozilla CA store for 2015+ Android 5-7 TVs. All targets
support Xbox Cloud Gaming and Remote Play with 0% telemetry.

> **Status:** Public preview. Verified on real hardware with **LG OLED65G45LW (webOS
> 11.2.0)**. Legacy **webOS 3.9.3** is container-verified in Beanjar (`ndl-webos4`, 720p30
> target, diagnostics, and live cloud stream). **Samsung Tizen 5.5 and 6.5** are
> container-built as signed `.wgt` packages and verified with headless Chromium WASM E2E.
> **Android TV / Android (`minSdk 21`)** is now live in `v1.1.0` as a universal signed `.apk`
> (`armeabi-v7a`, `arm64-v8a`, `x86_64`) and verified on a KVM-accelerated Android TV API 36
> emulator including live Cloud Gaming stream, live PiP, and Home -> Background -> Resume
> recovery. Real-TV hardware verification for webOS 3.5-4.10.2, physical Samsung Tizen TVs
> (beyond early community install/sign-in tests), and physical Android TV / Sony Bravia
> hardware remains pending.

## Install

> **Prerequisite:** An Xbox/Microsoft account with access to Xbox Cloud Gaming and/or Remote
> Play is required. Sign-in uses the device code displayed on the TV at `microsoft.com/link`.

### Choose your TV

| TV platform | Package format | Recommended install | Root required |
|---|---|---|---|
| [LG webOS (3.5 to 11.x)](#lg-webos-35-to-11x) | `.ipk` (~4.7 MB ARMv7 ELF) | webOS Homebrew Channel | No |
| [Samsung Tizen (5.5+, 2020+ TVs)](#samsung-tizen-55-2020-tvs) | `.wgt` (~2.7 MB signed WASM) | `tools/containers.sh tizen-install` or `sdb` / Tizen Studio CLI | No |
| [Android TV / Google TV / Android (5.0+)](#android-tv-google-tv-and-android-50) | `.apk` (~33 MB universal 3-ABI native) | `adb install` or sideload on TV / phone | No |

### LG webOS (3.5 to 11.x)

The recommended way to install and keep SkyX updated on LG webOS is **webOS Homebrew
Channel**.

| Channel | App title | Custom Homebrew repository URL |
|---|---|---|
| **Stable** (`v*` releases) | SkyX | `https://github.com/EZQ-ER/SkyX/releases/latest/download/apps.json` |
| **Preview** (`main` app changes) | SkyX Preview | `https://github.com/EZQ-ER/SkyX/releases/download/preview/apps.json` |

1. Install **webOS Homebrew Channel** on the TV (via Developer Mode or a rooted legacy webOS
   TV). SkyX itself does not require root.
2. Open Homebrew Channel settings and add the **Stable** URL, the **Preview** URL, or both as
   custom repositories.
3. Install **SkyX** (stable releases) or **SkyX Preview** (rolling builds), then
   launch it from the TV home bar.

Both channels install **side by side**. `SkyX Preview` uses its own app ID
(`skyx.cloud.ezq.preview`), diagonal preview ribbon, on-screen watermark,
and isolated `conf/` storage, so testing a Preview build never touches Stable tokens or
settings. Both repository URLs stay fixed; the tracked `homebrew/apps.json` file is a
release build input, not a live preview manifest.

<details>
<summary>Manual .ipk install (Dev Manager, ares-install, or luna-send)</summary>

Download `skyx.cloud.ezq_<version>_arm.ipk` from
[GitHub Releases](https://github.com/EZQ-ER/SkyX/releases) (or build it under
`native-app/dist/`), then use any of the options below:

- **webOS Dev Manager:** Open the **Apps** tab, click **Install**, and select the downloaded
  `.ipk`.
- **webOS CLI (`ares-install`):**
  ```sh
  ares-install -d <tv-device-name> skyx.cloud.ezq_<version>_arm.ipk
  ```
- **Repository SSH helper (`luna-send`):** From `native-app/`, streams the package over SSH
  and installs through `com.webos.appInstallService/dev/install`:
  ```sh
  TV_HOST=<tv-ssh-alias-or-ip> ./tools/tv-install.sh dist/skyx.cloud.ezq_<version>_arm.ipk
  ```
- **Direct `luna-send` on the TV:** Copy the `.ipk` to `/tmp/` on the TV and run:
  ```sh
  luna-send -i -f luna://com.webos.appInstallService/dev/install \
    '{"id":"skyx.cloud.ezq","ipkUrl":"/tmp/skyx.cloud.ezq_<version>_arm.ipk","subscribe":true}'
  ```

For a Preview build, substitute `skyx.cloud.ezq.preview` as the `id` and
filename prefix.

</details>

### Samsung Tizen (5.5+, 2020+ TVs)

> **Note:** Tizen 3.0-5.0 TVs are **not supported** because they lack WASM Player and Tizen
> Sockets. Physical Samsung TV hardware validation is still pending; current verification
> covers containerized `.wgt` builds and headless Chromium WASM E2E for Tizen 5.5 and 6.5.

1. **Enable Developer Mode on the TV:** Open **Apps**, press `12345` on the remote, turn
   **Developer Mode** on, enter your PC's IP address as the **Host PC IP**, and reboot the TV.
2. **Get the signed widget:** Download `SkyX_<version>_tizen.wgt` from
   [GitHub Releases](https://github.com/EZQ-ER/SkyX/releases) into
   `native-app/dist/`, or build it locally with `./tools/build-tizen.sh "$(cat ../VERSION)"`.
3. **Install over the network** using the repository container helper from `native-app/`
   (no local Tizen Studio installation required; requires Podman):
   ```sh
   ./tools/containers.sh tizen-install <TV_IP> dist/SkyX_<version>_tizen.wgt
   ```
4. **Launch SkyX** from the TV's Apps screen.

<details>
<summary>Direct install with sdb / Tizen Studio CLI</summary>

If you already have Tizen Studio CLI (`sdb` and `tizen`) installed on your machine:

```sh
sdb connect <TV_IP>:26101
tizen install -n SkyX_<version>_tizen.wgt -s <TV_IP>:26101 -- <dir-containing-wgt>
```

- `<TV_IP>` is your Samsung TV's LAN IP address (`26101` is the default `sdb` port).
- `<dir-containing-wgt>` is the **directory** that holds `SkyX_<version>_tizen.wgt`
  (for example `native-app/dist`), not the full path to the `.wgt` file.
- If you prefer a named device from `sdb devices`, pass `-t <target-name>` instead of
  `-s <TV_IP>:26101`.

</details>

<details>
<summary>Tizen 8 / 9 certificate error (install failed[118, -12]) &amp; no-PC Android Termux install</summary>

Community workflow shared by `u/Ch1zko` (tested on Samsung `UN43DU8000GXZS`, Tizen 9.0):

- Newer Tizen 8 and 9 TVs can reject the pre-signed `.wgt` with `install failed[118, -12]`
  (`Invalid certificate chain with certificate in signature`) because Samsung requires a
  certificate bound to the TV's 13-character DUID.
- Without a PC, you can re-sign and install from an Android phone using Termux and
  `Apps2Samsung.Cli`:
  1. Enable Developer Mode on the TV and set **Host PC IP** to your Android phone's LAN IP.
  2. In Termux, install the .NET runtime (`pkg install dotnet-runtime-10.0`) and download
     `Apps2Samsung.Cli` plus `SkyX_<version>_tizen.wgt`.
  3. Run:
     ```sh
     ./apps2samsung-cli install SkyX_<version>_tizen.wgt --tv <TV_IP>
     ```
     The tool reads the TV's DUID, opens Samsung account sign-in in the browser, generates a
     matching Public certificate, re-signs the `.wgt`, and installs it.

</details>

### Android TV, Google TV and Android (5.0+)

> **Note:** Supports Android 5.0 Lollipop (`minSdk 21`) through Android 16 (`targetSdk 36`)
> across `armeabi-v7a`, `arm64-v8a`, and `x86_64`, including **Sony Bravia, TCL, Philips,
> Hisense, Xiaomi, Nvidia Shield TV, Chromecast with Google TV, Onn, Fire TV (Fire OS 5+),
> and generic Android 5.0+ TVs, streaming boxes, tablets, and phones**. Live in `v1.1.0` and
> verified on a KVM Android TV API 36 emulator (live Cloud Gaming stream, live PiP, and
> Home -> Background -> Resume recovery); physical Android TV / Sony Bravia hardware
> validation is pending.

1. Download `SkyX_<version>_android.apk` (~33 MB universal 3-ABI build) from
   [GitHub Releases](https://github.com/EZQ-ER/SkyX/releases) (or build locally
   with `./tools/build-android.sh "$(cat ../VERSION)"`).
2. Install using either method below:
   - **Sideload directly on TV or phone (no PC required):** Download the `.apk` using
     **Downloader**, copy it over a **USB drive**, or open it with a TV file manager (with
     **Install unknown apps** enabled for that app).
   - **Install over `adb`** (with Developer Options / USB or Network Debugging enabled):
     ```sh
     adb connect <TV_IP>:5555
     adb install -r SkyX_<version>_android.apk
     ```
3. Launch **SkyX** from the Android TV Apps row (Leanback banner) or Android launcher.

Official releases are signed with a persistent release certificate, so future updates install
cleanly in place without uninstalling.

## Why SkyX

### Built like a console app, not a web page

One shared C++17 core (`core/domain`, `core/ports`, `core/application`) and platform-neutral
TV shell (`app/tv/`) drive all three TV platforms behind strict adapter boundaries.

| Layer | LG webOS (3.5 to 11.x) | Samsung Tizen (5.5+) | Android & Android TV (5.0+) |
|---|---|---|---|
| **Runtime** | Native ARMv7 ELF binary (`-O2`, zero Chromium) | C++17 WebAssembly via Samsung Emscripten 1.39.4.7 | Native 3-ABI ELF (`armeabi-v7a`, `arm64-v8a`, `x86_64`, zero WebView/Chromium) |
| **UI** | SDL2 native shell (10 languages, floating PiP) | Same SDL2 C++17 shell on WebGL canvas (zero React/DOM web UI) | Same SDL2 GLES2 C++17 shell + sticky immersive & floating PiP |
| **Video decode** | Hardware H.264 via NDL/SS4S (`ndl-webos4` 720p30; `ndl-webos5` up to 1080p60) | Hardware H.264 via EMSS (`Mode::kLowLatency`) | Hardware H.264 via NDK `AMediaCodec` (staged fallback for legacy & modern decoders) |
| **Audio** | Opus decoded off-thread to PCM, NDL/SS4S output | Opus decoded to PCM S16 stereo, EMSS `audio/webm; codecs="pcm"` | Opus decoded off-thread to PCM, SDL2 AAudio / OpenSL ES output |
| **Transport** | `libdatachannel` WebRTC (Cloud Gaming and Remote Play) | `libdatachannel` WebRTC over Tizen Sockets (`ENVIRONMENT_MAY_BE_TIZEN=1`) | `libdatachannel` WebRTC + bundled Mozilla CA store (2015+ Android 5-7 TLS support) |
| **Input** | Raw Linux evdev pads (`/dev/input/eventN`), TV and Magic Remote | HTML5/Emscripten Gamepad API, optional Tizen TV remote keys, Game Mode metadata on 6.5+ | SDL2 GameController (Bluetooth & USB gamepads), Android TV remote D-pad & Back |
| **Storage** | App-private `conf/` directory (`0600` atomic writes) | Emscripten IDBFS mounted at `/conf` (IndexedDB) | App-private `files/conf/` directory |
| **Package size** | ~4.7 MB `.ipk` (under the 5 MB target) | ~2.7 MB signed `.wgt` | ~33 MB universal 3-ABI signed `.apk` (16 KB page-aligned) |
| **Telemetry** | 0% | 0% | 0% |

### Engineering highlights

- **No browser tax.** Pure C++17 (`-Wall -Wextra` clean), SDL2, `libdatachannel` WebRTC, Opus
  audio, and direct hardware H.264 decode. Zero Chromium, Electron, or React web UI.
- **Instant Home from a bounded snapshot.** A versioned, atomic local snapshot
  (`conf/cache/startup.json` plus a separate avatar file) publishes the profile, catalog, and
  linked consoles before any network call returns, then refreshes in the background with a
  non-intrusive `Refreshing Home...` state. Rejected sign-in clears it; transient network
  errors keep cached Home usable.
- **Media work stays off the receive thread.** The DTLS/SCTP receive callback only enqueues
  raw RTP/RTCP. Dedicated video RTP, audio media, and video media workers handle recovery,
  depacketization, inspection, and sink feeding behind bounded queues (**8 video frames /
  4 MiB**, **32 audio packets / 256 KiB**) and fixed sequence-indexed RTP recovery rings, so
  a slow NACK, Opus decode, or hardware feed cannot stall incoming packets, acknowledgements,
  or controller input.
- **ARMv7 builds at `-O2`.** The webOS binary and its ARMv7 third-party libraries
  (`libopus`, `libdatachannel`) compile at `-O2` instead of `-O1`/`MinSizeRel` (avoiding the
  GCC 12 `-O3` hang in `libdatachannel`), keeping legacy hardware responsive.
- **Official raw controller stick math.** Stick normalization follows Chromium joydev
  center/flat slope math with kernel `flat` read via `EVIOCGABS`. Deadzone defaults to Off
  (raw axes, optional 4/8/15% radial deadzone in Settings), analog reports coalesce while
  discrete button edges stay ordered, and unacknowledged reports retry with a bounded count.
- **Resilient startup and error recovery.** Accounts outside supported Xbox Cloud Gaming
  regions start in Remote Play-only mode instead of failing profile load; the optional
  Settings -> Streaming **Bypass region lock** setting (`Off`, `Brazil`, `Germany`, `Japan`,
  `Korea`, `Poland`, `United Kingdom`, `United States`; also selectable on the sign-in screen) can spoof the Xbox Cloud Gaming login location with a supported
  country IP to unlock cloud gaming, use at your own risk like a VPN. In already-supported
  regions Xbox may ignore the spoofed IP for server-region selection. Failed sign-in never
  persists a broken token file, startup errors explain the actual account or connection
  problem, and the error screen offers **Sign out** to recover a saved session.
- **Floating PiP while you browse.** Keep a live stream running in the PiP window while
  moving through Home, Library, or Consoles without tearing down the session.
- **10 languages, full TV navigation.** Home, Library, Consoles, Guide, Profile, and Settings
  are navigable by TV remote, Magic Remote, or controller in English, Dutch, Turkish, French,
  German, Spanish, Italian, Portuguese, Polish, and Greek.
- **Merged catalog.** Combines Game Pass and owned/free offerings with instant inline search,
  multi-select filters, playability badges, cached cover art, and lookahead prefetch.
- **Side-by-side channels.** Stable (`SkyX`) and Preview (`SkyX Preview`) use
  separate app IDs and isolated `conf/` storage so test builds never touch release state.

## Compatibility

| Platform | Status | Notes |
|---|---|---|
| **LG webOS 5+ / 11.x** | Real-TV verified | Verified on **LG OLED65G45LW (webOS 11.2.0)**; `ndl-webos5`, up to 1080p60, `cloudgame_active` hint on webOS 8.3+ |
| **LG webOS 3.5-4.x (ARMv7)** | Legacy target (720p30, NDL v1) | Container-verified on **webOS 3.9.3** in Beanjar (`ndl-webos4` video/audio and live cloud stream). Real-TV verification for webOS 3.5-4.10.2 pending. In-app Bluetooth2 pairing on webOS 4.x only; 2017 `m16p` SoC direct NDL audio is disabled by SS4S (`m16plite` or later recommended) |
| **Samsung Tizen 5.5+ (2020+)** | Preview (`.wgt`, EMSS decode) | Container-built signed `.wgt` and headless Chromium WASM E2E verified for **Tizen 5.5 and 6.5** (Game Mode metadata on 6.5+). Physical Samsung TV hardware validation pending (beyond early community install/sign-in tests) |
| **Samsung Tizen 3.0-5.0** | Unsupported | Lacks WASM Player and Tizen Sockets |
| **Android TV / Google TV / Android (5.0+, API 21+)** | `v1.1.0` (universal `.apk`, `AMediaCodec`) | Container-built universal `.apk` (`armeabi-v7a`, `arm64-v8a`, `x86_64`, 16 KB page-aligned) verified on KVM Android TV API 36 emulator (live Cloud Gaming stream, live PiP, Home -> Background -> Resume recovery). Targets Sony Bravia, TCL, Philips, Hisense, Xiaomi, Nvidia Shield TV, Chromecast with Google TV, Onn, Fire TV (Fire OS 5+), and Android 5.0+ TVs, boxes, tablets, and phones. Physical Android TV / Sony Bravia hardware validation pending |

## Privacy and network

SkyX has no backend, analytics, telemetry, or crash reporting. Signing out deletes
saved credentials from the app's private `conf/` directory.

- **SkyX never sees or stores your Microsoft password.** Sign-in uses Microsoft's
  official OAuth Device Code flow on `microsoft.com/link`, tokens stay strictly local
  on-device, and all official release binaries are built publicly via GitHub Actions from
  this repository.
- Authentication, catalog, artwork, cloud streams, and Remote Play connect directly to
  Microsoft/Xbox endpoints.
- Remote Play WebRTC uses public STUN servers (Google and Cloudflare).
- The app does not check for updates.
- Debug logging and the local diagnostics bridge are opt-in (`conf/debug` or `XS_DEBUG=1`)
  and listen on an app-private Unix socket only.

Never publish tokens, account names, private IPs, or unredacted logs. Report vulnerabilities
privately per [SECURITY.md](SECURITY.md).

## Build from source

Run commands from `native-app/`:

```sh
# Pure C++17 host tests + core boundary check (no TV or network required)
./tests/run-host-tests.sh

# Fetch and build third-party deps (host and/or webOS ARMv7)
./tools/fetch-deps.sh
./tools/build-deps.sh host
./tools/build-deps.sh webos

# Build desktop protocol client
cmake -S . -B build/host -G Ninja && cmake --build build/host --target xcloud-native-host

# Build LG webOS IPK (release or side-by-side preview)
./tools/build-webos.sh "$(cat ../VERSION)"
./tools/build-webos.sh --preview

# Build signed Samsung Tizen 5.5+ WASM .wgt and run headless Chromium E2E (5.5 & 6.5)
./tools/build-tizen.sh "$(cat ../VERSION)"
./tools/e2e-tizen.sh --all-versions --assert-only

# Build signed Android & Android TV universal .apk (minSdk 21, 3 ABIs) and run KVM TV E2E
./tools/build-android.sh "$(cat ../VERSION)" --all-variants
./tools/e2e-android.sh --assert-only

# Unified Podman workbench (host, webos/tv Beanjar VM, tizen-*, android-*)
./tools/containers.sh host run -- ./tests/run-host-tests.sh
./tools/containers.sh tizen-build build "$(cat ../VERSION)"
./tools/containers.sh tizen-e2e run -- --all-versions --assert-only
./tools/containers.sh tizen-install <TV_IP> dist/SkyX_"$(cat ../VERSION)"_tizen.wgt
./tools/containers.sh android-build build "$(cat ../VERSION)" --all-variants
./tools/containers.sh android-e2e run -- --assert-only

# Incremental webOS preview build/install loop
./tools/dev-preview.sh
./tools/dev-preview.sh --watch
```

Development is trunk-based on `main`: feature and fix PRs target `main`, merging app changes
runs CI and publishes the rolling Preview channel, docs-only changes skip ARMv7 builds and
preview publishing, and `vX.Y.Z` tags on `main` trigger releases prepared with
`native-app/tools/prepare-release.sh <X.Y.Z>`. See [native-app/README.md](native-app/README.md) and
[CONTRIBUTING.md](CONTRIBUTING.md).

## Contributing

Bug reports, real-TV testing (especially webOS 3.5-4.10.2, Samsung Tizen 5.5+, and Android TV
/ Google TV / Sony Bravia), translations, UI polish, and platform adapters are welcome. Start
with [CONTRIBUTING.md](CONTRIBUTING.md), [CODE_OF_CONDUCT.md](CODE_OF_CONDUCT.md), and
[SECURITY.md](SECURITY.md).

## Contact and licence

Questions: [info@batuhanciftci.nl](mailto:info@batuhanciftci.nl).

SkyX is an independent, non-commercial hobby and community project. It is not
affiliated with, endorsed by, or sponsored by Microsoft/Xbox, LG/webOS, Samsung/Tizen, or
Google/Android. Compatibility references are nominative only. MIT licence ([LICENSE](LICENSE));
forked from [TDGalea/xbStreamTV](https://github.com/TDGalea/xbStreamTV). Third-party notices
are in [native-app/THIRD_PARTY_NOTICES.md](native-app/THIRD_PARTY_NOTICES.md) and
[native-app/licenses/](native-app/licenses/). Release history is in
[CHANGELOG.md](CHANGELOG.md).
