# Rust, from a C++ programmer's perspective

These are the biggest benefits, in my opinion:

1. "mut" is stronger than "const", but it's named wrong
2. "if" and "match" can return values
3. Code should be divided into files for human benefit - The compiler doesn't notice
4. Unit tests can be written right into normal code files
5. Entire classes of errors are caught at compile-time instead of run-time
6. Multi-threading is fool-proof
7. Option <T> and Result <T, E> should be used aggressively
8. Ideas like ownership, borrowing, and lifetimes are implied in C++ and fail
silently, but in Rust they're explicit and fail at compile time

## 'mut'


