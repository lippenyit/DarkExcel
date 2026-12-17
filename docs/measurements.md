# Technical notes and measurements

The initial tests used Windows 11, Excel LTSC 2024 version 16.0.17932.20114, the black Office theme, 96 DPI and a disposable workbook in a separate Excel process.

## Window tracking and rendering

DarkExcel checks the process name and looks for the Win32 hierarchy `XLMAIN → XLDESK → EXCEL7`. It matches the [Windows Graphics Capture](https://learn.microsoft.com/en-us/windows/uwp/audio-video-camera/screen-capture) frame size against the visible DWM bounds, full window and client rectangle. The `XLCTL` and `NUIScrollbar` controls help locate the sheet tabs and scrollbars. An initial 1050 × 510 pixel EXCEL7 window yielded a 1029 × 483 pixel overlay. A compute shader estimates the worksheet header boundaries and keeps the original header colors.

The [layered window](https://learn.microsoft.com/en-us/windows/win32/winmsg/window-features#layered-windows) uses `WS_EX_TRANSPARENT` and `WS_EX_NOACTIVATE`. It sits just above its Excel window in the stacking order. The control panel runs on a separate thread. Capture errors remove the overlay and trigger a retry. The panel watchdog exits DarkExcel if the render thread stops responding for more than six seconds.

This design keeps workbook editing in Excel and avoids continuously reading the screen back to the CPU. Each window uses GPU frame buffers. Capture and composition add latency. Direct3D 11 supports the two shader passes and the capture surfaces directly. Direct3D 12 was not benchmarked.

## Color mapping

The app generates a 65 × 65 × 65 lookup table. It transforms OKLab lightness with a nonlinear curve, scales both chromatic axes together and applies local adjustments around the target palette. The pixel shader interpolates within the table and keeps source pixels at their original positions. A separate rule reduces colored ClearType fringes between neutral pixels. The foreground and background controls use brightness estimates.

| Source RGB | Measured RGB with the Default profile |
| --- | --- |
| #FFFFFF | #202124 |
| #000000 | #DADCE0 |
| #D4D4D4 | #3A3B3E |
| #FFFF00 | #665500 |
| #C6EFCE | #204B32 |
| #FFC7CE | #592D33 |
| #0000FF | #82AAFF |

The sampled row header stayed at #0A0A0A. Samples from the formula bar, column header, sheet tab strip and status bar also stayed unchanged when the filter was enabled.

## Scrolling benchmark

The test repeatedly changed Excel's ScrollRow property. An early run with a 2 ms pause between requests averaged 53.04 frames per second. The next run requested a minimum capture interval of 4 ms and removed the pause between scroll requests. Because the workloads differ, the change in performance cannot be attributed to either change alone.

| Measurement | Result |
| --- | --- |
| Overlay size | 1256 × 583 pixels |
| Scroll requests | 1,299 in about 3.2 seconds |
| Frames submitted | 191 |
| Average submission rate | 59.61 frames per second |
| Frame notification to just after Present, median | 0.499 ms |
| Frame notification to just after Present, 95th percentile | 2.443 ms |

Timing starts at the latest FrameArrived notification and includes the overlay placement check. It excludes the time between input and Excel producing a frame, and the time until the display shows the result. This short run does not establish sustained 60 FPS at full screen or 4K. The idle sample was too short to report a reliable CPU percentage.

## Functional checks

- The disposable workbook's Saved flag stayed true when the overlay was enabled. WindowFromPoint returned EXCEL7 through the overlay. A test message entered 7 into H5. Enter selected H6, Undo cleared H5 and Redo restored 7.
- Colors stayed aligned after moving, resizing, maximizing and restoring the window. A second workbook window received its own frames. The overlay temporarily hides when captured and current bounds disagree during resizing.
- Direct WM_HOTKEY messages exercised the handlers. The original view lasted five seconds, then dark mode resumed. Physical shortcut registration conflicts were not exhaustively tested.
- On a static worksheet, adjusting background brightness changed the sample from #202124 to #36373A. Forcibly terminating the test app restored the white background.
- A per-user MSI installation test checked the executable hash, Start menu target and default startup state. Uninstall removed the program folder, shortcut and installation record.

## Reproducing the checks

Use an interactive Windows desktop with Excel installed. Quit DarkExcel first. The pixel checks assume the test layout and DPI described above. Keep the fixture unobstructed. Close other Excel instances before the preview check. Use a clean account without an existing DarkExcel installation for the installer check.

```powershell
pwsh -NoProfile -File tests\Probe.ps1
pwsh -NoProfile -File tests\Excel.ps1 -Mode Run -Seconds 13
pwsh -NoProfile -File tests\Excel.ps1 -Mode Preview
pwsh -NoProfile -File tests\Panel.ps1
pwsh -NoProfile -File tests\Installer.ps1
```

Probe lists visible Excel window classes and coordinates. Only the test scripts automate Excel. They create a disposable test workbook and close it without saving. Preview saves a crop of the test sheet to `build/sample.png` and terminates its own DarkExcel process to check recovery. Panel saves the settings window to `build/panel.png`. Benchmark timings are in `build/bench.log`. Installer performs a temporary installation and removes it. Build outputs and logs stay out of version control.
