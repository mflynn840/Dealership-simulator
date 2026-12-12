# CountySimCore

Portable C++20 value types and runtime contracts shared by headless simulation tools and Unreal adapters. This first slice implements stable IDs, validated definition IDs, checked money and quantities, simulation time, optimistic revision checks, command receipt deduplication, a fake clock, and deterministic due-task ordering.

The receipt registry accepts a 256-bit canonical payload fingerprint from the serialization boundary. It does not implement authentication, cryptographic hashing, durable receipts, or a transaction manager. The SQLite adapter and durable command bus remain separate roadmap work; this in-memory contract is not a multiplayer or persistence implementation.

Build and run the focused native suite with:

```sh
cmake -S Source/CountySimCore -B build/CountySimCore -DCMAKE_BUILD_TYPE=Debug
cmake --build build/CountySimCore --parallel 2
ctest --test-dir build/CountySimCore --output-on-failure
```
