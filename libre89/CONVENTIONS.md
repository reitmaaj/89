# lib89 development conventions

* All C source, including generated output, must compile with GCC and
  Clang in strict pedantic C89 and C23 modes. The project-wide long long
  exception is permitted for C89; libre89 does not require it.
* Public C headers must include and link cleanly from C++98 and the
  latest C++ mode supported by the tested compiler.
* Keep public APIs minimal, unopinionated and representation-independent.
* Prefer focused private functions and cohesive private structs.
  Maximize the private unit-test surface.
* Separate core recognition machinery from optional application
  extensions and dependency-specific modules.
* No Green C requirement at present.
* Generated source must not depend on compiler-specific extensions.
* Treat allocation failure and compilation resource limits as explicit
  failures, never as changed recognition semantics.
* All automata backends must agree on exact acceptance sets.
