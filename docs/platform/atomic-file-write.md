# Atomic file writes

Writing straight over a save game means that a crash or a full disk half-way through destroys the
old save along with the new one. `platform::write_file_atomically()` writes to a temporary file
first and renames it over the target only once it is complete, so the target always holds either
the previous contents or the new ones, whole.

```cpp
#include "platform/atomic-file-write.hpp"

using namespace tca::engine;

const bool wasSaved{platform::write_file_atomically(savePath, [&](std::ostream& outputStream) {
    outputStream << serializedGame;

    return true; // false gives up and keeps the previous file
})};
```

```
write <target>.tmp  ->  flush it to disk  ->  rename it over <target>
        any step fails: the temporary is removed, <target> is untouched
```

The `settings` module already saves this way: see [User settings](../settings/user-settings.md).

## Options

Pass a `platform::atomic_write_options` as the third argument to change the defaults:

| Field | Default | Meaning |
|---|---|---|
| `mode` | `binary` | `binary` writes the exact bytes; `text` writes the platform's line endings (`\r\n` on Windows) |
| `temporary_file_path` | empty | Where to write first; empty means `<target>.tmp` |
| `flush_before_rename` | `true` | Wait for the contents to be on the disk before renaming |

```cpp
platform::atomic_write_options options{};
options.mode = platform::atomic_write_options::write_mode::text;
options.temporary_file_path = saveFolder / "in-progress.part";

platform::write_file_atomically(saveFolder / "slot-1.txt", writeSave, options);
```

## Rules

- Check the returned value: failures, including a writer that throws, are reported as `false` and
  never as an exception.
- A custom temporary must sit directly in the target's folder and can't be the target itself;
  otherwise the write is rejected before the writer is called.
- Anything already at the temporary path is overwritten, so don't point it at a file you need.
- The default flush waits for the disk, so save at a checkpoint or when leaving a menu, not every
  frame.
- Turn `flush_before_rename` off only for files that can be recreated: a power loss may then leave
  the target damaged.
- Even with the flush, a power loss right after a successful write may bring the previous contents
  back, whole.
