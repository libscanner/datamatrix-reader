#pragma once

// ═══════════════════════════════════════════════════════════════════════════
//  dmr/Settings.h — scanner operating mode
//
//  Every default here was chosen by measurement, not by taste; the key
//  reasoning is summarized in the comment to each field.
//
//  That is why PRESETS come first, not fields. Knowledge such as "trying
//  several symbol sizes suits a folder of images and hurts a camera stream"
//  is useless if the caller never reads it and ends up with a default that
//  does not fit their case. A preset carries that knowledge in its name.
//
//  What is NOT here: the hypothesis ladder — the set of rectification
//  geometries, grid refinement modes and blending ratios tried on a frame that
//  failed to decode. That is the internal search strategy, not an operating
//  mode; it may change between versions and is not part of the API contract.
// ═══════════════════════════════════════════════════════════════════════════

#include <string>
#include <vector>

#include "Image.h"   // ImageLimits

namespace dmr {

struct Settings {
    // ── Presets ────────────────────────────────────────────────────────────

    /// A stream of frames with ONE kind of label: a conveyor, a camera. Default.
    ///
    /// The symbol size in such a stream does not change for hours, so the hint
    /// from previous frames is on (mcHintRun), and trying multiple sizes is
    /// off: in a camera stream it practically never adds a read, while every
    /// failed frame pays for it in time.
    static Settings stream();

    /// One-off images: a folder, a single file, a manual check.
    ///
    /// Frames are unrelated, so there is no per-stream hint; trying multiple
    /// sizes is on instead — it recovers exactly those frames that otherwise
    /// fail to decode. The cost is known and high: a failed frame takes
    /// several times longer (seconds instead of fractions of a second).
    static Settings single();

    /// Several codes per frame.
    ///
    /// Several times more expensive, and not because of extra decode attempts:
    /// early exit is the main saving on a conveyor, as the vast majority of
    /// frames are decoded on the first or second candidate. Looking for several
    /// codes means going through all candidates and paying the cost of a
    /// failure on EVERY frame. Best combined with budgetMs.
    ///
    /// @param maxCodes  0 — as many as found, N — at most N.
    static Settings multi(int maxCodes = 0);

    // ── What to look for ───────────────────────────────────────────────────

    /// How many codes to look for per frame: 1 — one (default), 0 — as many as
    /// found, N — at most N. For the cost see multi().
    int maxCodes = 1;

    /// Accept only GS1-formatted marking codes.
    ///
    /// A successful Reed-Solomon correction does NOT prove a correct read: with
    /// many erasures it can converge to a different valid codeword. This has
    /// been observed: the reader returned success with garbage, and neither
    /// the scheme structure nor the pad check per the standard rejected it. The
    /// check looks at the format: AI 01, fourteen GTIN digits with a MATCHING
    /// check digit, then AI 21.
    ///
    /// Off by default: it turns a general-purpose scanner into a GS1-specific
    /// one, and codes with a different structure will be rejected.
    bool requireGs1 = false;

    /// Symbol rotation, 0..3 — quarter turns clockwise; -1 — auto-detect.
    int forcedRotation = -1;

    // ── How much to spend ──────────────────────────────────────────────────

    /// The largest frame the scanner agrees to process: 16384 per side and
    /// 100 MP by default. A larger frame gets Status::ImageTooLarge at once,
    /// without processing. Pass the same limit to loadImage(): there it is
    /// checked against the file header, before memory for pixels is allocated.
    ///
    /// This is a protection, not a quality setting: a camera frame fits with a
    /// large margin, while without a limit a file of a few dozen bytes with a
    /// 1 000 000 x 1 000 000 header eats all the process memory.
    ImageLimits imageLimits;

    /// Time budget per frame, ms; 0 — unlimited.
    ///
    /// The deadline is SOFT. It is checked between stages, not inside them:
    /// rectification or a single decode cannot be interrupted midway, so the
    /// frame time may exceed the budget by the duration of the running stage.
    /// The lower bound is the first detector: without candidates there is
    /// nothing to spend the budget on, and on a frame with heavy texture the
    /// detector alone can take well over a hundred milliseconds.
    ///
    /// The budget also selects what to trade for speed in the deep search:
    /// when set, the scanner minimizes frame latency; when not set, CPU time.
    /// For the detector and the fast path the same is decided by rowParallel.
    /// The result is the same in all cases.
    double budgetMs = 0.0;

    /// Safety timeout: time limit per frame, ms; 0 — no limit.
    ///
    /// A protection against hostile frames, not a latency setting: a frame
    /// filled edge to edge with hatching or texture can otherwise keep the CPU
    /// busy for minutes. The deadline works like budgetMs — if both are set,
    /// the smaller applies, on expiry the result is marked timedOut — and is
    /// just as soft.
    ///
    /// The only difference from budgetMs: the safety timeout does NOT select
    /// what to trade for speed (see above). That is why it is on by default
    /// without changing either the result or the cost of a normal frame: a
    /// camera image is processed in tens of milliseconds, a failed one with
    /// size search in seconds. Turn it off (0) only for processing trusted
    /// images for which ten seconds is not enough. Off (0) and any larger
    /// value mean the 60 s ceiling: a frame is never processed longer. For
    /// images from an untrusted source set budgetMs as well.
    double timeoutMs = 10000.0;

    /// Split image-kernel rows — rectification, detector smoothing and
    /// gradient, module thresholds — across threads while a frame is processed
    /// on one thread: in the detector and the fast path. The result does not
    /// depend on it.
    ///
    /// This trades CPU time for latency. For a camera delivering a frame per
    /// second, frame latency drops noticeably (most at the high percentiles).
    /// CPU time per frame roughly doubles, and when processing frames back to
    /// back on a power-limited machine the wall-clock gain disappears: busy
    /// cores lower the main core's frequency. Turn it off if several scanners
    /// run on the machine or throughput matters more than frame latency.
    bool rowParallel = true;

    /// How many symbol sizes to try when the size estimate cannot be trusted;
    /// 1 — do not try others.
    ///
    /// The run-length size estimate can fail, and its failure means the size
    /// was taken from the correlation maximum — a quantity that carries no
    /// signal on a blurred alternating pattern. Then, as a last pass and only on
    /// a frame where NOTHING was decoded, sizes from a ranked list are tried.
    /// For the cost see single().
    int maxSizeTries = 1;

    /// Rectification canvas scales for the LAST pass, pixels per module. Empty
    /// — do not try.
    ///
    /// At two or three pixels per module in the source, the canvas scale is a
    /// lottery: an image may decode at most scale values yet fail at exactly
    /// the default one. This search recovers a small share of otherwise failed
    /// frames.
    ///
    /// Expensive: a new scale requires a new rectification, which is the most
    /// expensive part. Best enabled together with requireGs1 — the search
    /// increases the number of attempts and with them the chance of a false
    /// convergence.
    ///
    /// Values outside [kMinWarpScale, kMaxWarpScale] are skipped by the
    /// scanner: the canvas grows with the square of the scale, and {400}
    /// asked for 2.75 GB per candidate.
    std::vector<int> warpScales;
    static constexpr int kMinWarpScale = 1;
    static constexpr int kMaxWarpScale = 32;

    /// Parse the list of scales from a string such as "7,8,10".
    ///
    /// Provided by the library because settings arrive as strings not only
    /// from the command line but also from configuration files or form fields,
    /// and there is no need for every caller to parse them again. Unparsable
    /// values and values outside [kMinWarpScale, kMaxWarpScale] are silently
    /// skipped — this is a setting, not user input, and there is nothing to
    /// fail on.
    void setWarpScales(const std::string& list);

    /// How many candidates to take from the L-pattern detector.
    ///
    /// Six is more than enough for one symbol. Candidates are suppressed by
    /// overlap, so they are spread over the frame, but on a frame with four or
    /// five symbols six boxes may not suffice. Each extra candidate means one
    /// more full decode pass.
    int maxCandidates = 6;

    /// Share of the frame budget to keep for the last attempt — the frame with
    /// thinned dark (spread ink) — when the budget is short; 0 — keep none.
    ///
    /// Normally this attempt gets time only when it is at most a third of the
    /// frame budget: a conveyor camera (60–100 ms) would otherwise not have
    /// enough for the full frame. A crop around a found symbol (250 ms budget)
    /// never has enough, and a symbol with spread ink is not read there: the
    /// full search of the crop takes the whole budget, while the thinned crop
    /// of such a symbol reads in 30–200 ms. Set by the network crops (Scanner)
    /// and by unir — together with a crop budget extended by this share; an
    /// ordinary frame does not need it.
    double thinShare = 0.0;

    /// The frame (or the crop around a found symbol) is first read downscaled
    /// so that its longer side becomes about scaleFirstSide pixels, with a
    /// short budget; if nothing is read, the ordinary search gets the rest of
    /// the budget. 0 — do not try.
    ///
    /// A large symbol in a phone shot (module of 15–80 pixels) is not read at
    /// full resolution: the grid locks onto the print texture inside a
    /// module. The downscaled frame reads it in 25–60 ms, but the search
    /// reaches that attempt only after the full pass, and under a short
    /// budget nothing is left for it. Set by unir — for the network crops and
    /// the whole frame; on frames with small symbols (conveyor, code sheets)
    /// the attempt only adds to the time of a refusal.
    int scaleFirstSide = 0;

    /// Budget, ms, of a last attempt on a frame with flattened lighting
    /// (brightness divided by its mean over a large window); 0 — do not try.
    ///
    /// A shadow (a finger, the edge of a box) touching the solid side of the
    /// L finder falls into "dark" together with the symbol under the global
    /// threshold of the outline search: the outline follows the symbol with
    /// the shadow, and the grid does not converge. After flattening the
    /// shadow is gone and such a symbol is read in a fraction of a second.
    /// Only unread frames pay for it, and the time is reserved in advance
    /// only if it is at most a third of the frame budget.
    double flatBudgetMs = 0.0;

    /// Memory limit, MB per frame, for reusing intermediate work; 0 — store
    /// nothing. Does not affect the RESULT: whatever does not fit is recomputed.
    double readerCacheMb = 64.0;

    // ── Frame stream ───────────────────────────────────────────────────────

    /// How many consecutive frames must agree on one symbol size for it to be
    /// tried FIRST from then on; 0 — no hint.
    ///
    /// The hint does not replace auto-detection; it is added before it as the
    /// first attempt, so reading can only improve. Only a frame on which the
    /// hint does not work pays: it gets one extra cheap pass. Five — so that
    /// one random run does not lock in a wrong size.
    ///
    /// For a line with ONE symbol size — turn it on. On a line where the size
    /// changes from batch to batch, under a budget (budgetMs) the first frame of
    /// each batch is lost: it spends the whole budget with the old hint, the
    /// pass without the hint is never reached, and such a miss drops the hint
    /// at once (before 1.2.7 — mcHintRun frames). If even that frame is too
    /// costly, turn it off (0) or call Scanner::resetStream() when the batch
    /// changes.
    int mcHintRun = 5;

    // ── Fine tuning ────────────────────────────────────────────────────────

    /// Maximum error rate in the fixed (finder and timing) modules for a result
    /// to be considered at all. The content of the L-shaped finder and the
    /// timing pattern is known in advance, so its error rate directly checks
    /// that the grid landed on a real symbol and not on text or a conveyor
    /// rail. Without this check false positives were observed.
    double maxPatternError = 0.25;

    /// Repeat the L-pattern search at a finer scale; 0 — do not repeat.
    ///
    /// Not a new default but a SECOND hypothesis: it runs only on a frame that
    /// was decoded neither by the first pass nor by the texture detector. As a
    /// global setting the finer scale loses some reads and is slower; as a
    /// fallback it costs almost nothing, because the vast majority of frames
    /// never reach it, and it recovers some hard images.
    double lpatRetryScale = 0.8;

    /// Take module brightness directly from the source, bypassing the
    /// rectification canvas.
    bool directSampling = false;

    /// Candidate sources. Turning one off is meant for comparing detectors on
    /// the same image set.
    bool useLPatternFinder = true;
    bool useTextureFinder  = true;

    /// Collect a breakdown of the successful or failed read
    /// (ScanResult::details).
    ///
    /// Off by default: the breakdown keeps the winning hypothesis's reader and
    /// the frame crop in memory, about two megabytes per result. In a frame
    /// stream that is extra memory pressure for data nobody asked for.
    bool collectDetails = false;

    // ── Symbol-finding network ─────────────────────────────────────────────

    /// The symbol-finding network: Auto — by task (default), On — always,
    /// Off — never.
    ///
    /// A small network (compiled into the library) finds where the symbols
    /// are in tens of milliseconds; each place is read from its crop, and the
    /// whole frame is searched as without the network only if the network
    /// found nothing, the crops read nothing, or one code is wanted and the
    /// crops did not give it.
    ///
    /// Auto turns the network on when more than one code is wanted
    /// (maxCodes != 1): there the full pass runs into the candidate limit and
    /// walks all candidates to the end, while reading each symbol from its
    /// crop does not. Measured on crops of real photos with 16 DataMatrix
    /// symbols per frame: all codes read on 32 % of frames instead of 0 %,
    /// 79 % of codes instead of 23 %. In single-code mode Auto keeps the
    /// network off: on a conveyor frame read in tens of milliseconds it would
    /// add 30–80 ms. Use On if you want it there too.
    enum class NetMode { Auto, On, Off };
    NetMode netMode = NetMode::Auto;
    /// Empty frame — no full search (when the network ran): if the network map
    /// shows nothing like a code, or the frame is flat (dark, covered lens,
    /// plain background), scan() returns NotFound at once. Trades a rare hard
    /// frame for time. false — the full pipeline on every frame, as before.
    bool emptyFrameCut = true;

    // ── Threads ────────────────────────────────────────────────────────────

    /// How many threads one scan() call may use, including the caller;
    /// 0 — all cores available to the process (default), 1 — only the caller.
    ///
    /// The library has one thread pool per process, sized to the available
    /// cores: the process's CPU affinity (taskset, Windows affinity mask) and
    /// the cgroup CPU quota (container) are taken into account. This limit
    /// caps how much of the pool THIS scanner uses: the deep candidate search,
    /// row splitting, the network and its crops. Without a budget the result
    /// does not depend on it, only the time.
    ///
    /// The cores share a frame, not a stream of frames: for a single frame
    /// under a budget (camera, conveyor) — 0. For batch processing without a
    /// budget, several scanners with one or two threads each on separate
    /// frames are faster than one scanner on all cores. Measured 28.11.2026,
    /// Xeon with 14 cores / 28 threads, frames per second with N scanners of
    /// 28/N threads (N = 1 -> 28): conveyor 720x540, one code, 145 -> 1820;
    /// sheet of 40 codes, all codes, 3.4 -> 58; camera shot with 20 DataMatrix,
    /// all codes, 3.0 -> 29. The same answers.
    int threads = 0;
};

/// Whether the symbol-finding network is on with these settings
/// (Settings::netMode).
inline bool netEnabled(const Settings& s) {
    if (s.netMode != Settings::NetMode::Auto) return s.netMode == Settings::NetMode::On;
    return s.maxCodes != 1;
}

} // namespace dmr
