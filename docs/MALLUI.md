# MallUI for M7

## Design brief

A dark, quiet workstation with a folded ribbon mark. Use a midnight
canvas, a charcoal rail, cool blue highlights and a single mint action
colour. Reserve amber and red for conditions demanding attention.
Every state also has a label, shape or symbol. Keep high contrast
when disabled controls appear next to active ones.

| Element | Rule |
|---|---|
| Layout | 8 px spacing grid, 16 px card insets, 24 px page gutter. Start with the verified 1280 by 720 canvas. |
| Surfaces | Use a hairline edge on grouped controls, a gentle vertical wash on data cards and a shadow behind floating panels. Avoid per-frame full-screen filters. |
| Type | Use proportional sans for text, medium weight for controls, bold for headings and a separate treatment for measurements. Use the same advances for layout, clipping, caret placement and hit testing. |
| Icons | Draw compact line icons on one grid. Use a label in the expanded rail and a text hint in compact mode. |
| Focus | The pointer and keyboard use the same control bounds. Show focus separately from selection. Keep the original target while pressed and cancel when released elsewhere. |
| Motion | Drive short transitions with the guest clock. Paint settled states directly with reduced motion. Never gate a command, fault or network poll on animation. |
| Density | Keep frequently read values above detail. Give each chart units and its source interval. Indicate gaps, stale readings and a missing scope explicitly. |
| Dialogs | Describe the actual simulated target, value and action. Keep confirmation separate from selection. Suppress underlying hit targets while a dialog is open. |

## Screens and verification

1. Preserve serial diagnostics and panic visibility during the staged splash.
2. Place the login controls on an elevated surface with generous space
   around the form. Distinguish an unconfigured station, an unavailable
   server and a verified TLS channel. Check masking and clearing with
   the keyboard, absolute input and relative PS/2.
3. Use the same application frame for every authorized role. Put identity,
   network health, alerts and logout within reach from each module.
   Check all five role menus against the [permission matrix](SECURITY.md#effective-m6-role-matrix).
4. Keep the 2D plan and share Core identifiers across map modes. Use
   the same selection details and authenticated management paths.
   Picking a marker must never issue a device command.
5. Verify actual QEMU captures, including clipping at the smallest
   supported resolution. Compare repeated page switches with the
   [entry measurements](TEST_REPORT.md#m7-entry-at-972703a).

## Implementation constraints at entry

The M6 backbuffer consumes 3,686,400 bytes. The video process can grow
by 16 MiB, but ELF segments must fit between 4 and 8 MiB. Allocate large
render surfaces separately from static image data. Keep generated assets
deterministic and licensed in the offline build. Normal execution must
need only guest assets. The configured boot mode is fixed. GTK scaling
does not change the guest resolution.

This is a design target. See [the handoff](NEXT_STEPS.md) for verified features.

## Guest typography

The six ASCII faces in assets/atlas are Ubuntu Sans derivative MallUI.
See [the included licence](../assets/font-license). The offline generator
checks the Ubuntu Sans variable font hash before calling Cairo. It
produces 95 masks per face. Each has a one-byte advance and a square
8-bit coverage mask. MallUI reads the atlas once at startup, validates
all advances, alpha blends masks into the backbuffer and reuses the
same metrics for editing. No font engine or font files are needed on
the host for running or building from the committed atlas.

| Face | Pixels | Weight | Cell |
|---|---:|---:|---:|
| SMALL | 15 | 450 | 20 |
| BODY | 17 | 400 | 24 |
| BOLD | 17 | 650 | 24 |
| TITLE | 30 | 700 | 40 |
| MEDIUM | 16 | 550 | 24 |
| METRIC | 25 | 600 | 32 |

Use label for premeasured text, caption for one constrained line with
ellipsis and paragraph for a bounded word-wrapped area. Unsupported
bytes use a question mark. Mask storage is 452,010 bytes, down from
608,380 with four fixed 40 px faces. The kernel retains an independent
emergency font usable before filesystem initialization.

## Icons, surfaces and timing

The 40 symbols in user/icons.h use original polylines. Rasterization
samples four times each axis and caches a 20 by 20 coverage mask per
symbol. The drawing probe verifies coverage and adjacent pixels for
every icon. Rounded surfaces cache quarter-circle coverage, interpolate
scanline colours and blend against the canvas. Restore the parent before
painting the same translucent edge twice. Repeated editing must yield
identical pixels for identical form state.

The ease function takes a start tick, sample tick and duration. It
returns cubic ease-out progress from 0 to 256. Reduced motion resolves
immediately. At 500 Hz, FAST_TICKS and SLIDE_TICKS take 110 and 200 ms.

## Larger framebuffers

The default guest resolution is 1280 × 720. The sign-in form lays out
against the physical framebuffer. Core's extended console and MallShell
expand their 1280 × 720 workspace in place with nearest-neighbour
sampling. A reverse traversal protects source pixels. Input uses the
inverse transform and the cursor stays in physical coordinates. The
aspect fit preserves control sizes relative to the screen, with some
loss of sharpness at fractional scale. It does not add working area.

## Workstation interaction

The upper bar shows the authenticated role, node, UTC sample and
connection state. Open the bell for cases or recent activity and the
gear for station preferences. Use Tab or arrows, Enter or Space and
Escape. Save explicitly to apply the six local bits across logins.
These bits control sidebar width, reduced motion, geometry detail,
initial map mode, initial projection and quiet badge. None changes
permissions, event scope or alarms. Quiet mode keeps the amber indicator
and suppresses its size pulse.

The shell checks elapsed time without sleeping inside a transition.
Hover blends, rail width, page indicator, drawer slide, confirmation
edge and dismissal, chart reveal and the new-incident badge settle
independently. Labels and commands reflect the current model throughout.
The loading stripe repeats while waiting for a plan. Reducing motion
displays the final states immediately. An explicitly requested orbit
still runs and can be stopped. The screen uses cycling selectors for
filters and paged tables for long results.
