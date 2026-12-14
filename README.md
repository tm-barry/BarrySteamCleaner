<p align="center">
        <img alt="logo" src="assets/icons/barrysteamcleaner.svg" width="256" height="256">
</p>

<h1 align="center">BarrySteamCleaner</h1>

<p align="center">
        BarrySteamCleaner is a lightweight app that helps you manage and clean up Steam's shadercache and compatdata directories to reclaim disk space.
</p>

## Screenshots

<p align="center">
	<img alt="logo" src="assets/images/barrysteamcleaner-main.png">
</p>

## Build

BarrySteamCleaner is written in Rust with the [Slint](https://slint.dev) UI toolkit.

```bash
cargo run --release
```

On Arch/CachyOS, install the toolchain with `sudo pacman -S rustup && rustup default stable`.

## Build AppImage

Builds inside an Ubuntu 22.04 Docker container so the AppImage runs on older distros:

```bash
./package_appimage.sh
```

## License

BarrySteamCleaner is licensed under the MIT license.

[Jump to license](LICENSE)

If you distribute the AppImage, the included LICENSE file contains the full licenses for BarrySteamCleaner and all third-party components.
