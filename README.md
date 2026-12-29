# Google Drive plugin for mpvx

Plays videos from Google Drive in the [mpvx](https://github.com/quiet-visage/mpvx) video player, shows Drive folders in its library, and saves online videos to Drive.

> It needs a version of mpvx that has plugins (**Settings → Plugins**).

It uses your own Google Cloud OAuth client, so your videos only travel between your computer and Google. The steps to create one are on the plugin's page: **Settings → Plugins → Google Drive**.

If you used Google Drive when it was still a part of mpvx, the plugin takes over your accounts, settings and unfinished transfers when it starts for the first time.

## What it can do

- Any number of Google accounts, with My Drive, shared drives and shared folders in mpvx's library
- Plays videos without downloading them first, with subtitles from the same folder
- Saves online videos to Drive with `yt-dlp`, and goes on with unfinished ones later
- Opens links to `drive.google.com`

## What runs where

| Part | Where |
| :--- | :--- |
| Google's API, accounts, lists of files, saving with yt-dlp | here, in a process of its own |
| Fetching the bytes of a video, the library, passwords, dialogs | mpvx |

The plugin tells mpvx an address and a key for each video. mpvx plays from there, so playback goes on even if the plugin stops. mpvx's `docs/plugin-system-spec.md` (§8 to §10) describes how they talk.

## Building

Needs GCC 16 or newer, CMake 3.25, and the development files of libcurl 8. The preset `dev` expects mpvx's source beside this folder, in `../mpvx`:

```sh
cmake --preset dev
cmake --build --preset dev -j2
ctest --preset dev
mpvx --plugin-dev build/dev/package     # try it; ./try.sh does that in a profile of its own
./package.sh                            # the archive of a release, in dist/
```

`package.sh` links the C++ library into the program, so it also needs the static one (Fedora: `libstdc++-static`).

A tag such as `v1.0.0` makes GitHub build, check and publish a release (`.github/workflows/release.yml`). The package is for x86_64 and needs glibc 2.38 or newer and libcurl, such as in Ubuntu 24.04 or Debian 13.

Some tests need the real mpvx. They are built inside mpvx's build:

```sh
cd ../mpvx
cmake --preset dev-debug -DMPVX_PLUGIN_SOURCE=../mpvx-plugin-gdrive
cmake --build --preset dev-debug -j2 --target mpvx_gdrive_host_tests
ctest --test-dir build/dev-debug -R "Drive plugin in mpvx"
```

## The code

- `src/cloud/`: Google and yt-dlp. Knows nothing of mpvx's plugin protocol.
- `src/gdrive/`: the plugin. `plugin.cpp` answers mpvx's messages; `account_service`, `library`, `streams` and `saving` do the work; `page.cpp` describes the settings page.
- `src/main.cpp`: the program. mpvx can also call `mpvx::gdrive::run()` itself, so nothing in the library may change the whole process (signals, the working folder, `exit()`).
- The messages and the HTTP client come from mpvx's plugin SDK. `cmake/Standalone.cmake` names the commit of mpvx that it is taken from.

## Files

In the plugin's state folder: `cloud-accounts.json` (accounts and OAuth clients, without passwords) and `transfers.json`. In its cache folder: a list of folder names for each account, and videos that are being prepared for the upload. Passwords are in the keyring, which only mpvx can open.

## License

GPL-3.0-or-later, see [LICENSE](LICENSE).
