# Systems Programming

Low-level programming projects in Assembly, C, and Rust.

## Structure

```
assembly/x86_64/       - NASM x86_64 programs (hello world, fibonacci)
c-projects/http-server/    - HTTP/1.1 static file server with fork-based concurrency
c-projects/memory-allocator/ - Custom malloc/free/realloc/calloc using sbrk
c-projects/shell/          - Unix shell with pipes, redirection, built-in commands
rust-projects/grep-clone/  - File search utility (minigrep)
rust-projects/thread-pool/ - Work-stealing thread pool with graceful shutdown
```

## Build

Assembly (requires NASM, Linux x86_64):
```
cd assembly/x86_64 && make
```

C projects (requires GCC):
```
cd c-projects/http-server && make
cd c-projects/memory-allocator && make test
cd c-projects/shell && make
```

Rust projects:
```
cd rust-projects/grep-clone && cargo build --release
cd rust-projects/thread-pool && cargo build --release
```
