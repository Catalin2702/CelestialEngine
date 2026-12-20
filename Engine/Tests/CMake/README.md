# CMake tests

Tests of the engine's CMake code, run with `cmake -P` without configuring a project. Label `Engine;CMake`.

```bash
ctest --preset test-preset-clang-multi -C Debug -L CMake -V   # -V shows each file's [ OK ] / [ FAILED ] line
```

| Folder | CTest test | What it covers |
|--------|------------|----------------|
| `Runtime/` | `CMakeRuntimeTests` | The CMake that configures the engine. `RenderBackendsTests`: `CE_RENDER_BACKENDS` resolved into backends, default, derived window backends and vcpkg features (case, commas, duplicates, `All` and `Native` expanded in place); unknown names, an empty selection and unimplemented backends refused, each with its reason. `MinimumMacOSTests`: `CEMinimumMacOS.cmake` pins `CMAKE_OSX_ARCHITECTURES` to arm64 and writes only an `arm64-osx` overlay triplet carrying the minimum macOS, keeps a minimum given on the command line, and refuses `x86_64` and a universal `arm64;x86_64` with the reason. `SubmodulesTests`: `ce_require_submodule` (`CESubmodules.cmake`) on fake folders - a checked-out one, also with the file in a subfolder, goes through; an empty folder, a missing one and one without the expected file stop the configure step, naming the submodule and the file and giving `git -C <parent> submodule update --init -- <name>`. |
| `Applications/` | `CMakeApplicationTests` | The CMake applications and programs are built with. `ApplicationContentTests`: `ce_collect_application_content` on a fake folder (nested files, order, `.DS_Store` and `.git/` left out). `ApplicationTexturesTests`: `ce_read_texture_settings` (no file and `{}` give the defaults, each member alone and both; broken JSON, an array, an unknown member, `"bake": "no"`, `"colorSpace": "rgb"` or `1` refused), `ce_get_baked_texture_name` (folders kept, a dot in a folder name, only the last extension changed; with `FORMAT`, `.astc.ktx2` / `.bc7.ktx2`), `ce_sort_application_content` (shipped files, textures and color spaces at one index; `"bake": false`, any case, subfolders, hidden files, an empty folder, an unbaked image beside a `.ktx2` of its name; orphan settings, settings beside a non-image and two files shipped at one path - two images of one name, an existing `.ktx2`, names differing only by case, a `TEXTURE_FORMATS` copy on a file or on another image's texture - refused). `ApplicationMetalToolingTests`: `ce_get_metal_tooling_condition` (`CE_METAL_TOOLING_CONFIGS` - default `$<CONFIG:Debug>`, `;` and `,` lists, case, spaces, duplicates, empty lists giving `0`, a build's own configurations; a misspelt or missing configuration and `ON` refused), the exact fragment of `ce_get_metal_tooling_keys`, and the default `Info.plist.in` configured with and without it (no key in the plain one, no placeholder left, `plutil -lint` on macOS). Refusals run the file again in a `cmake -P` of its own and check the exit code and the message. |
| `Support/` | - | Not tests: `RunCMakeTests.cmake` runs the suites, `Expect.cmake` holds the shared checks. |

## Adding a test

A `<Name>Tests.cmake` file in `Runtime/` or `Applications/`: the suite finds it by itself, with no `CMakeLists.txt` to
touch. Each file runs in its own `cmake -P` process and gets `CE_ENGINE_CMAKE_DIR`, `SUPPORT_DIR` and an empty
`WORK_DIR` of its own. It includes `${SUPPORT_DIR}/Expect.cmake` for `expect_equal`, `expect_match` and
`run_cmake_script` (for code that stops with `FATAL_ERROR`, to run in a separate process). A `FATAL_ERROR` fails the
file.

---

← [All tests](../README.md)

<br><br>
