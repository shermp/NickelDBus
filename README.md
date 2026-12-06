# NickelDBus :: Monitor and control aspects of Kobo's Nickel application

A library to provide monitoring and control of the Nickel application over D-Bus on **Kobo OS 6.0 (Qt 6.5.2)**.

Built with help from code from NickelMenu.

## Installing

Grab the latest release from the releases page, and copy `Kobo.tgz` to the `.kobo` directory on your Kobo. Eject/disconnect your Kobo, and it should automatically reboot.

No configuration is required. On first boot, NickelDBus automatically provisions `/etc/dbus-1/system.d/com-github-shermp-nickeldbus.conf`, reloads `dbus-daemon` via `org.freedesktop.DBus.ReloadConfig`, installs `/usr/bin/qndb`, and creates `/mnt/onboard/.adds/nickeldbus`.

Note: to check what version of NickelDBus you have installed, open the file `.adds/nickeldbus` in a text editor. Applications should use the provided `ndbVersion` method instead to get the current version.

## Uninstalling

To uninstall NickelDBus, create a file called `nickeldbus_uninstall` in the `.adds` directory (matching NickelMenu's `uninstall` flag model), and reboot your Kobo.

## Quickstart

NickelDBus is designed to give application developers a way of interacting with Kobo's nickel from a script or program. It can perform many of the same actions that NickelMenu can, and also provides a limited number of signals that can be monitored. For example, if you need to know when the content import process has completed, you can listen/wait for the `pfmDoneProcessing` signal.

NickelDBus exports the following interface:
```com.github.shermp.nickeldbus```
And can be found at the following path:
```/nickeldbus```

You can use the included `qndb` command line tool to get started with.

Documentation can be found [here](https://shermp.github.io/NickelDBus/)

## Compiling

NickelDBus targets Kobo OS 6.0 (Qt 6.5.2, C++17) using [`ghcr.io/nicoverbruggen/kobuild:nickel-qt6`](https://github.com/nicoverbruggen/kobuild).

To build the plugin (`libndb.so`), CLI (`src/cli/qndb`), and `Kobo.tgz` package:

```sh
make clean all strip kobo VERSION=0.3.0
```

D-Bus adapter and proxy sources are generated automatically into `src/interface/qt6/` using Qt 6's `qdbusxml2cpp`.
