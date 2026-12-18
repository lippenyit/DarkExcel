# Privacy policy

DarkExcel processes Excel window frames locally on your PC. Windows Graphics Capture supplies the full Excel window to the app. A shader maps the worksheet colors on the GPU. The app keeps a recent frame in memory while the overlay is active so that changes to the sliders appear immediately. Normal operation does not save images, read workbook files or record cell contents.

DarkExcel has no account, analytics, advertising, update service or network transfer feature. It does not send workbook data, screen content or usage information to the maintainer, GitHub, SignPath or other services. Screen sharing and recording software may capture the visible overlay.

## Changes on your PC

- Profiles are stored in `%LOCALAPPDATA%\DarkExcel\profiles.ini`. They contain the selected profile and color settings. Delete this file after quitting to reset all profiles.
- The MSI installs under `%LOCALAPPDATA%\Programs\DarkExcel`, registers the installation for your Windows account and creates a Start menu shortcut.
- **Start with Windows** is optional and off by default. It creates a shortcut in the current user's Startup folder. Turning it off removes the shortcut and any legacy DarkExcel startup entry.
- The app registers two global keyboard shortcuts while running. They trigger display changes. The app does not log keystrokes.

See [removal instructions](../README.md#remove-darkexcel). The developer benchmark mode records local timings, window handles and geometry. Developer tests can create screenshots of a disposable test sheet or the settings panel. They are separate from regular app use.

## External services

Downloading the project or opening a public issue uses [GitHub's privacy policy](https://docs.github.com/en/site-policy/privacy-policies/github-general-privacy-statement). Public reports are visible to others. Avoid posting workbooks or personal information. SignPath is part of the proposed release process and does not run inside DarkExcel. Its [privacy policy](https://signpath.io/privacy-policy) applies to its services.
