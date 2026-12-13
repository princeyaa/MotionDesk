# Contributing to MotionDesk

Start with [the build guide](docs/BUILDING.md). The application uses C++17,
Qt Quick and platform-specific adapters. Local development does not require a
GitHub token or a service account.

* Keep a change focused. For a new backend, describe the target compositor,
  supported versions, native API, visibility rules and recovery path.
* Keep geometry and state transitions testable in `src/core.h`. Add an
  example to `tests/core.cpp` for each regression.
* Run CTest and mention the OS, Qt version and scenarios you verified.
  For UI changes attach a screenshot using bundled artwork. For performance
  changes follow the [measurement protocol](docs/RESEARCH.md).
* Use clear English for shared code and docs. Bug reports in English or
  French are welcome. Redact private paths, serial numbers and media.

Useful first contributions include checking a mixed-DPI layout on actual
hardware, a localized interface, rotation metadata fixtures and validation
on a specific X11 desktop. Discuss large integrations in an issue first.

Contributions are accepted under the [MIT license](LICENSE). Only contribute
media and code that you have permission to distribute.
