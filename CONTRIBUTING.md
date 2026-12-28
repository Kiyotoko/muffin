# Contributing

## Install Requirements

This project requires a C++ compiler, [Git], [CMake], [Ninja] and [Qt6].

### Setup for Windows (UCRT)

Install [MSYS2], then open the MSYS2 [UCRT] 64-bit terminal to install the required dependencies.

You can install all required libraries by running the following command inside UCRT:

```sh
pacman -S --needed --noconfirm \
    base-devel \
    mingw-w64-ucrt-x86_64-toolchain \
    mingw-w64-ucrt-x86_64-cmake \
    mingw-w64-ucrt-x86_64-git \
    mingw-w64-ucrt-x86_64-ninja \
    mingw-w64-ucrt-x86_64-qt6-base \
    mingw-w64-ucrt-x86_64-qt6-svg
```

> [!NOTE]
> If you are asked to enter a selection, just press enter for installing all requirements from the group.

### Setup for Ubuntu

You can install all required libraries by running the following commands:

```sh
sudo apt-get update
sudo apt-get install -y \
    build-essential \
    cmake \
    ninja-build \
    libxkbcommon-dev \
    libxkbcommon-x11-dev \
    libxcb-xkb-dev \
    qt6-base-dev \
    qt6-tools-dev \
    qt6-tools-dev-tools \
    qt6-svg-dev
```

## Building the Project

Get the source code by cloning the project with git:

```sh
git clone --recurse-submodules https://github.com/Stanley027/QtReapirApp.git
```

> [!NOTE]
> The `--recurse-submodules` flag is important for initializing and updating each submodule in the repository.
> If you forget to pass it, you can also invoke after cloning the repository:
>
> ```sh
> git submodule init
> git submodule update
> ```

Then invoke CMake to create the build files:

```sh
cmake -S . -B build -G Ninja \
    -DCMAKE_POLICY_VERSION_MINIMUM="3.5" \
    -DCMAKE_CXX_STANDARD=20 \
    -DCMAKE_BUILD_TYPE=Release # Generate files with CMake
ninja -C build # Build project with Ninja
```

> [!WARNING]
> If you are on Windows, you must execute this command inside MSYS2 UCRT64.

## Commit Conventions

We use the [Conventional Commits] conventions. Your commit messages should follow this structure:

- feat(scope): add your cool new feature
- fix: fix a bug
- docs: add or improve documentation
- style: reformat code (no logic changes)

Write commit messages in the imperative mood (e.g., “add feature”, not “added feature”).

## Code Conventions

We follow the [LLVM Coding Standards].

Please ensure your code adheres to these conventions before submitting a pull request.

## Pull requests

Before submitting a pull request, please ensure that:

- The project builds successfully.
- Your changes follow the commit and code conventions.
- All source code is formatted.
- Relevant functionality has been tested.
- Documentation is updated when necessary.

Please provide a clear description of the changes in your pull request.

## Finding required DLLs

If you want to build this project for Windows, you will need a lot of required dynamic-link libraries. You can show all required libraries by running:

```sh
objdump -p QtRepairApp.exe | grep "DLL Name"
```

> [!WARNING]
> If you are on Windows, you must execute this command inside MSYS2 UCRT64.

## Format all Files

Format your code by running:

```sh
clang-format -i $(find src include -regex ".*\.[ch]pp")
```

> [!WARNING]
> If you are on Windows, you must execute this command inside MSYS2 CLANG64.

## Generate the Documentation

The documentation can be generated with [Doxygen]. Doxygen is a documentation tool that is used in well known projects like [LLVM](https://llvm.org/docs/).

```sh
doxygen
```

> [!WARNING]
> If you are on Windows, you must execute this command inside MSYS2 UCRT64.

## Useful links

This is a list of tools, standards and references used in this project:

- [Project Homepage]
- [Git]
- [CMake]
- [Ninja]
- [MSYS2]
- [UCRT]
- [Qt6]
- [Doxygen]
- [LLVM Coding Standards]
- [Conventional Commits]
- [C++ Reference]

[Project Homepage]: https://github.com/Stanley027/QtReapirApp.git
[Git]: https://git-scm.com/
[CMake]: https://cmake.org/
[Ninja]: https://ninja-build.org/
[MSYS2]: https://www.msys2.org/
[UCRT]: https://www.msys2.org/docs/environments/#msvcrt-vs-ucrt
[Qt6]: https://www.qt.io/development/qt-framework/qt6
[Doxygen]: https://www.doxygen.nl/
[LLVM Coding Standards]: https://llvm.org/docs/CodingStandards.html
[Conventional Commits]: https://www.conventionalcommits.org/
[C++ Reference]: https://en.cppreference.com/cpp
