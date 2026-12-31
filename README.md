[![github.com](https://shields.kaki87.net/badge/github.com-main-blue?style=flat&logo=github)](https://github.com/VibedByKaKi/breeze-lim) [![stars](https://shields.kaki87.net/github/stars/VibedByKaKi/breeze-lim)](https://github.com/VibedByKaKi/breeze-lim)

[![git.kaki87.net](https://shields.kaki87.net/badge/git.kaki87.net-mirror-green?style=flat&logo=forgejo)](https://git.kaki87.net/VibedByKaKi/breeze-lim) [![stars](https://shields.kaki87.net/gitea/stars/VibedByKaKi/breeze-lim?gitea_url=https%3A%2F%2Fgit.kaki87.net&logo=forgejo)](https://git.kaki87.net/VibedByKaKi/breeze-lim)

# VibedByKaKi/breeze-lim

KDE Plasma 6's Breeze window decoration with a locally integrated menu: each window's menu is shown in its own title bar.

[![Get it on GitHub](https://raw.githubusercontent.com/Kunzisoft/Github-badge/main/get-it-on-github.png)](https://github.com/VibedByKaKi/breeze-lim/releases)

| ![](./screenshot_1.webp) | ![](./screenshot_2.webp)
| --- | ---

## What this app does

- **Puts the application menu in the title bar.** Menus open on click, and the other titles then open on hover or with the arrow keys.
- **Keeps Breeze as it is.** It is built from Breeze's own sources and follows your existing Breeze settings.
- **Handles narrow windows.** Titles that do not fit are grouped under a `»` button.
- **Installs from a `.deb`.** Built from each change to `main` and published as a rolling prerelease.

## Installation

Requires KDE neon (Ubuntu 24.04 base) with Plasma 6.8.4. Window decorations use an unstable API, so a Plasma update may require a new build.

1. Download the `.deb` from the [latest prerelease](https://github.com/VibedByKaKi/breeze-lim/releases/tag/latest).
2. In the download folder, install it:
   ```sh
   sudo apt install ./breeze-lim_*_amd64.deb
   ```
3. Log out and back in.
4. In System Settings, under Colors & Themes, Window Decorations, choose "Breeze LIM" and apply.

### Panel widget (optional)

The package also includes "Global Menu (maximized windows)", a variant of Plasma's Global Menu that only shows the menu for windows that are maximized or have no title bar. To use it, enter the panel's edit mode, remove "Global Menu" and add this widget instead.

### Updating

Repeat steps 1 to 3.

### Uninstalling

Choose another window decoration, replace the panel widget if you added it, then run:

```sh
sudo apt remove breeze-lim
```
