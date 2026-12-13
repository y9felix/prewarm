# prewarm

Minimal Linux page-cache prewarmer written in C99.

`prewarm` walks the given files and directories, calls `posix_fadvise(..., POSIX_FADV_WILLNEED)`, and reads up to a configurable MiB cap into the kernel page cache to reduce cold-start latency after login.

## Requirements

- Linux (`posix_fadvise`)
- C99 compiler (`cc`)
- GNU Make

## Installation

```sh
make
sudo make install
```

## Usage

```sh
prewarm [-m max_mib] path ...
```

- `-m max_mib`: maximum total bytes to read across all paths, in MiB (default: `1024`).

Example systemd user unit (`~/.config/systemd/user/prewarm.service`):

```ini
[Unit]
Description=Prewarm GUI binaries and caches into page cache
After=default.target

[Service]
Type=oneshot
Nice=19
IOSchedulingClass=idle
ExecStart=/usr/local/bin/prewarm -m 1024 /usr/bin/alacritty /usr/share/icons/hicolor

[Install]
WantedBy=default.target
```

Non-regular files, including symlinks, are skipped (`lstat`).

## License

MIT License.
