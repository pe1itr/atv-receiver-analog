# FM-ATV receiver for Linux and Windows

A C receiver for analog FM amateur television, with PAL color, FM mono/stereo
and NICAM stereo audio on Linux and Windows. Free-running synchronization and
frame stacking help recover pictures from weak or intermittent signals. Input
can come from an SDR, a recorded IQ file or the built-in demo.

![PAL color reception at 2335 MHz](docs/images/pal-color-reception.png)

*Example reception at 2335 MHz and 20 MS/s. This screenshot shows an earlier
version of the user interface.*

The receiver supports two main uses:

- **Full picture and sound:** PAL color with FM mono, FM stereo or NICAM audio,
  provided the sample rate, bandwidth and received signal support them.
- **Weak-signal DX:** monochrome reception with free-running synchronization
  and frame stacking. Live contest stacking is available up to **10 MS/s**.
  Above 10 MS/s, **S** toggles lightweight rolling RGB smoothing over six
  pictures, using the full TV area. Demo/IQ-file sources also support explicit
  contest stacking through the command-line options.

PAL timing is 625 lines, 15,625 lines/s and 50 fields/s. Each field is displayed
as a 640 × 288 picture stretched to 4:3. The decoder does not combine two
interlaced fields into a 576-line frame.

## Quick start

### Windows

Download the ZIP from [GitHub Releases](https://github.com/pe1itr/atv-receiver-analog/releases/latest).
The project keeps the three most recently published releases on GitHub.
The package targets Windows 10 version 1903 or later and Windows 11, x64.
The setup and receiver windows scale to the available desktop space on smaller
laptop screens. Press **Alt+Enter** in either window to toggle full screen.

1. Extract the entire ZIP into a normal folder.
2. Install the USB device driver if needed; see `LEESMIJ.txt` in the package
   for the driver links. This bundled guide is currently in Dutch.
3. Run `atv-rx.exe`. Press **W + Enter** in the startup screen to configure
   reception, then choose **2** for HackRF, **3** for PlutoSDR or **4** for SDRplay.
4. Select the frequency, sample rate, video IF bandwidth and audio output.
5. Press **W** during reception to save settings.

Pressing **Enter** at startup uses saved settings. With no saved settings,
it starts the demo. Keep all DLLs, the `modules` and `sdrplay` folders and `font.ttf` beside
the executable. **! (Shift+1)** opens the controls screen; **Q** or **Esc** exits.

The Windows package includes HackRF, PlutoSDR and SDRplay support. UHD/B210 is not
included. SDRplay needs additional software as described below. The package
contains the receiver and its runtime dependencies, without test programs or
IQ recordings.

### Linux

**You can build the Linux receiver on Debian, Ubuntu and Linux Mint, as well as
Fedora.** Linux Mint users should follow the Debian/Ubuntu/Mint commands below
(also for LMDE). You do not need to install Fedora.

The native build requires a C11 compiler, make, pkg-config, SDL2, single-precision
FFTW3, UHD, SoapySDR, libpng, FreeType and Fontconfig development packages.
UHD and SoapySDR are required by the Linux build even when using the demo.

**Step 1 — install the packages for your distribution.** Open a terminal in
the extracted source directory (the folder containing `Makefile`). Copy the
commands for your distribution only.

Debian / Ubuntu / Linux Mint / LMDE:

```sh
sudo apt update
sudo apt install build-essential pkg-config \
  libsdl2-dev libfftw3-dev libsoapysdr-dev libuhd-dev \
  libpng-dev libfreetype6-dev libfontconfig1-dev fonts-dejavu-core
```

Fedora (package names checked on Fedora 43):

```sh
sudo dnf install gcc make pkgconf-pkg-config \
  sdl2-compat-devel fftw-devel SoapySDR-devel uhd-devel \
  libpng-devel freetype-devel fontconfig-devel \
  google-noto-sans-mono-vf-fonts
```

**Step 2 — build and try the demo** (the same commands on all these distributions):

```sh
bash scripts/build-linux.sh
./build/atv-rx --no-config --no-wizard --demo
```

The build checks for missing packages first, shows installation advice and
saves compiler output to `build/linux-build.log`. It never installs packages
automatically. If it reports an error, follow its instructions before starting
the receiver. Warnings are shown too; missing optional PlutoSDR support does
not prevent using another SDR. To check dependencies without compiling, run
`make check-deps`.

The demo needs no SDR and does not transmit anything. Close it with **Esc**.
Then run `./build/atv-rx` to open the startup wizard for your SDR.
`make -j2 all` remains available for a direct build and also checks dependencies.

PlutoSDR support is optional and requires **libiio >= 0.23 and < 1.0**:

```sh
sudo apt install libiio-dev
pkg-config --modversion libiio
bash scripts/build-linux.sh -B
```

On Fedora, use `sudo dnf install libiio-devel` instead of the `apt` command.
The Makefile detects this libiio version range automatically. libiio 1.x is
not supported by this driver. Use `make -B HAVE_LIBIIO=0` to disable Pluto
support explicitly. Rebuild with `make -B` after changing dependencies or
compiler options.

For HackRF on Debian/Ubuntu/Mint, also run:

```sh
sudo apt install soapysdr-tools soapysdr-module-hackrf hackrf
SoapySDRUtil --find="driver=hackrf"
```

Hardware drivers and USB access permissions are separate from compilation.
If `apt` cannot find a package, or you get a compiler/driver error, follow
the troubleshooting steps in the detailed
[installation guide](INSTALL.md) (currently in Dutch).

There is no `make install` target. To install the executable for your user:

```sh
install -Dm755 build/atv-rx "$HOME/.local/bin/atv-rx"
```

Shared libraries and hardware drivers must remain installed on the system.

## Hardware and bandwidth

**Best results in the project's practical reception tests were obtained with
the OpenSourceSDRLab B210 Kintex-7 model described below.** Its **USB 3.0**
connection provides more transport headroom for the high sample rates used
for full-bandwidth FM-ATV reception. Connect it to a USB 3.0 port with a
suitable USB 3.0 cable. This recommendation is based on the tested setup;
performance still depends on the host computer and configuration. B210 support
is available in the Linux build, not in the current Windows package.

| Source | Linux | Windows package |
| --- | --- | --- |
| PlutoSDR / AD9361 | Optional libiio >= 0.23 and < 1.0 | Included; USB or network |
| HackRF | SoapySDR and SoapyHackRF | Included |
| B210 / described Kintex-7 clone | UHD and matching firmware/FPGA images | Not included |
| SDRplay RSP1A/RSP1B/RSP2 | Experimental; install API and SoapySDRPlay3 separately | Module included; install vendor API and USB driver |
| IQ files and demo | Available | Available |

| Feature | Minimum sample rate | Minimum video IF bandwidth |
| --- | --- | --- |
| Automatic PAL color | 12 MS/s | 10 MHz |
| FM mono at 6 MHz | 14 MS/s | 14 MHz |
| NICAM stereo at 6.552 MHz | 14 MS/s | 14 MHz |
| FM stereo at 7.02/7.22 or 7.38/7.56 MHz | 16 MS/s | 16 MHz |

These limits enable the corresponding decoder; the transmission must contain
the required color or audio information. For sources that sustain this rate,
**20 MS/s with 16 MHz video IF** is a starting point for color and audio.
See the measured Pluto Ethernet limits below. At 10 MS/s, audio decoding is disabled.

For live weak-signal reception with stacking:

| SDR | Application sample-rate range for live stacking |
| --- | --- |
| PlutoSDR | PlutoSky and original ADALM-PLUTO: use 5–6 MS/s over USB in the tested setup |
| HackRF and B210 | 8–10 MS/s |
| SDRplay RSP1A/RSP1B/RSP2 | 8 to strictly below 10 MS/s; not tested on real hardware |

Supported settings do not guarantee continuous throughput. The computer, SDR,
USB/network connection and signal bandwidth determine practical limits. On one
Windows laptop, HackRF reception needed 18 rather than 20 MS/s. This is a
measurement on that system, not a universal Windows limit.

### PlutoSDR / AD9361

The direct libiio driver uses RX1 (`--channel 0`), `A_BALANCED`, the internal
reference and manual receive gain. Without a URI it selects one USB AD9361
receiver. With multiple devices, specify `--pluto-uri`; `iio_info -s` lists URIs.
USB URIs may change after reconnecting.

Practical sample-rate guidance for **PlutoSky and the original ADALM-PLUTO**:
use **6 MS/s or lower over USB** (the application minimum is 5 MS/s).
The original ADALM-PLUTO processed approximately 6.98 MS/s when configured for
10 MS/s, and 5.97 MS/s when configured for 6 MS/s in this setup.
For **PlutoSky over native 1 Gbit/s Ethernet**, use **14 MS/s**; this Ethernet
recommendation was measured with PlutoSky only. These are operating
recommendations, not theoretical interface limits. An IP connection carried over
USB still has the USB limit.

```sh
./build/atv-rx --no-config --no-wizard --pluto \
  --frequency 1252000000 --rate 6000000 \
  --bandwidth 5000000 --if-bandwidth 4000000 --gain 30

# Network connection:
./build/atv-rx --no-config --no-wizard --pluto --pluto-uri ip:192.168.2.1 \
  --frequency 1252000000 --rate 6000000 \
  --bandwidth 5000000 --if-bandwidth 5000000 --gain 30
```

The default receive block is 131072 samples, based on practical USB tests.
At 10 MS/s, 16-bit I/Q requires 40 MB/s before transport overhead; continuous
operation depends on the connection. Lower sample rates reduce this load.
Hardware and firmware determine the available frequency range. The receiver
does not modify device firmware.

#### Measured Pluto Ethernet performance

Tests on 24–25 October 2026 used an OpenSourceSDRLab Zynq-7020/AD9363 board
connected directly to a Linux laptop over a **1000 Mbit/s full-duplex Ethernet
link**, with firmware `v0.38-4-g95aad-dirty`, libiio 0.25 on the board and
libiio 0.26 on the laptop. These results describe this setup, not every Pluto
variant or firmware version.

Each complex sample occupies 4 bytes (16-bit I and 16-bit Q): 14 MS/s needs
56 MB/s, and 20 MS/s needs 80 MB/s, before transport overhead. Raw IQ tests
without the video/audio decoder reached approximately **15–16 MS/s over
Ethernet**, versus 19.5 MS/s locally on the board at a configured 20 MS/s.
Blocks up to 1048576 samples and additional kernel buffers did not reach
20 MS/s. At 14 MS/s, a raw test delivered 13.98 MS/s including startup and
shutdown. CPU profiling showed roughly 91% of one ARM core occupied by the
busiest `iiod` thread, predominantly in kernel TCP transmission, network-buffer
copying and the Ethernet driver. A gigabit link alone therefore does not
guarantee continuous 20 MS/s IQ reception.

The following settings produced working color video in the receiver:

| Frequency | Sample rate | RF bandwidth | Video IF | Gain | RX block |
| --- | --- | --- | --- | --- | --- |
| 2370 MHz | 14 MS/s | 12 MHz | 13 MHz | 21 dB | 131072 samples |

This test used `ip:192.168.3.2`, **FM0/D0**, 4 MHz deviation and PAL
de-emphasis enabled. Two status snapshots 22 seconds apart both showed video
sync and color lock, zero current queue latency, and zero discontinuities,
discarded samples and reported hardware overflows. Estimated Video-SNR was
12.70–12.77 dB. FM 6 MHz audio was selected, but the 13 MHz video IF is below
the audio decoder's 14 MHz minimum; this is a working **video** configuration,
not confirmation of decoded audio.

Treat this as a starting point and check sustained sample throughput, sync
and loss counters on your own system. Zero reported overflows alone do not
prove sample continuity; the earlier 20 MS/s receiver tests also reported zero
overflows while processing fewer samples per second than requested.

### HackRF

```sh
./build/atv-rx --no-config --no-wizard --hackrf \
  --frequency 1252000000 --rate 20000000 \
  --bandwidth 18000000 --if-bandwidth 16000000 --gain 24
```

The gain control adjusts **RX LNA only**, from 0 to 40 dB in 8 dB steps.
RX VGA defaults to a fixed 12 dB. The RF preamp (nominally 14 dB) is
independently switchable in setup or with `--hackrf-amp 0|1` (default on).
Set VGA separately in setup or with `--hackrf-vga`, from 0 to 62 dB
in 2 dB steps. The interface labels the adjustable gain as `LNA`.

Older configurations used total gain; those values are not directly
comparable. Values are rounded/clamped to the supported LNA settings.
Check clipping and reception quality after changing gain.

HackRF automatically uses a narrow 10 Hz IQ DC blocker before FM in both
the video and sync paths. This prevents the receiver's DC spike from
suppressing visible noise and weak video. Raw IQ recordings, raw clipping
counts remain before DC rejection. Both wideband and IF level measurements
exclude the constant I/Q component, independently of the FM DC blocker.
Use `--iq-dc-block auto|on|off` to override this behavior; `on` also enables
the correction when replaying a raw HackRF recording. New F9 metadata
includes the correction state and the corresponding playback option.

### B210 and the OpenSourceSDRLab Kintex-7 clone

The UHD driver uses channel 0 and antenna `TX/RX` by default, corresponding
to the TRX1 port. Only a receive stream is opened.

```sh
./build/atv-rx --no-config --no-wizard --b210 \
  --frequency 1252000000 --rate 20000000 \
  --bandwidth 18000000 --if-bandwidth 16000000 --gain 30 \
  --uhd-images-dir /path/to/matching-images
```

Provide firmware/FPGA images matching your hardware. The Kintex-7 clone needs
different images from a standard Ettus B210. The receiver checks for readable
`usrp_b210_fpga.bin` and `usrp_b200_fw.hex`, then sets `UHD_IMAGES_DIR` before
opening UHD. It does not verify image compatibility or fall back to system
images. The default directory is `uhd-images/` relative to the working directory;
firmware is not included in this repository.

Use `--args 'serial=YOUR_SERIAL'` to select a device and `--ref external` for
an external reference.

### SDRplay (experimental)

Hardware choice **4** or `--sdrplay` detects RSP1A, RSP1B and RSP2/RSP2pro.
Install the [SDRplay Hardware API](https://sdrplay.com/hardware-api/) with the USB driver.
The Windows x64 ZIP includes SoapySDRPlay3 built for API 3.15. Keep the
`sdrplay` folder beside the EXE. On Linux, also install
[SoapySDRPlay3](https://github.com/pothosware/SoapySDRPlay3) for the SoapySDR
used by the receiver. The startup log reports the model, actual rate and
bandwidth, and the first CF32 transfer.

The application accepts **8 MS/s to strictly below 10 MS/s**, with at most
**8 MHz analog bandwidth**. This enables monochrome reception and stacking;
PAL color and audio decoding require higher rates. A wide FM-ATV signal may
be distorted by the available bandwidth. The supported tuning range is 1 kHz–2 GHz,
so 2.3 GHz reception requires a converter.

```sh
./build/atv-rx --no-config --no-wizard --sdrplay \
  --frequency 1252000000 --rate 8000000 \
  --bandwidth 8000000 --if-bandwidth 8000000 --gain 30
```

Gain controls 0–39 dB above minimum IF gain (`IFGR = 59 - gain`), with AGC off
and RF/LNA state 0. This is not calibrated total RF gain. Use `--args serial=...`
with multiple receivers. Choose the RSP2 input in the wizard or pass
`--rsp2-antenna "Antenna B"`. The other choices are `Antenna A` (default)
and `Hi-Z`. Existing `.sdrplay` profiles retain their gain convention.

For the hardware-free acceptance test, run `make test-sdrplay` for model,
antenna, gain, tuning and pause/resume checks. With the API 3.15 headers,
Linux module and `make all tools` build available, run
`python3 scripts/test_sdrplay_pipeline.py`. Add `--windows` after
`make windows` to test the ZIP under Wine. Both tests inject the ATV test card
at the vendor callback, check the recorded IQ and inspect the displayed image.
Physical ATV reception at these settings still needs a receiver test.

## Controls layout

The 1500 x 880 receiver window has six framed control groups stacked vertically
on the right: Tuning, Video, Stacking, Recording, Audio and Settings. Each group
has at most three buttons per row; its height follows the number of buttons.
The white top border is interrupted by the group title. Video IF, AFC and FM
mode are together in Tuning. Click the left/right half of Video IF to decrease/
increase bandwidth by 1 MHz; the bracket keys still work. Stack size, reset
and pause controls are all in Stacking. The combined FRAMES button displays
`- count +`: click its left half to decrease the count or its right half to
increase it. Existing keyboard shortcuts remain
available. The window can be resized; image proportions and button hit areas
follow the logical layout.

## Configuration

At startup, **W + Enter** enters the wizard; **Enter** uses the current settings.
The hardware choices are 1 B210, 2 HackRF, 3 PlutoSDR and 4 SDRplay.
`Installed` indicates available driver support, not a connected or verified SDR.
After choosing an SDR, all its settings and current values appear together.
Click a row or enter its number to edit it, then return to the overview.
Press Enter to start reception. HackRF preamp selection toggles it immediately.
Press **H + Enter** in setup to choose another SDR. From the main screen,
press **X** or click **X SETUP** to return to the current SDR settings;
reception stops while configuring and restarts with the selected settings.
**G** or **G EXP SYNC** on the main screen toggles experimental echo-resistant
line sync (default off). **W** saves this as an application setting; switching
SDR profiles preserves its current state.
Press **W** in the overview or during reception to save both
the startup configuration and a separate profile for the selected SDR.
Profiles use the configuration filename plus `.b210`, `.hackrf`, `.pluto`
or `.sdrplay`; choosing a different SDR restores its saved profile, including
sample rate, video IF, gain and device selection. `--no-config` skips loading
profiles as well.

Frequencies and bandwidths in the wizard and command line are in Hz. The wizard
selects analog bandwidth as sample rate minus 1 MHz below 8 MS/s, or minus
2 MHz at higher rates. Digital video IF bandwidth is a separate setting. The
sync/alignment path defaults to 3.2 MHz. Actual device settings are read back
from the driver.

Default receive blocks are 65536 samples for B210, 131072 for Pluto and 32768
for other sources. `--rx-block N` accepts 2048–1048576 samples. Larger blocks
reduce per-transfer overhead but increase buffering latency.

Press **W** during reception to save the complete current configuration:

- Linux: `~/.atv-rx.conf`
- Windows: `%APPDATA%\PE1ITR\ATV Receiver\atv-rx.conf`

Command-line options override saved settings; subsequent wizard changes take
precedence. The wizard saves only when requested with W (terminal: W + Enter).
AFC starts disabled.

```sh
./build/atv-rx --no-wizard
./build/atv-rx --no-config
./build/atv-rx --config my-radio.conf
./build/atv-rx --no-config --config my-radio.conf
./build/atv-rx --version
```

The Windows wizard also selects the audio device; 0 uses the system default.
Device names are saved, rather than list positions. An unavailable saved output
falls back to the system default and is reported in `atv-rx.log` beside the
Windows configuration file. This log is replaced on each start.

### Frequency converters

`--frequency` is the displayed frequency before the converter. The SDR tunes
to `frequency - lo`. For example, this displays 2335 MHz and tunes the HackRF
to 1435 MHz:

```sh
./build/atv-rx --no-config --no-wizard --hackrf \
  --frequency 2335000000 --lo 900000000 --rate 18000000 \
  --bandwidth 16000000 --if-bandwidth 16000000 --gain 24
```

The resulting SDR frequency must be within the device's limits. This option
does not compensate for spectral inversion introduced by a converter.

## Controls

| Control | Action |
| --- | --- |
| Left/right arrows or mouse wheel | Tune in 100 kHz steps |
| Shift + tuning | Tune in 1 MHz steps |
| Ctrl + tuning | Tune in 10 kHz steps |
| Click spectrum | Tune the selected frequency to the center |
| `T` | Enter frequency directly in MHz; Enter confirms, Esc cancels |
| `W` | Save current settings |
| `I` / I INVERSE | Toggle video polarity; starts OFF even if saved ON (unless `--invert` is passed) |
| `F7` | Edit `my_call` and `my_locator`; Enter advances/applies, Tab switches fields, Esc cancels |
| `!` / Shift+1 | Show controls and version; reception pauses until dismissed |
| Up/down arrows | Adjust gain; HackRF uses 8 dB LNA steps |
| `[` / `]` | Decrease/increase digital video IF by 1 MHz |
| `C` / AFC button | Toggle automatic fine tuning for live SDR input |
| `F` | Switch received/free-running synchronization |
| `,` / `.` | Adjust free-running line frequency by 0.1 Hz |
| `B` / `V` | Shift vertical position by one line in free-running mode |
| `I` | Invert FM video polarity |
| `D` | Cycle FM0 / FM1 / FM2 |
| `O` | Toggle TV picture / scope. PgDn and PgUp decrease and increase time per division |
| `F10` | Record a 30-second diagnostic text file; press again to stop early |
| `Shift+F10` | Copy the saved diagnostic file path |
| `F9` | Start/stop a raw IQ recording; saves automatically after 3 seconds |
| `A` | Mute/unmute audio |
| `N` | Cycle FM mono, NICAM and the two FM stereo pairs |
| Shift+N | Swap left/right for FM stereo |
| `S` / stack button | Toggle stacking; above 10 MS/s: lightweight rolling 6, full TV area |
| `M` / FIXED/ROLLING | Switch stacking mode and restart the stack |
| `-` / `+` | Change stack size, 1–512 fields |
| `R` / Reset | Clear the stack |
| `P` | Save a full-window PNG, averaging the live picture over approximately 120 ms |
| `Ctrl+P` | Save a full-window PNG of one instantaneous image |
| Shift+P / Pause | Pause/resume stacking while keeping the result |
| `Q` / Esc | Exit |

Screenshots are saved in the working directory with frequency and UTC time
in the filename. The short exposure combines distinct live images without
requiring sync lock, keeps colour, and can soften moving objects. When stacking
is enabled, the stacked pane is saved as displayed and only the live pane is
averaged. `Ctrl+P` captures one instant instead. `--snapshot PATH` also supports
saving a BMP on exit.

The line below the video shows the current UTC date/time followed by your call
and Maidenhead locator, including in screenshots. Set `my_call` and `my_locator`
with **F7**, then press **W** after applying to
save them for the next start. Empty fields are allowed; locators accept 4, 6, 8
or 10 characters (for example `JO22AA`).

Press `O` to toggle the video oscilloscope. Use PgDn / PgUp or click the left /
right half of TIME/DIV to change the horizontal timebase from 16 to 5000
microseconds per division. Eight divisions cover 128 microseconds to 40 ms.
For a PAL field, select 2500 us/div (20 ms across). The trace shows video after
IF filtering, FM demodulation and the selected de-emphasis. Longer acquisitions
average adjacent samples. The scope seeks a line pulse on short sweeps and a
broad pulse on sweeps of 1 ms or longer. Without a trigger it runs freely at
the selected timebase. A pulse trigger is independent of PAL sync lock.
Amplitude is automatically scaled in demodulated FM units. `P` saves the displayed
scope trace. Reception, audio and picture decoding continue in scope mode.

### AFC and FM detector selection

AFC uses recognizable PAL synchronization and the back-porch black level to
estimate tuning error. It is limited to ±500 kHz around the manual tuning
anchor. `SEEK` means no reliable estimate, `TRACK` means tracking, and `LIMIT`
means the requested correction exceeds that range. This range is not a
universal acquisition guarantee. Correct polarity and de-emphasis are needed.

Manual tuning moves the anchor. Disabling AFC keeps the last tuned frequency;
**W** saves that frequency. AFC is unavailable for the demo and IQ files.

**FM0** is the conventional phase discriminator and the starting point for
color and detail. **FM1** uses an 8-point FFT phase detector and may help weak
signals with a narrow IF, but can affect detail, color and audio and costs
more CPU. **FM2** uses the FM1 detector and compares up to four broad-sync
pulse groups per field with candidates from the previous field. It favours
repeating PAL timing when a stronger, intermittent pulse competes with sync.
**D** changes both the video and alignment paths and resets their
history and stack. Compare at the same frequency and bandwidth; there is no
universally optimal mode.

## Weak-signal reception and stacking

The vertical detector and folded horizontal detector sample the filtered sync
signal every 0.25 µs at all supported SDR rates. The decoder interpolates
between input samples when necessary. Individual horizontal pulse edges are
timed at the native input rate.

Vertical synchronization compares broad-sync candidates over a complete field
and checks for consistent timing across three fields. This prevents an earlier dark picture feature from hiding the
real sync pulse and producing a stationary picture at the wrong vertical position.

Fixed stacking averages accepted, aligned field pictures to reduce noise. With
reliable sync, received raster timing determines alignment. Without reliable
sync, image matching is used while the raster clock continues running.
Incomplete or unreliable pictures are rejected. `HOLD` preserves the current
result while waiting for usable fields; `SKIP` counts pictures skipped by a
busy stacking worker, while `DROPS` counts discontinuities in the IQ stream.

![PE1CVJ test card visible in the completed fixed stack on the left, with the noisy live picture on the right](docs/images/pe1cvj-1247mhz-fixed-stack.png)

*PE1CVJ on 1247.600 MHz, received at 8 MS/s in the live stacking mode for
sample rates up to 10 MS/s. Averaging 25 fields makes the callsign readable
in the left pane. In the live picture on the right, it is barely discernible.*

Above **10 MS/s**, press **S** for a lightweight rolling average of the last
**six displayed pictures** (about 120 ms), and press S again to return immediately to live
video. This keeps RGB colour and the full TV area, without the separate live
pane or image-registration work. The first five pictures warm up the window;
it then continuously replaces the oldest picture. Motion can soften slightly.
The bounded background worker never makes live SDR reception wait for averaging.
Sync loss and reacquisition preserve the six-picture history. Tuning and input
gaps clear it. **W** remembers the toggle,
and **P** saves the displayed six-picture result without extra averaging.
The window stays fixed at six; size, pause and fixed/rolling controls apply
to the separate contest stack. Explicit `--stack-frames`/`--stack-rolling`
options still select the contest stack for offline IQ files and the demo.

![Weak-signal reception at 2387 MHz with a six-picture rolling stack](docs/images/weak-signal-2387mhz-rolling-stack.png)

*Reception at 2387 MHz and 20 MS/s, using a 6 MHz video IF and the lightweight
six-picture rolling stack (about 120 ms). The picture uses the full TV area.*

- **FIXED:** accumulate the requested number of fields, then freeze at `DONE`.
- **ROLLING at up to 10 MS/s:** continuously average the latest N live pictures
  in the small stack pane, keeping RGB colour. Like S above 10 MS/s, this uses
  no image matching, parity selection or completeness gate, so it keeps moving
  during weak reception. Moving pictures or an unstable raster can smear.
  Pause holds the picture; resuming starts a fresh averaging window.
- **ROLLING above 10 MS/s for offline contest stacks:** average the latest N
  accepted, aligned fields, replacing the oldest with each accepted field.

Use **R** to reset, **M** to change mode, and **Shift+P** to pause/resume.
Changing the rolling window size starts a new stack. Live SDR contest stacking
is limited to **10 MS/s**; higher rates use the lightweight six-picture mode.

The separate sync/alignment IF defaults to 3.2 MHz. `--alignment-bandwidth 0`
uses the video IF for both paths. The `[` and `]` controls change only the
video IF. A narrower alignment path can help synchronization but also changes
signal distortion and processing load.

## Audio and video de-emphasis

**N** selects FM mono at 6 MHz, NICAM at 6.552 MHz, FM stereo at 7.02/7.22 MHz,
or FM stereo at 7.38/7.56 MHz, subject to the rate and IF limits above.
**A** mutes the selected source; there is no automatic source switching.
FM mono is played through both speakers. **Shift+N** swaps FM stereo channels.

NICAM `DETECT` indicates energy near the subcarrier, not confirmed digital
synchronization. Select NICAM to start decoding: `SEEK` means acquisition,
and `LOCK` requires validated frames. The decoder currently supports stereo;
missing lock and damaged frames produce silence. `--nicam` selects NICAM at
startup when the bandwidth and sample rate permit it. No detection is expected
when the transmitter does not send NICAM.

The integrated NICAM decoder produces 32 kHz stereo with J.17 de-emphasis;
SDL converts to the shared 48 kHz output. Audio processing uses separate
threads and bounded queues. Buffering absorbs short scheduling delays but
cannot recover from sustained overload or lost IQ samples.

The video path defaults to linear-phase **ITU-R F.405-1 PAL de-emphasis**.
Press **E** or click **E DE-EMPH** on the main screen to switch it on/off.
The selection is saved with **W**.
Use `--video-deemphasis off` for flat signals without transmitter pre-emphasis,
including the offline generator's test signals. `--video-deemphasis pal`
selects the default explicitly. Audio is taken before video de-emphasis.

## IQ playback and recording

IQ files contain interleaved native float32 I,Q samples without a header.
Supply the correct sample rate and modulation settings:

```sh
./build/atv-rx --no-config --no-wizard --file captures/recording.cf32 \
  --rate 20000000 --deviation 4000000
```

Tuning and gain do not change samples during file playback or the demo.
IF filtering, polarity and synchronization settings still apply.

Press **F9** to capture raw IQ samples before digital IF filtering. By default
the capture stops after **3 seconds** and saves in the current working
directory, without stopping reception. Press F9 again to stop early. The screen
shows preparation, capture progress, saving and the resulting filename.
Allocation and disk writes run on a separate thread.

Each capture gets a unique frequency/UTC filename ending in `.cf32`, plus a
`.cf32.json` file containing the actual reception settings, sample count, stop
reason and a `playback_command`. Tuning, setting changes, a pause or an input
gap end the current capture, preserving its contiguous prefix. Quitting saves
any partial recording. Use `--record-seconds N` to change the duration, with
limits of 15 seconds and 2 GiB per capture. At 20 MS/s, three seconds uses
approximately **480 MB** of RAM and disk space. F9 is unavailable while the
separate CLI `--record` option is active.

To use the existing recording-on-startup mode, add these options to a hardware command:

```text
--record captures/recording.cf32 --record-seconds 3 --seconds 5
```

Create the output directory first. Recording stores raw IQ before digital IF
filtering in memory and writes it on exit, without overwriting an existing
file. A discontinuity or tuning/gain change restarts collection. Limits are
15 seconds and 2 GiB, whichever is reached first. Three seconds at 10 MS/s
uses about 240 MB. Save the reception settings separately: no metadata is
embedded in the IQ file.

The main screen always shows the version and short Git commit hash at the top
right, including in screenshots. A `-dirty` suffix after the hash marks tracked changes
that were not committed when the receiver was built. The diagnostic text
retains both the commit hash and UTC build timestamp.

## Diagnostic text recording

Press **F10** (or the F10 DIAG button) while the problem is visible. The receiver
immediately saves a screenshot PNG and collects scalar snapshots once per second
for **30 seconds**, then saves one
`atv-diagnose-UTC-NNN.txt` file in the current working directory. F10 stops early;
closing the receiver or returning to setup saves a partial recording. Recording
does not change settings or require the HTTP status server. Diagnostic text writes run
on a separate thread. The screen reports recording, saving, the saved filename or
a save error. **Shift+F10** copies the full saved path for locating the file.
Send the text file **and the initial screenshot PNG** to Rob for analysis. The
text file names the PNG in the same directory. If window capture fails, F10
saves the video pixels and records the graphics error. File creation, encoding
and write errors also appear in the text file alongside the destination.
The recording contains build/platform information,
settings, tuning and AFC state, sync, quality validity, clipping, queue and loss
counters, process CPU usage, total system CPU busy percentage, logical CPU count,
and raw JSON snapshots. CPU values are averages between snapshots; the first
snapshot has no interval measurement. Process CPU is shown as core equivalents
and as a percentage of one CPU and of all reported logical CPUs. One fully used
logical CPU is 1.0 core / 100% of one CPU. System CPU busy also includes other
programs (Linux idle and I/O-wait time are excluded).
Sync diagnostics explain whether the lamp is off because H sync, V sync, both,
or a fresh video frame is missing (150 ms timeout). Each snapshot includes the
latest H decision, the number of pulses that agreed on line timing, and the V
detector's last scan result. Compare V scan, candidate, timing-reset and
confirmation totals across snapshots. For example, repeated candidates with
timing resets indicate that groups were found but failed the timing check.
These detector totals restart when the decoder is initialized.
Cumulative H, V and combined
lock-loss counters are updated at decoder frame callbacks, retaining observed
losses even if sync recovers between snapshots. They start at zero for each
receiver session; initial acquisition is not a loss. Decoder resets and setting
changes can also cause losses. Confirmation ages are measured in decoded fields
for H and sample-clock milliseconds for V, at the last frame callback; `null`
means no confirmation since decoder initialization. These ages stop advancing
when frames stop; use the video age and indicator reason for frame freshness.
Completed frame gaps of at least 150 ms are counted, and the maximum completed
frame gap is retained separately. Gaps can include pauses or setting changes and do not establish SDR
sample loss. An ongoing gap is visible through `video.age_ms` before it is counted
on the next frame. Other brief events between snapshots or frame callbacks may
be missed. Consumed-sample throughput is not a
measurement of SDR transport continuity. No IQ or decoded audio is included.
The screenshot is a separate PNG. Saved files remain on disk until the user
removes them.

## Read-only status interface

The optional HTTP status interface is disabled by default. Enable it with:

```sh
./build/atv-rx --no-wizard --status-server --status-bind 127.0.0.1 --status-port 8765
python3 scripts/read-status.py 127.0.0.1 --port 8765 --once
```

Use the receiver's LAN address or `0.0.0.0` as the bind address to allow remote
clients. The interface has no authentication or TLS; use it on a trusted
network. `--no-status-server` overrides a saved enabled setting. **W** saves
the status settings; changes to bind address, port or enablement apply at the
next start.

```sh
python3 scripts/read-status.py 192.168.1.50 --port 8765 --interval 1
curl http://192.168.1.50:8765/status
```

The Python client uses only the standard library. `GET /status` reports build
information, timestamps, receiver settings, video and audio state, AFC,
stacking, receive queues and quality diagnostics.

### Interpreting measurements

- `video.if_signal_dbfs` is IQ power **after the video IF filter and
  before FM demodulation, excluding DC**: signal plus noise in dBFS, not dBm
  or C/N. `video.signal_dbfs` is the wideband level before that filter, also
  excluding DC. Both measurements remove the measured block's mean I and Q;
  they do not depend on whether the FM path's DC blocker is enabled.
  Earlier builds included DC, so their levels are not directly comparable.
- `video_quality.video_snr_db` is an unweighted diagnostic PAL estimate after
  FM and the selected filtering/de-emphasis. Use it only when `valid` is true;
  otherwise inspect `reason`. A missing value is not zero dB.
- Video-SNR estimates black-to-white amplitude as 7/3 of sync depth and noise
  from the flat end of the back porch, outside the color burst. It depends on
  valid sync and enough usable lines, and is not a calibrated RF measurement.
- Sync lock, color enabled and color lock are distinct states. Lack of color
  lock does not mean the picture lacks synchronization.
- Check `build_utc`, metric ages, quality validity and pause/end/error state
  before comparing snapshots.
- Discontinuities, discarded samples and hardware overflows are cumulative.
  Compare their increases over the timestamp interval; decreasing counters
  can indicate a restart or reset.
- Current queue latency is `1000 * queued_samples / sample_rate_sps` in ms.
  A historical peak does not describe current buffer occupancy.

Bandwidth, gain, detector mode and de-emphasis changes alter measurement
conditions. A single snapshot cannot establish a cause or an optimal setting.
Digital clipping diagnostics indicate sample saturation; they do not detect
all possible analog overload earlier in the receive chain.
An isolated digital rail hit displays a brief amber `IQ PEAK` notice.
Rail hits in three consecutive 100 ms windows display a red
`REPEATED CLIPPING` notice with advice to lower gain. Both kinds of hit
remain included in the cumulative clipping counter; recurrence alone does
not establish the source of the peaks.

## Building the Windows package

The supported cross-build uses Fedora and MinGW-w64, not MSVC. It downloads
pinned dependency versions, verifies SHA-256 checksums, builds the receiver
and collects its DLL dependencies and license notices.

```sh
sudo dnf install make cmake pkgconf-pkg-config curl python3 tar gzip \
  mingw64-gcc mingw64-gcc-c++ mingw64-binutils \
  mingw64-fftw mingw64-freetype mingw64-libpng mingw64-libxml2 \
  mingw64-libusb1 mingw64-bzip2 mingw64-zlib mingw64-win-iconv \
  mingw64-winpthreads mingw64-libstdc++ \
  freetype google-noto-fonts-common google-noto-sans-mono-vf-fonts
make windows
```

Python 3.12 or newer is required. The packaging scripts use Fedora package and
license paths. Outputs are under `build/windows/`:

- `atv-receiver-windows-x64.zip`
- `atv-receiver-windows-x64.zip.sha256`
- `atv-receiver-windows-x64/` — extracted distribution
- `BUILD-INFO.txt` — dependency/build information, outside the ZIP

FFTW is built with SSE2 acceleration for x64; AVX is not required. DLL imports
are checked recursively, and packaging fails on unresolved dependencies.
A successful build or Wine smoke test does not replace reception testing on
a Windows computer with actual SDR hardware.

## Repository contents

| Path | Contents |
| --- | --- |
| `src/` | Receiver, DSP and optional offline signal/evaluation tools |
| `src/nicam_core/` | Integrated NICAM decoder, origin and its license |
| `scripts/` | Build, packaging, status and analysis scripts |
| `docs/images/` | The selected README example image |
| `INSTALL.md` | Detailed installation guide in Dutch |

`build/`, `tests/`, personal notes, recordings and generated screenshots are
excluded from the public repository. The selected README images are the only
screenshots included. Use `captures/` for recordings and `measurements/` or
`build/` for analysis output; these directories are ignored by Git.

`make` builds only the receiver. `make tools` optionally builds `atv-tx`
(an offline IQ generator; it does not transmit) and `atv-eval` (an offline
DSP evaluator). Automated test and benchmark targets require the local
`tests/` sources, which are not distributed in this repository. The receiver,
demo and Windows package build without them.

## License status

A project-wide license has not yet been specified. The integrated NICAM code
has its own [Apache-2.0 license](src/nicam_core/LICENSE) and
[origin/change notes](src/nicam_core/ORIGIN.txt); that license does not
automatically apply to the rest of the project. The Windows package includes
license notices for its bundled dependencies.
