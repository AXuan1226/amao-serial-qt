# Changelog

All notable changes to this project are documented in this file.

## [1.0.0] - 2026-12-16

### Added

- Qt 6 Widgets reimplementation of 阿猫串口调试助手 V2.0 with the original
  959×585 main-window layout, control coordinates, fonts, colors and anchor
  behavior.
- Serial port configuration (COM1–COM20, baud rate, data bits, parity, stop
  bits), open/close status indicator.
- Three send areas with hex/text send, timed send, file send, and real-time
  file re-read for send area 3.
- Checksum support: Sum, CRC8 (Poly 0x07), CRC16/MODBUS, CRC32 (IEEE), with
  low-byte / low-high / high-low byte order options.
- Auto-increment send (start byte, step, 1–4 byte little-endian cycle) and
  automatic checksum recalculation.
- Receive display options, frame filtering, keyword highlighting, search
  with 7-color cycling, save to file, and frame/byte counters.
- Auxiliary clock, advanced receive delay settings, notes, help and about
  dialogs recreated at the original sizes and positions.
- Single-file Windows executable launcher with embedded Qt runtime.
- Optional Authenticode signing support in the packaging script; the launcher
  tolerates trailing signature data when locating the embedded payload.
- Protocol unit tests (CRC vectors, checksum byte order, hex parsing,
  auto-increment, GBK codec).
- Original project attribution in the title, interface and About/Notes
  dialogs.

### Changed

- 1.5 stop bits now map to Qt's OneAndHalfStop instead of being treated as
  2 stop bits.
- Hex input parser accepts continuous input, `0x` prefix and comma-separated
  values with clearer error messages.
- Timed send stops on invalid hex data instead of repeatedly showing dialogs.
- Default save path falls back to the user's Documents directory instead of
  `C:\Program Files`.
- First run imports the original application's registry settings when
  available.
- Replaced original extracted icon and clock background with project-drawn
  assets; layout and clock window geometry remain unchanged.

### Removed

- Promotional website links, bottom advertising links and startup network
  update requests.
- "源代码 / 代码获取 / Share" button and dialog.
- Promotional/course/website content from the notes dialog.

### Fixed

- Various UI polish items (path display, focus highlight, hex receive button
  text wrapping, clock time formatting).
