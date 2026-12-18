# DarkExcel

DarkExcel gives Microsoft Excel worksheets a dark background on Windows 11. It adjusts the pixels you see while you work and leaves the workbook, cell formatting and formulas alone. It was built and tested with the black Office theme in Excel LTSC 2024.

[Download the Windows x64 installer](https://github.com/lippenyit/DarkExcel/releases/download/v0.1.0/DarkExcel-Setup-x64.msi) · [Portable ZIP](https://github.com/lippenyit/DarkExcel/releases/download/v0.1.0/DarkExcel-win-x64.zip) · [Release notes and checksums](https://github.com/lippenyit/DarkExcel/releases/tag/v0.1.0)

![An Excel worksheet with a dark background, colored status cells and an active selection](docs/sample.png)

## Get started

1. Download the MSI, select **Install**, then open **DarkExcel** from the Start menu. The installer uses your Windows account and does not request administrator privileges. For the portable edition, extract the ZIP and open **DarkExcel.exe**.
2. Open a workbook. DarkExcel automatically detects Excel windows and applies the selected profile to visible worksheets.
3. Choose **Default**, **Evening** or **Vivid**. Adjust the sliders while looking at the worksheet. DarkExcel saves changes to each profile separately.
4. Close the panel to keep DarkExcel running in the system tray. Select the green grid icon to reopen it. Choose **Quit DarkExcel** to stop the app and restore the original view.

This is an unsigned preview for Windows 11 x64. Windows may show an unknown publisher warning. The release includes SHA-256 checksums for both downloads.

## Code signing policy

The [code signing policy](docs/code-signing.md) identifies the maintainer, reviewer and signing approver. DarkExcel is seeking SignPath Foundation approval. The existing v0.1.0 downloads are unsigned. The following credit applies only to future releases signed through the program.

> Free code signing provided by [SignPath.io](https://about.signpath.io/), certificate by [SignPath Foundation](https://signpath.org/).

[Privacy policy](docs/privacy.md) · [MIT license](LICENSE) · [Windows build history](https://github.com/lippenyit/DarkExcel/actions/workflows/windows.yml)

## Controls

| Action | Shortcut or setting |
| --- | --- |
| Toggle dark mode across Excel windows | **Ctrl + Alt + D** |
| Show the original colors for five seconds | **Ctrl + Alt + O** |
| Adjust background, text, contrast and saturation | Drag the sliders, or use Tab and the arrow keys |
| Restore the selected profile's defaults | **Reset profile** |
| Start in the tray when you sign in | **Start with Windows**, off by default |

![DarkExcel control panel](docs/panel.png)

## How it works

The app captures an Excel window using Windows Graphics Capture. A Direct3D 11 shader maps worksheet colors using a 3D lookup table generated in OKLab. A separate, click-through window displays the result over the worksheet. The ribbon, formula bar and status bar remain outside that area.

The app does not open files, call Excel automation, install an Excel add-in or write to workbooks. It processes frames locally, without saving screenshots or sending data over the network. Windows may show a capture indicator. Screen recordings and screen sharing may include the overlay.

## Known limitations

- The display filter applies to charts, images and cell fills as well as text. It cannot reliably distinguish a large black fill from black text. Use the original view to check exact colors.
- Header detection is tuned for the black Office theme and standard worksheet layout. Hidden tabs, split panes, right-to-left layouts, unusual zoom levels or different themes can affect alignment.
- The original view may briefly appear during resizing or activation. If the overlay looks wrong, toggle it off or quit DarkExcel.
- Mixed-DPI monitors, HDR, sleep and hibernation, long sessions and sustained 4K performance need more testing. Printing and PDF export have not been independently verified.

See [technical notes and measurements](docs/measurements.md) for the test conditions and results.

## Remove DarkExcel

Quit the app. For the installed edition, choose **Settings → Apps → Installed apps → DarkExcel → Uninstall**. For the portable edition, turn off **Start with Windows** before quitting and delete the extracted folder. Profiles are kept separately in `%LOCALAPPDATA%\DarkExcel\profiles.ini`. Delete that file to clear your settings.

## Build from source

Use Visual Studio 2022 Build Tools with x64 C++ support and Windows SDK 10.0.26100.0. Run the following in PowerShell 7 from the repository root. If Visual Studio is installed in a different location, use an x64 Developer Command Prompt for the first command.

```powershell
.\build.cmd
.\package.ps1
```

Run `.\signing\verify.ps1 -Folder release` after packaging to check the unsigned files. See the [release signing instructions](signing/README.md) for the separate approval process.

The first command builds `dist\DarkExcel.exe` with embedded shaders and a static C++ runtime. The packaging script uses the .NET SDK to install WiX 5.0.2 into the local build folder when needed. It writes the MSI, portable ZIP and checksums to `release\`.

[Run the targeted checks](docs/measurements.md#reproducing-the-checks)

DarkExcel is an independent project. It is not affiliated with Microsoft.
