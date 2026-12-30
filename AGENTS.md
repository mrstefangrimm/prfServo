---
description: |
  Repository coding rules:
  - Target Arduino AVR (C++11, low SRAM, no transient heap allocations)
  - Prefer "= delete" for non-copyable/non-movable classes
  - Do not modify PolynomialRegression.h
  - Verify Arduino sketches with arduino-cli
---

# Prefer `= delete` for Non-Copyable / Non-Assignable Classes

When reviewing, editing, or refactoring C++ code in this repository, if you encounter classes that disable copying or assignment using the C++98/03 idiom—declaring the copy constructor and/or copy assignment operator (`operator=`) as `private` without providing an implementation—recommend replacing those declarations with `= delete` (placed in `public:`).

## Pattern to flag

```cpp
class Foo {
private:
    Foo(const Foo&);
    Foo& operator=(const Foo&);
};
```

## Recommended replacement

```cpp
class Foo {
public:
    Foo(const Foo&) = delete;
    Foo& operator=(const Foo&) = delete;
};
```

## Guidelines

- Always suggest using `= delete` directly instead of leaving `private` declarations unimplemented.
- If appropriate for the class, also mention disabling move operations (`Foo(Foo&&) = delete;` and `Foo& operator=(Foo&&) = delete;`) or adopting a shared helper macro (such as `NO_COPY_NO_MOVE(CLASS)`).
- Explain briefly why: `= delete` expresses intent explicitly and turns accidental copies—even from member functions or `friend`s—into clear compile-time errors instead of linker errors.

# Do Not Modify `PolynomialRegression.h`

`PolynomialRegression.h` is third-party-derived code and must not be modified.

## Guidelines

- Never edit, reformat, or refactor `PolynomialRegression.h`.
- Work around any interface or allocation constraints in callers (e.g., `prfServo.h`) rather than changing `PolynomialRegression.h`.

# Verify Arduino Sketches with `arduino-cli`

## Guidelines

- Compile each sketch under `examples/` (e.g., `examples/ServoLib_Demo`, `examples/ServoShield_PencilLeadDrive`) with `--fqbn arduino:avr:uno --library .` so the local repository headers `prfServo.h` and `prfServo2.h` are used instead of any globally installed library version.
- Compile each sketch under `tests/` (e.g., `tests/Test`, `tests/Test2`) with `--fqbn arduino:avr:uno --library .` so the local repository headers `prfServo.h` and `prfServo2.h` are used instead of any globally installed library version.
- See `.github/workflows/compile-sketches.yml` for the full list of sketches to verify, e.g.:

```powershell
arduino-cli compile --fqbn arduino:avr:uno --library . examples/ServoLib_Demo
```

- Note that `tests/Test` and `tests/Test2` use `ArduinoUnit` and can only be compiled (not executed) without an Arduino board.

# Arduino / AVR Constraints & API Stability

## Guidelines

- Target `arduino:avr:uno` (`gnu++11`, 2 KB SRAM): avoid C++ standard library headers not provided by AVR-GCC (such as `<vector>`, `<type_traits>`, `<limits>`).
- Avoid transient heap allocations (e.g., in `calcCoefficients()` or `write()`) to prevent heap fragmentation.
- Preserve the public `prfServoImplBase` and `prfServo2ImplBase` signatures (`begin()`, `end()`, `write()`, `get()`, `put()`) so existing user sketches remain compatible.
