---
noteId: "23227fb1f5e711f1a30b47a8b5ed7f95"
tags: []

---

# C++ and build-tool reference map

Unreal's own toolchain and project rules take precedence over general C++ tutorials. Do not change the engine's required language standard, compiler, SDK, or .NET version without checking the installed UE 5.9 build.

## C++ language and engineering

- [cppreference C++ language reference](https://en.cppreference.com/w/cpp)
- [C++ Core Guidelines](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines)
- [ISO C++ standard information](https://isocpp.org/std/the-standard)
- [Clang documentation](https://clang.llvm.org/docs/)
- [GCC documentation](https://gcc.gnu.org/onlinedocs/)
- [Microsoft C++ language reference](https://learn.microsoft.com/cpp/cpp/)

Use Unreal headers and examples for `UCLASS`, `UPROPERTY`, reflection, object ownership, gameplay framework, replication, threading, and garbage collection. Use plain C++ references for language semantics, templates, standard-library behavior, and undefined behavior.

## Unreal build system and project generation

- [Unreal Build Tool](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-build-tool-in-unreal-engine?application_version=5.9)
- [Unreal Header Tool](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-header-tool-for-unreal-engine?application_version=5.9)
- [Build configurations](https://dev.epicgames.com/documentation/en-us/unreal-engine/build-configurations-reference-for-unreal-engine?application_version=5.9)
- [Linux development requirements](https://dev.epicgames.com/documentation/en-us/unreal-engine/linux-development-requirements-for-unreal-engine?application_version=5.9)
- [CMake documentation](https://cmake.org/cmake/help/latest/)
- [CTest documentation](https://cmake.org/cmake/help/latest/manual/ctest.1.html)
- [Ninja manual](https://ninja-build.org/manual.html)
- [.NET documentation](https://learn.microsoft.com/dotnet/)

Use Unreal Build Tool for Unreal targets. CMake is reserved for the engine-independent `CountySim` library and command-line test harness. Pin external compiler/tool versions to the versions reported by the installed UE build.

## Source control and reproducibility

- [Git documentation](https://git-scm.com/doc)
- [Git LFS](https://git-lfs.com/)
- [Git LFS documentation](https://github.com/git-lfs/git-lfs/tree/main/docs)
- [GitHub Actions](https://docs.github.com/actions)
- [Self-hosted GitHub runners](https://docs.github.com/actions/hosting-your-own-runners)

Track `.uproject`, source, config, editor scripts, tests, docs, and licensed project assets. Exclude generated `Binaries`, `Intermediate`, `DerivedDataCache`, and `Saved`. Use LFS for Unreal packages and approved large binary source assets.
