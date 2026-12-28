# TL17. Software EGL window reference

Run `bash experiments/run002/research/tl17-window/check.sh` from the repository root.
Use Linux, G++17, EGL, OpenGL, Xlib, Xvfb and xauth. No physical display
or GPU is needed. The script starts a test X server without TCP and sets
Mesa to llvmpipe for the reference. The option `--compile-window-only`
runs the pbuffer control and links the window test without starting X.

Both binaries derive from the same BufferLab EGL reference. The second
one presents to an X window. The producer uses the same pbuffer, the same
vertex inputs and the same fence as the original test. The reader blits
the PBO texture into an independent 96 by 64 drawable. Its client-side
readback must agree with the source image, margins and orientation. Only
after a successful swap does the test use XGetImage to compare all 6144
RGB pixels in the server window, with the opposite row origin.

An X window can pass with software Mesa only. Neither this test nor a
successful physical BCS0 result proves a native Iris or RCS path. The
workflow runs only after a push in this directory of the feature branch.
It does not build, boot, replace, install or publish any system image.

## Full-window composite and transfer accounting

The extended workflow also processes seven software-decoded clips on a
1200×1920 Xvfb screen. Check the gl.csv from this run with Python 3.

```bash
python3 -B experiments/run002/research/tl17-window/audit-frames.py gl.csv --controls
```

The two rotations of one frame share one set of uploads and downloads.
The checker validates PTS, profile order, orientations and transfer counts.
Ten negative controls exercise the CSV reader. For a local reference,
use experiments/run002/evidence/TL17-K/egl-samples.csv in place of gl.csv.
The CSV alone cannot prove X11 display, native GPU work or video playback.
Check the recorded renderer and the actual window readback in the same run.
