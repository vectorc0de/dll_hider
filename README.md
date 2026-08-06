# PEB Module Enumerator


## Name

PEB Module Enumerator

## Short description

Enumerates loaded modules by traversing the PEB's loader lists (InLoadOrderModuleList). Provides a small, self-contained example showing how to read module base address, size, and full path from process memory when running in the same bitness as the target.

## Features

- Walks the PEB loader list in-process (x86 or x64 builds).
- Prints module base address, image size, and full DLL name.
- Educational example only — does not modify or unlink modules.

## Build

Requirements: Visual Studio (MSVC) with Windows SDK.

1. Open the provided Visual Studio solution (DllUnlinking.slnx).
2. Build for the desired architecture (x86 or x64). To inspect a process of different bitness, run the matching build.

Or use MSBuild:

	msbuild DllUnlinking.slnx /p:Configuration=Release /p:Platform=x64

## Usage

Run the built executable. It enumerates modules of the current process and prints base address, size and full path.

Example:

	DllUnlinking.exe

## Safety and disclaimer

This project intentionally omits any functionality to hide or unlink modules from the PEB. Modifying process internals to hide modules is dangerous and can be used for malicious purposes. This repository provides a read-only educational example only.

## License

MIT License — see LICENSE file (not included).
