# macOS support software

The native macOS setup builds the W11 host support libraries used by the Rlink
backend. It does not build FPGA bitfiles or provide the Linux TAP network
backend.

## Requirements

- macOS with Xcode Command Line Tools (`clang`, `make`, and the SDK)
- [Homebrew](https://brew.sh/)
- Homebrew Tcl 8.6 and libusb

Install the Homebrew dependencies with:

```sh
brew install tcl-tk@8 libusb
```

## Build

From the repository root, run:

```sh
./tools/macos-build.sh
```

The script discovers Tcl through Homebrew, builds the support libraries, and
creates the Tcl package indexes. To get a shell with the W11 environment set
up for commands such as `rlink`, run:

```sh
./tools/macos-build.sh bash
```

The shell inherits `RETROBASE`, the tools paths, and the Tcl configuration.
Run `exit` to return to the original shell. Build products are written under
`tools/lib/` and are ignored by Git.

The current macOS backend uses native `kqueue` timers and a pipe-backed wakeup
event. Rlink serial access and USB support depend on the attached device and
its driver. Linux TAP networking remains available only on Linux.
