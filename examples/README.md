# Examples

Each example is a **folder under `src/`** with its own `main.cpp`:

| Example        | Path                    | Env          |
|----------------|-------------------------|--------------|
| Hello Display  | `src/hello_display/`    | hello_display|
| Game of Life   | `src/game_of_life/`     | game_of_life  |

**Adding a new example (scales to 20+):**

1. Create `src/<example_name>/main.cpp`
2. In `platformio.ini`, add one env block:

```ini
[env:<example_name>]
extends = env:t-dongle-c5
build_src_filter = "-<*>" "+<example_name/**>"
```

No exclusions. No changes to other envs. Pick the env from the dropdown → Build/Upload.
