# Changelog

All notable changes to this project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

## [0.26.0] - 2027-01-01

### Added

- `core::strong_type` wraps a value in a distinct type, so values with different meanings can't be mixed up.
- `rendering::texture_id` is a strong type naming a texture uploaded to the GPU.

### Changed

- **Breaking:** `gpu_texture`, `image_render_queue` and `scene::texture_id` use `rendering::texture_id` instead of `ImTextureID` or a plain integer.

### Deprecated

- `rendering/colors.hpp` and `rendering/color-conversions.hpp` moved to `rendering/types/`; the old paths still work, with a warning.

## [0.25.0] - 2026-12-31

### Added

- `platform::images::decode_image_from_file()` works on macOS, through the same stb_image decoder as Linux.
- `testing::scoped_working_directory` changes the working directory for a scope and restores it afterwards.
- `platform::atomic_write_options` sets the write mode, temporary path and flush to disk of `write_file_atomically()`.

### Fixed

- `platform::write_file_atomically()` now writes the exact bytes it is given and flushes them to disk before the rename by default.

## [0.24.0] - 2026-10-27

### Added

- `input_view::mouse()` reads the mouse: button levels and counted edges, the pointer position and whether it is over the window, and the wheel.
- The Win32 and Linux windows feed the mouse, keeping it captured while a button is held so a drag that leaves the window still ends.

### Changed

- `input::binding` can also hold a `mouse_button`, so actions bind to mouse buttons and save them as `"mouse:<name>"`.
