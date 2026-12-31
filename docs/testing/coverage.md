# Code coverage

`.github/workflows/coverage.yml` measures how many of the engine's lines the test suite runs, on
Linux and on Windows, both with Clang. A table per module is on the run's summary page.

The two systems are measured apart, each against its own baseline: they build different sources
(GLFW on one side, Win32, DirectX 12 and OpenGL on the other) and run different tests. macOS is
not measured.

| Event | What happens |
|---|---|
| push to `main` | the result is stored as the `coverage-baseline-<OS>` artifacts |
| pull request | the result is compared against the latest baseline |

On a pull request, for each system compared to `main`:

- total line coverage drops at all: the job passes with a **warning**;
- it drops by more than **20 percentage points**: the job **fails**;
- there is no baseline (none stored yet, or it expired after 90 days): the job only reports.

Only files under `src/tca-engine/` count.

## Measuring locally

Configure with Clang and `-DTCA_ENGINE_ENABLE_COVERAGE=ON`, in a build folder of its own, then
build and run from the repository root:

```bash
(cd bin && LLVM_PROFILE_FILE=tests.profraw ./tca-engine_tests)
llvm-profdata merge -sparse bin/tests.profraw -o bin/tests.profdata
llvm-cov report bin/tca-engine_tests -instr-profile=bin/tests.profdata src/tca-engine
```

`llvm-profdata` and `llvm-cov` must come from the same LLVM version as the compiler. For a
line-by-line view, use `llvm-cov show -format=html -output-dir=<folder>` with the same arguments.
