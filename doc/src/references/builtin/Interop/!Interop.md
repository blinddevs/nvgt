# Interop
This section contains the references for calling functions out of shared libraries written in other languages.

* library loads a shared library, such as a .dll on Windows or a .so on Linux, and call() calls one of its functions by signature.
* library_function is a single function looked up once, which can then be called like a script function.

There is no `dll` type in this engine. BGT called this object `dll` and its `call` returned a dictionary; the NVGT spelling is `library`, and its `call` returns the function's return value. A BGT script that reads results out of that dictionary needs its call sites rewritten, not renamed.
