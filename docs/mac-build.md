# Mac build notes

There is no Mac CI for v0.1, and Hexcore does not ship a Mac SDK binary.
macOS is unsupported for now.

## What was tried

On this Linux environment:

- `g++-16` builds the core, tests, and `hexcore-lint`.
- `clang++-18 -std=c++26` with the default libstdc++ fails: `std::expected` is
  not available.
- `clang++-18 -std=c++26 -stdlib=libc++` builds the core, tests, and
  `hexcore-lint`.

Apple clang is a different toolchain. A Mac build needs a compiler and libc++
that provide the C++26 features Hexcore uses, especially `std::expected`.

## What a Mac build needs

- CMake 3.30 or newer
- A C++26 compiler whose standard library provides `std::expected`
- Godot 4.5 and godot-cpp `godot-4.5-stable`
- Either a recent LLVM clang with libc++, or an Apple clang/Xcode release that
  ships those library features

Until that combination is confirmed on a Mac, treat macOS as unsupported. Do
not ship a placeholder Mac binary.
