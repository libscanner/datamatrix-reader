# Changelog

## 1.2.11 — 2026-12-19

- **More symbols read in hard conditions.** Skewed symbols get a quadrilateral fitted to the convex hull of the blob (a symbol squeezed along one side is straightened before sampling); a crop with uneven lighting gets a flattened copy as an early candidate; a light-grey stain inside a symbol is now treated as erasures, so Reed–Solomon can still correct it; a symbol size read from the timing pattern is preferred when the border is damaged; a third, wider search window is tried after the first two.
- **New settings for callers with their own detector** (as used by the universal reader): `cropFrame` (the frame is a crop around one detection — reads both polarities), `secondScaleEarly`, `fastWideGeom` (the third, wide fast-path window — switch it off when only one code is wanted), `sharpBudgetMs`, and `Scanner::scan(frame, moduleCount, known)` — codes already read by another reader are not searched again.
- Checked frame by frame against 1.2.10 on our production-line sets: camera conveyor 8924 → 8926 of 8959 (two new frames), pharmacy line 4012 of 4019 — no frame lost, no string changed. Release tests: synthetic failures 7/7, registry test images 55/55.

## 1.2.10 — 2026-12-09

- **More DataMatrix read from network crops.** With the scout network on, crops around network detections get more ways to read before the whole frame is tried: an inverted copy right away when the crop border is dark; a copy with flattened lighting when the border is uneven; the whole crop as one more candidate before small L-finder candidates; a very wide window when the network box covers only part of a large symbol; a crop downscaled by two for dot-peened marks (DPM), where the dots then merge into modules; and crops of a low-contrast frame (2–98 % brightness span under 100 of 255) are taken from a stretched grey copy. A wide retry left out by the crop budget now runs before the whole-frame pass (up to 100 ms). Photos of DataMatrix codes from our demo, all codes, network on, 500 ms: 121 → 140 of 300 frames, median time 387 → 284 ms; synthetic sheets of many low-contrast codes: 2189 → 2200 codes, 63.6 → 48.6 ms per frame.
- **Empty frames end early.** With the network on, a frame where the network sees nothing like a code, or a flat frame (dark, covered lens, plain background), is reported as not found without the full search — new setting `Settings::emptyFrameCut` (on by default). Empty conveyor frames at 500 ms: 298 → 47 ms per frame on average; empty phone frames: 413 → 177 ms. On our labelled frames with real DataMatrix codes no code was lost.
- **Fewer false reads on heavily damaged symbols.** When Reed–Solomon correction uses erasures, the result is now rejected if a random word would fit the remaining check words too often (estimated chance above 0.1 %). False DataMatrix reads on our stress set: 3 → 0. The price is a few small symbols (16×16, 22×22) with 15 % damage or very strong noise: synthetic frames 881 → 877 of 1938.
- **Small frames.** An unread frame of up to 600 px is tried once more upscaled ×2 (bicubic); a tiny frame without a quiet zone is tried upscaled ×4.
- CLI: the explanation of a failed read is built only with `--verbose` (before, it cost time on every unread frame in `--batch` and could end with status 6 instead of 2 on an empty crop).
- The C ABI is unchanged.
- Checked frame by frame against 1.2.9 on our production-line sets: camera conveyor 8923 → 8924 of 8959 (one new frame), pharmacy line 4012 of 4019 — no frame lost, no string changed. Release tests: synthetic failures 7/7, registry test images 55/55; the ARM64 package passed the registry test images (55/55) on a Raspberry Pi.

## 1.2.9 — 2026-12-07

- **Symbols with a shadow at the finder.** New setting `Settings::flatBudgetMs` (0 = off, the default): the budget, in ms, of one more last attempt on a frame that is still unread — the frame downscaled and divided by its local mean brightness over a large window, so uneven lighting is flattened. A shadow (a finger, the edge of a box) touching the solid side of the L finder used to merge with the symbol under the global threshold of the outline search, and the grid never converged; after flattening such a symbol is read in under 300 ms. Only unread frames pay for the attempt, and its time is reserved in advance only when it is at most a third of the frame budget. The Universal Reader turns it on (600 ms, for whole frames and only with the scout network); on our set of unread site photos, with the attempt (2 s): 315 → 397 of 2324 frames; synthetic frames 878 → 903 of 1938, camera conveyor 8923 → 8925; no frame lost, no string changed. With the setting off (the default) the output of dmr is byte-for-byte the same as in 1.2.8.
- Checked frame by frame against 1.2.8 on our production-line sets: camera conveyor 8923 of 8959, pharmacy line 4012 of 4019 — no frame lost, no string changed. Release tests: synthetic failures 7/7, registry test images 55/55; the ARM64 package was run on a Raspberry Pi with the network on: no crashes, output identical to the scalar path.

## 1.2.8 — 2026-12-04

- **Large symbols under a short budget.** New setting `Settings::scaleFirstSide` (off by default): the frame — or the crop around a symbol found by the network — is first read downscaled to a longer side of about this many pixels, with a short budget, and only then searched at full resolution. A large symbol in a phone shot (module of 15–80 px) is not read at full resolution, while the downscaled frame reads it in 25–60 ms; before, under a short budget the search never reached that attempt. The Universal Reader turns it on (side 200); on our set of phone shots with large DataMatrix codes, through the Universal Reader at 500 ms: 62 → 122 codes, at 100 ms: 27 → 89, at 60 ms: 5 → 47; no false reads. With the setting off (the default) the output of dmr is byte-for-byte the same as in 1.2.7.
- **Labels rendered from PDF at 200–300 dpi.** Rendering seams of labels downloaded as PDF ("Chestny ZNAK" personal account) were taken for the quiet zone around the symbol, and the symbol outline was cut. The needed width of the quiet band now depends on the module size, and the solid side of the finder needs one empty line. A real 112-page label PDF rendered at 300 dpi, one thread: 97 → 112 of 112; synthetic labels with text at 350 dpi: 19 → 57 of 60; refusals on such pages are also much faster.
- Checked frame by frame against 1.2.7 on our production-line sets: camera conveyor 8923 of 8959, pharmacy line 4012 of 4019 — no frame lost, no string changed. Release tests: synthetic failures 7/7, registry test images 55/55; the ARM64 package was run on a Raspberry Pi with the network on: no crashes, output identical to the scalar path.

## 1.2.7 — 2026-11-29

- **More cores, shorter frames.** The thread pool now sizes itself by the cores the process may actually use (CPU affinity and the cgroup quota of a container, not the machine total), and on Linux its worker threads ask for the full core frequency (uclamp), so a pool that sleeps between frames does not start the next one on a slow core. The deep search for a single code hands out geometries × candidates in one batch instead of geometry by geometry: without a budget a frame takes 25 % less time on 12 threads and 6–13 % less on 4, with the same answer.
- **All codes under a short budget.** The short round over network crops now also runs when all codes are wanted: crops are read first, the full-frame pass gets what is left, and after 60 % of the budget the remaining crops are still finished (up to 90 %). Network detections that look like QR (three finder patterns in a QR layout) are no longer read as DataMatrix crops. Synthetic frames with 40–50 codes of four kinds (10 DataMatrix, 10 QR and barcodes on each), 4 threads, 500 ms: 253 → 1272 DataMatrix; without a budget 2109 → 310 ms per frame with the same codes. Camera sheets of 20 DataMatrix at 100 ms: 2020 → 2108 codes.
- **The budget is checked inside long steps** — in the candidate threads, in grid refinement, in LSD preparation and in the texture detector — so a frame overruns its budget less: 2448×2048 at 100 ms, overrun 16 → 4 ms; on our candidate-heavy set, frames more than 5 ms over a 100 ms budget 171 → 44, the worst overrun 26 → 13 ms.
- **Polarity is remembered between frames of one stream (single code).** On an inverted conveyor (light code on dark) at 60 and 100 ms: 0 → 450 of 502 frames; without a budget the median frame time 1027 → 9.4 ms. Network crops do not share this memory.
- **fork() is safe.** A child process that keeps using a scanner created before `fork()` no longer hangs on the inherited thread pool: it drops it and starts its own.
- Checked frame by frame against 1.2.6 on our production-line sets: camera conveyor 8923 of 8959, pharmacy line 4012 of 4019 — no frame lost, no string changed. Release tests: synthetic failures 7/7, registry test images 55/55; the ARM64 package was run on a Raspberry Pi with the network on: no crashes, output identical to the scalar path.

## 1.2.6 — 2026-11-25

- **A short time budget no longer runs out before the first pass on large frames.** On frames whose shorter side is 900 px or more, a 60, 100 or 500 ms budget used to go entirely into the reserve for the last attempts (downscaled frame, dark thinning), so the full pass started with no time left. The reserve now takes at most a third of the budget; without a budget and with budgets of 3 s and more the ladder of attempts is unchanged.
- A 704×450 shot pasted into a larger field: 1280×1024 at 60 ms — 7 of 500 → 496 of 500; 2448×2048 at 500 ms — 5 of 250 → 249 of 250; 4000×3000 at 60 ms — 0 of 100 → 100 of 100. No frame lost, no string changed.
- Checked frame by frame against 1.2.5 on our production-line sets: camera conveyor 8923 of 8959, pharmacy line 4012 of 4019 — no frame lost, no string changed.

## 1.2.5 — 2026-11-23

- **Scout network in 8-bit integers.** The network that finds symbols for the all-codes mode now runs on int8 weights and activations (AVX2, AVX-VNNI, AVX-512 VNNI and NEON kernels, chosen at run time; a scalar reference everywhere else). The model was fine-tuned with quantization in the loop against the float network, so the symbol boxes keep their size. The network output is bit-identical between the kernels and to the reference implementation.
- The single-code mode is unchanged: it still runs without the network (with it, a conveyor frame took 1.6–2.2× longer for the same codes).
- The Python package metadata says plainly: commercial, closed-source software.
- Checked frame by frame against 1.2.4 on our production-line sets: camera conveyor 8923 of 8959, pharmacy line 4012 of 4019 — no frame lost, no string changed.

## 1.2.4 — 2026-11-17

- **Faster scout network, the same output.** The network inside dmr no longer zero-fills and reallocates its tensors on every frame (they live between frames, in buffers shared by lifetime — 26 MB at a 1 MP input), fuses the upsampling with the addition, applies SiLU right after each convolution strip, downsizes the frame with AVX2 kernels and runs wide 3×3 convolutions directly, without im2col. The network output is bit-identical to 1.2.3 (layer hashes checked on camera frames, AVX2 and scalar), so the same codes are found.
- The dmr utility with PNG decoding, 12 threads, 10 DataMatrix per frame: 20 MP camera frames — median 269 → 243 ms, 40 MP — 573 → 525 ms; large frames and frames with ~50 codes — unchanged.
- **License server refusal explained.** A request without a nonce is now refused by the server with the code `CLIENT_OUTDATED` (before, the text "nonce is required" was shown as is); dmr explains it: an outdated program or a request altered on the way (a proxy, an antivirus that inspects HTTPS).
- Checked frame by frame against 1.2.3 on our production-line sets in both modes: camera conveyor 8923 of 8959 (all codes: 8921), pharmacy line 4012 of 4019 — no frame lost, no string changed; all codes mode is 6 % faster on both sets.

## 1.2.3 — 2026-11-17

- **Dark thinning on network crops — only on the wide retry.** In 1.2.2 the thinning attempt with its extra 100 ms also ran on the first, tight pass (5 % margin). The tight window cuts the symbol, so such a crop was not read with thinning either and only paid for it; the wide retry read it anyway. Now the tight pass and the short round go without thinning, as in 1.2.1, and the wide retry keeps it.
- 12 threads, 4 s budget, against 1.2.2: frames up to 8 MP with up to 50 codes, all codes — median 740 → 642 ms with the same codes (1.2.1: 554 ms); 20 MP camera frames with 10 DataMatrix — 784 of 810 codes (785 in 1.2.2), p90 679 → 339 ms; 24–48 MP frames — the same codes, 943 → 824 ms; the roll with spread ink — the same 5 of 9 photos.
- Checked frame by frame against 1.2.2 on our production-line sets in both modes: camera conveyor 8923 of 8959, pharmacy line 4012 of 4019 — no frame lost, no string changed.

## 1.2.2 — 2026-11-17

Industrial camera frames of 20–40 megapixels: the scout network now sees the codes on them, also on very dark and overexposed frames.

- **Network on large and dark frames.** On frames larger than 8 MP the network looks at a 1 MP input instead of 250 thousand pixels (the symbols there were too small for it); dark and low-contrast frames are stretched in brightness before the network.
- **Short round of crops.** When the number of codes is given (`maxCodes` > 0), the crops are first read with a short time limit (25 ms tight, 80 ms wide); the rest of the frame is cancelled as soon as that many codes are read; crops left unread get the full limit in the second round.
- **Cancellation from outside** (`dmr::deadline::CancelScope`) is checked inside the pipeline.
- **`Settings::thinShare`** — share of the frame budget kept for the thinned-dark attempt (spread ink); the network crops set it, so a symbol with spread ink on a crop is read in 30–200 ms instead of not at all.
- **Faster PNG loading** — 8-bit gray and RGB through libdeflate and our own row filters (bit-exact with libpng): a 20 MP PNG in 165 ms instead of 269.
- 12 threads, 4 s budget, 10 DataMatrix per frame: 20 MP camera frames — 785 of 810 codes instead of 611, median 267 ms instead of 673; 40 MP — 200 of 200 instead of 156, 580 ms instead of 1077; overexposed 20 MP — 200 of 200 instead of 142; dark synthetic frames with 50 codes — 98.9 % of DataMatrix instead of 91.1 %; dark 24–48 MP frames — 338 of 338 instead of 283.
- The cost: with all codes on frames up to 8 MP with dozens of symbols, the median frame time is about a third longer (554 → 742 ms on our 50-code set).
- Single-code mode is unchanged. Checked frame by frame against 1.2.1 on our production-line sets in both modes: camera conveyor 8923 of 8959, pharmacy line 4012 of 4019 — no frame lost, no string changed, same speed.

## 1.2.1 — 2026-11-15

More codes read when several are wanted: the network crops are cut tighter.

- **Tighter crops.** A place found by the network is now read first from a crop with a 5 % margin around it (it was 30 %); only if that fails, again with 30 % — the network box is sometimes smaller than the symbol. The wide crop took in the label edge and the background, the fast pass broke on those straight lines, and the crop fell into a deep search that did not fit its 250 ms. All the source crops of our test frames are read on their own; what was lost was the crop window.
- **Several symbols under one detection.** A detection four times larger than the median one in the frame (the network boxed several symbols together) is read for several codes instead of one.
- 16 DataMatrix symbols per frame, all codes, 8 cores, 4 s budget: 12-megapixel frames — 96.8 % of codes instead of 87.6 % (all 16 read on 70 % of frames instead of 24 %), 0.45 s instead of 0.37 s per frame; crops of real photos — 88.2 % instead of 79.1 %; with 1–10 codes per frame — 97.0 % instead of 84.4 %, and faster (0.15 s instead of 0.19 s). A longer, adaptive crop time limit was also tried: 1–2 points more at 2.5–4 times the frame time, not taken.
- Single-code mode is unchanged. Checked frame by frame against 1.2.0 on our production-line sets in both modes (one code and all codes): camera conveyor 8923 of 8959, pharmacy line 4012 of 4019 — no frame lost, no string changed, same speed.

## 1.2.0 — 2026-11-15

A symbol-finding network inside the library: much better and faster when several codes are wanted; single-code reading is unchanged.

- **Symbol-finding network (`Settings::netMode`).** A small network, compiled into the library, finds where the symbols are; each place is read from its crop, and the whole frame is searched only if the crops read nothing. `Auto` (the default) turns it on when more than one code is wanted (`maxCodes != 1`); `On` — always; `Off` — never. On crops of real photos with 16 DataMatrix symbols per frame: all 16 read on 32 % of frames instead of 0 %, 79 % of codes instead of 23 %. On 12-megapixel frames with 16 symbols: 87 % of codes instead of 50 %, 0.28 s instead of 0.98 s on 8 cores. In single-code mode `Auto` keeps the network off, so a conveyor or camera stream reads exactly as before.
- **Thread limit (`Settings::threads`).** How many threads one `scan()` may use, including the caller: 0 — all cores (default), 1 — only the caller. The result does not depend on it. Set it in a container with a CPU quota (the library sees all host cores there) or when several scanners share a machine.
- **Faster with several cores.** The network and its crops run on the library's thread pool. A 12-megapixel frame with 16 symbols: 0.97 s on one core, 0.37 s on four, 0.28 s on eight.
- **C ABI 3.2:** `net_mode` and `threads` appended to `dmr_settings_t`; programs built with a 3.0–3.1 header get the defaults. **Python:** `Settings.use_net` (None / True / False) and `Settings.threads`. **Command line:** `--net auto|on|off`, `--threads N`.
- Checked frame by frame against 1.1.3 on our production-line sets in the default (single-code) mode: camera conveyor 8923 of 8959, pharmacy line 4012 of 4019 — no frame lost, no string changed, same speed. Looking for all codes (`--codes 0`) on the same single-symbol streams the frames are read 7–16 times faster (median 436 → 26 ms and 193 → 27 ms); 3 of 12 978 frames that 1.1.3 read only thanks to the stream size hint are not read there (the hint is not built when the crops read the frames), one new frame is read.

## 1.1.3 — 2026-11-14

Vector kernels for ARM (NEON) and AVX-512; reading is exactly the same as in 1.1.2.

- **AVX-512.** On processors with AVX-512 (F, DQ, BW, VL — Intel Xeon since Skylake-SP, Ice Lake, Sapphire Rapids; AMD Zen 4 and Zen 5) the library uses 512-bit kernels for image warping, line segment detection, adaptive threshold, box filter, smoothing and the module grid; elsewhere it uses AVX2 as before. On an AMD Ryzen 9 9950X3D (Zen 5), one core: −6.5 % mean and −7.7 % median time per frame against AVX2 on our pharmacy-line set, same strings; no clock drop under AVX-512. `DM_SIMD=avx2` forces the AVX2 kernels.
- **ARM (NEON).** Three more kernels on 64-bit ARM (integral image, colour to gray, column sort): −1.6…−2.5 % per frame on a Raspberry Pi 4, one core.
- **Builds with GCC 14** (Debian 13 and newer): the bundled zlib is configured with `HAVE_UNISTD_H`.
- Checked frame by frame against 1.1.2 on our production-line sets: camera conveyor 8923 of 8959, pharmacy line 4012 of 4019 — no frame lost, no string changed.

## 1.1.2 — 2026-11-11

Faster on phone photos.

- **Large candidates are downscaled in the full pass.** A candidate cut out larger than 640 pixels is now downscaled by block averaging before decoding (the previous limit was 2048). A large symbol on a phone photo — 15–80 pixels per module — is read by the full pass itself instead of waiting for the retries added in 1.1.1.
- **Soft gate detectors only on small frames.** The extra detectors for strongly tilted symbols (65–70° plane tilt) run only on frames whose shorter side is under 1000 pixels — camera and conveyor frames. On a phone photo they took 1.1–2.8 s of a 4 s budget on two cores and read nothing.
- On 609 unread photos from our online demo and chat bot, 2 cores and a 4 s budget, as in our demo: the same 95 photos read, median time 3025 → 2810 ms; of 38 hard photos 10 read (9 in 1.1.1).
- Checked frame by frame against 1.1.1 on our production-line sets: camera conveyor 8923 of 8959, pharmacy line 4012 of 4019 — no frame lost, no string changed; with 60 and 100 ms budgets the conveyor reads the same frames.

## 1.1.1 — 2026-11-10

Reads large symbols on phone photos.

- **Large symbol, large module.** A DataMatrix that fills a big part of a phone photo — 500–1800 pixels across, 15–80 pixels per module — was found but not read: the sampling grid caught on the print texture inside the modules. When nothing is read, the reader now retries each large candidate found by the full pass (up to two) cut out with a margin and downscaled so that the symbol is about 240 pixels across, and also the whole frame downscaled by 4, 6 and 8 for symbols the detectors see only in pieces (dot-peen marking, laser on metal, a symbol filling the whole frame). Each retry has its own time limit within the frame's budget; with short budgets (a conveyor camera, 60–100 ms) the retries are skipped.
- On 609 unread photos from our online demo and chat bot, with a 3 s budget: 73 → 101 photos read, no string changed. Of 38 sharp DataMatrix photos that another open-source reader reads and we did not, 12 are now read.
- Checked frame by frame against 1.1.0 on our production-line sets: camera conveyor 8923 of 8959, pharmacy line 4012 of 4019; no frame lost, no string changed. With 60 and 100 ms budgets the conveyor reads the same frames. Only frames that are not read at all spend more time, within the same budget.

## 1.1.0 — 2026-11-06

Licensing for containers; reading is exactly the same as in 1.0.14 (checked frame by frame on our production-line sets: camera conveyor 8923 of 8959, pharmacy line 4012 of 4019, no frame lost, no string changed).

- **Containers: instance license.** In Docker and Kubernetes the library now runs under an *instance* license: each running process takes a seat on the license server at start, reports in the background every 30 minutes and frees the seat on a normal exit; containers can be recreated freely. Pass the key in the `DMR_LICENSE_KEY` environment variable or as the `/run/secrets/license.key` secret (checked in that order, then the key file next to the library). What counts is how many instances run at the same time; peaks up to twice the purchased number are allowed within a monthly allowance. Without a connection to the license server an instance keeps working for 7 days since its last report.
- **No trial without a key in a container.** Container state disappears on every restart, so a local trial would restart forever; instead get a container trial key (2 instances, 30 days) in your account. Outside containers the 30-day trial works as before. A machine license key is not activated in a container — the message says an instance license is needed.
- **Worker processes after fork** (gunicorn with `--preload`, `multiprocessing`, uWSGI without `lazy-apps`) are separate instances: each worker takes its own seat on its first scan, and a master process that does not scan itself frees its seat within 30 minutes.
- **Emergency extension.** If our license server is unavailable for a long time, the offline period can be extended by a signed notice published on independent mirrors (up to 30 days); the library fetches it by itself. `LicenseStatus::emergencyUntil` (`emergency_until` in Python and in `--license status --json`) shows the extended deadline.
- **Offline machines for the whole term.** A machine without internet can be activated with a file for the whole paid subscription term: tick "Machine without internet — work the whole term offline" when uploading the activation request in your account.
- Details: [license in Docker and Kubernetes](https://libscanner.com/en/articles/library-license-docker-kubernetes/).

## 1.0.14 — 2026-11-04

Reads codes with heavy ink spread, and code images with no margin.

- **Ink spread.** When the dark modules are printed noticeably thicker than the light ones (smeared ink, an over-exposed phone photo), the symbol size measured from the alternating border pattern came out wrong (a 36×36 symbol was measured as 32, 48, 52 or 72) and the grid drifted by a module. Frames on which nothing was read now get two last attempts with the dark modules thinned by one pixel on each side (3×3 maximum filter): at full resolution and downscaled by two. Each has its own 300 ms limit, reserved up front only when the frame's time budget is at least three times that; with short budgets (a conveyor camera, 60–100 ms) the attempts are skipped and reading is exactly as before.
- **No margin.** A small image (up to 512 pixels) whose symbol fills the whole frame, with no quiet zone at all, is retried with a white border added. Corners are reported in the original image's coordinates.
- On 69 unread photos from our online demo and chat bot, with a 3 s budget: 1 → 25 read. On a second set of 173 sharp unread DataMatrix photos: 2 → 10, all strings confirmed by another reader.
- Checked frame by frame against 1.0.13 on our production-line sets: camera conveyor 8923 of 8959, pharmacy line 4012 of 4019; no frame lost, no string changed. With 60 and 100 ms budgets the conveyor reads the same frames as 1.0.13. Only frames that are not read at all spend up to 0.6 s more.

## 1.0.13 — 2026-11-02

Messages in English.

- The command-line tool, license messages, errors and the debug log now speak English on any non-Russian system and Russian on a Russian one. `--lang ru|en` or the `LIBSCANNER_LANG` environment variable set the language explicitly. `--json` output and `--batch`/`--serve` result lines do not depend on the language.
- `dmr::setMessageLanguage()` / `dmr::messageLanguage()` (`dmr/Diagnostics.h`) choose the language from a program; the Python package follows `LIBSCANNER_LANG` and the system language.
- File paths that are not ASCII: on Windows they are converted through the Windows code page instead of the C runtime locale, on POSIX passed as bytes unchanged.
- Reading is unchanged. Checked frame by frame against 1.0.12 on our production-line sets: camera conveyor 8923 of 8959, pharmacy line 4012 of 4019; no frame lost, no string changed.

## 1.0.12 — 2026-10-22

Reads a white label on a dark container when the dark background comes right up to the code.

- When the symbol's quiet zone is about one module or less and a dark surface (a can, a bottle) touches the code on several sides, the symbol and the background used to merge into one blob: the symbol outline snapped to the crop axes and lost the symbol's tilt, and grid refinement then put the edge on the background. Now such a candidate gets a twin in which the dark area connected to the crop border is painted as paper, and the twin is read before the deep search. Clean symbols that previously failed in 1.8–2.7 s now read in 0.2–0.4 s.
- Checked frame by frame against 1.0.11 on our production-line sets: camera conveyor 8923 of 8959, pharmacy line 4012 of 4019; no frame lost, no string changed. Time on readable frames is unchanged (p90 14.6 ms); frames that are not read at all spend a few milliseconds more.

## 1.0.11 — 2026-10-21

Better reading of large phone photos with big, smeared modules.

- After the frame downscaled by two (1.0.9), frames at least 1050 pixels on the shorter side get one more attempt, downscaled by three. Modules of 25–30 pixels with heavy ink spread or thermal-print dropouts stay textured after 2×2 averaging; after 3×3 they are read by the first fast pass in 20–80 ms. Each attempt keeps its own 200 ms limit.
- Time for these attempts is now reserved up front: on a large frame the full-resolution search stops that much earlier, so a frame whose full search runs into the time budget still gets its downscaled attempts. Before, such photos were cut off by a 3 s budget before reaching the attempt that reads them.
- On 104 unread photos from our online demo, with a 3 s budget: 5 → 15 read, all with valid GS1 structure.
- Checked frame by frame against 1.0.10 on our production-line sets: camera conveyor 8923 of 8959, pharmacy line 4012 of 4019; no frame lost, no string changed (their frames are below 900 pixels and are not affected). Corpus frames upscaled 2× and 3× (800 each): no frame lost or changed, same time.

## 1.0.10 — 2026-10-19

- **New license signing key.** Our hosting provider reported unauthorised access to its virtualisation platform on 17 October 2026; the server's license signing key is considered compromised and has been replaced. Licenses are now signed with the new key, which only 1.0.10 trusts — **update to 1.0.10 before activating a license**. Earlier versions do not accept licenses issued from now on.
- `Scanner::scanFile()` (C++), `dmr_scanner_scan_file()` (C ABI 3.1), `Scanner.scan_file()` / `dmr.scan_file()` (Python): load an image from disk and scan it under one frame deadline. Separate `loadImage()` + `scan()` each had their own deadline, so a heavy file could take two budgets.
- The extra attempt on a frame downscaled by two (1.0.9) now counts the downscaling itself against its 200 ms, and is skipped for frames above 24 MP, where downscaling alone takes longer than that.
- Online activation sends the product of the build: a key for another product is rejected by the server without taking a seat.
- `--timeout-ms 0` help text and comments: 0 means the 60 s ceiling, not "no limit" (behaviour unchanged since 1.0.8).
- Checked frame by frame against 1.0.9 on our production-line sets: camera conveyor 8923 of 8959, pharmacy line 4012 of 4019; no frame lost, no string changed.

## 1.0.9 — 2026-10-17

One more attempt on frames where nothing was read: the frame is downscaled by two (2×2 block averaging) and read again, within 200 ms of the remaining time budget. This rescues large symbols printed with heavy ink spread on crumpled film — around 15 pixels per module, where the print texture inside a module confused grid refinement at full resolution; downscaled, such a frame is read by the first fast pass in 20–50 ms. It applies only to frames at least 900 pixels on the shorter side.

- Checked frame by frame against 1.0.8 on our production-line sets: camera conveyor 8923 of 8959, pharmacy line 4012 of 4019; no frame lost, no string changed.
- Frames that are read are not slower. Frames that are not read at all spend at most 200 ms more, and never beyond the frame budget (`Settings::budgetMs`).

## 1.0.8 — 2026-10-15

Security and robustness fixes from an internal audit. Recognition results are unchanged: checked frame by frame against 1.0.7 on our production-line sets — camera conveyor 8923 of 8959, pharmacy line 4012 of 4019; no frame lost, no string changed.

- **C ABI 3.0 — rebuild required for C callers.** `dmr_settings_t` now has an `abi_tag` field (`DMR_SETTINGS_TAG`) right after `struct_size`, and `struct_size` must lie between `DMR_SETTINGS_MIN_SIZE` and `DMR_SETTINGS_MAX_SIZE`. Settings built with an older header are rejected instead of being read past the end of the caller's struct (with a 1.x header and a large `max_codes` they used to pass the size check). Initialise settings with `DMR_SETTINGS_INIT` (C) or `dmr_settings_prepare(&s)` (C or C++). The library file keeps its name (`dmr_c.dll`, `libdmr_c.so`). The C++ API and the Python package are unaffected; the Python package requires ABI 3.x.
- **No unbounded frames.** `Settings::timeoutMs` = 0 (and any value above 60 000) now means a 60 s ceiling instead of "no limit": a corrupted 144×144 symbol in a 9 KB PNG could keep the search busy for 40 s and more. For images from untrusted sources also set `budgetMs`.
- `Settings::warpScales` accepts 1–32 pixels per module; other values are skipped (Python: `ValueError`). `{400}` asked for 2.75 GB per candidate.
- Progressive JPEG: the scan limit is now 5·10⁸ scans × pixels (at least 16 scans, at most 100), so one file can no longer cost 6–7 s of decoding; honest files with 6–10 scans are unaffected.
- Corners of a mirrored symbol (printed on the back of a film) are now reported in frame coordinates; the L-pattern corner used to land on the opposite side of the symbol.
- Python: calls to one `Scanner` from several threads are serialised; `close()` during `scan()` in another thread no longer frees the scanner under a running search.
- Windows: a shared `%ProgramData%\dmr` copy of the license state owned by another non-admin user is ignored rather than read.
- Minor: a signed overflow in the AVX2 integral image tail; stale candidate indices after a rejected mirrored/inverted pass.

## 1.0.7 — 2026-10-10

- Reads frames that other readers read and earlier versions did not:
  - symbols on a cylinder (bottle, tube): the module grid now follows the alternating edges of the symbol, so a label bent by 120–180° is read (on synthetic sweeps 40 of 72 frames before, 71 now);
  - pale symbols on a white label (print contrast 0.12–0.08): 0 of 72 before, 72 now;
  - mirrored symbols (printed on the back of a transparent film): 0 of 24 before, 24 now;
  - codes under glossy film with a glare spot, and pale codes where trimming cut off a row of modules: 4 more frames of 327 on our pharmacy-package set;
  - symbols on a plane tilted by 70–75°, and symbols at 2.4–2.9 pixels per module where the default resampling scale missed the modules;
  - symbols filled to capacity (no pad codewords) now accept erasures when at least 8 syndromes remain unused.
- On synthetic sweeps of 648 frames (tilt, bend, contrast, noise, damage, gain, mirror) 451 are read instead of 306; no false reads there or on 3500 frames without a valid code.
- Checked frame by frame against 1.0.6 on our production-line sets: camera conveyor 8923 of 8959 (+1), pharmacy line 4012 of 4019 (+1); no frame lost, no string changed. Frames that are read are not slower; frames that are not read at all spend about 0.1 s more on the extra attempts (cut by the time budget, if set).

## 1.0.6 — 2026-10-09

- Faster on frames that the fast path does not read (about one frame in eight on a pharmacy line): grid refinement on the first detector's candidates now runs before the second detector, the search goes depth-first per candidate, the texture detector uses two variance windows instead of four, and the deep-search ladder is ordered by measured yield. On a 500-frame pharmacy-line sample the 90th percentile of per-frame time went from 51 to 15 ms; frames read within a 60 ms budget went from 472 to 495 of 499 readable, on a 299-frame conveyor sample from 285 to 295 of 296. Well-readable frames are unchanged.
- With a time budget (`Settings::budgetMs`), a stage whose typical cost exceeds the remaining time is no longer started; the slow tail passes (soft gates, inverted candidates) run only in the pass without a symbol-size hint.
- `Settings::mcHintRun`: documented that on a line where the symbol size changes from batch to batch the hint should be disabled (0).
- Checked frame by frame against 1.0.5 on our production-line sets: camera conveyor 8922 of 8959 frames, pharmacy line 4011 of 4019 — identical strings; synthetic sets and multi-code mode unchanged.

## 1.0.5 — 2026-10-09

- New: inverted symbols — light modules on a dark background (laser marking on dark plastic, print on black packaging) — are read. On synthetic frames 24 of 24 instead of 0. When nothing has been read on a frame, the first candidate crops are retried inverted on the fast path; frames that are read are not affected. An inverted frame currently costs about 1 s, because it goes through the regular search first.
- Checked frame by frame against 1.0.4 on our production-line sets: camera conveyor 8922 of 8959 frames, pharmacy line 4011 of 4019 — identical; no false reads on 4000 frames without a valid code; per-frame time on frames that are read is unchanged (a frame that is not read at all pays up to six extra fast attempts).

## 1.0.4 — 2026-10-09

- Fixed: a white label on a dark box with the label edge one or two modules from the symbol was not read (the symbol merged with the dark background). At a 2-module edge the read rate went from 5 of 12 to 12 of 12 on synthetic frames, at 1 module from 0 to 8 of 12.
- Fixed: a symbol touching the edge of the frame was never read (its finder pattern was smeared outside the frame); it is read now.
- Fixed: a false read — a 40×40 symbol with text right next to two of its sides could decode to garbage when all error-correction capacity was spent on erasures. At least four syndromes are now always left to verify the result; multi-block symbols without pad codewords get the same margin as one-block ones. No false reads on 4000 frames without a valid code (text, QR, Code 128, fake and half symbols, overdamaged and mirrored symbols).
- Dot-peen (DPM) marking reads markedly better: 8–12 of 12 synthetic frames instead of 0–8.
- Checked frame by frame against 1.0.3 on our production-line sets: camera conveyor 8922 of 8959 frames (+2), pharmacy line 4011 of 4019 (unchanged); no frame lost, no string changed; per-frame time unchanged.

## 1.0.3 — 2026-10-08

- Fixed: symbols on a plane tilted by 40–60° (strong perspective) are found; at 50° the read rate went from 16 % to 100 % on synthetic frames.
- Fixed: a uniform grid inside a one-block symbol could be accepted as a code with an empty string; it is now rejected.
- Error correction now also works for symbols without pad codewords (errors up to (nsym − 3) / 2).
- Checked frame by frame against 1.0.2 on our production-line sets: camera conveyor 8920 of 8959 frames (+1), pharmacy line 4011 of 4019 (unchanged); no frame lost, no string changed; per-frame time unchanged.

## 1.0.2 — 2026-10-08

- Fixed: a symbol rotated by exactly 45° (also 135°, 225°, 315°) was not found — the corner ordering collapsed the quadrilateral into a triangle. Any rotation angle is read now.
- Fixed: a symbol on a light label lying entirely inside the candidate crop (a white label on a grey box) was not found; the background ring around the label is now discarded.
- Read rate and per-frame time on the production-line frame sets are unchanged.

## 1.0.1 — 2026-10-07

- Fixed: frames in `Rgb8` and `Rgba8` pixel formats were rejected — `scan()` returned `NotFound` immediately, so a camera delivering RGB frames read nothing. They are now read exactly like the same frame in `Bgr8` / `Bgra8` (the caller's buffer is not modified).
- Python package is published on PyPI as `libscanner-dmr` (imported as `dmr`); the wheels are named `libscanner_dmr-*.whl`.

## 1.0.0 — 2026-10-04

First public release.

- C++20 static library `libdmr.a` (headers `include/dmr/`), flat C ABI library `dmr_c` (`dmr/dmr_c.h`).
- Python package `dmr` (wheels for Windows x64 and Linux x86-64, ARM64, ARMv7; Python 3.9+), with the `dmr` command.
- Command-line tool `dmr`: single image, `--batch`, `--folder`, `--serve`, `--license`.
- Presets `Settings::stream()`, `single()`, `multi(n)`; optional GS1 structure check (`requireGs1`).
- Platforms: Windows x64, Linux x86-64, Linux ARM64, Linux ARMv7 (Raspberry Pi).
- 30-day trial from the first run on a machine; license activation online or offline.
