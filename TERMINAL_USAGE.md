ebts — Terminal Invocation Guide (for Kernel Team)
===============================================

Purpose
-------
This document explains how to build and invoke the `ebts` terminal from userspace and how a kernel or init component can spawn it for interactive sessions. It focuses on practical invocation details the kernel team will need (build, run, PTY integration, and troubleshooting).

Build
-----
- Prerequisites: `gcc` (C compiler), `make`, and standard development tools.
- From the repository root, run:

```
cd /home/saladin/ebts
make
```

- For a debug build with debug symbols and `-DDEBUG` enabled:

```
make debug
```

This produces the `ebts` executable in the repository root.

Run / Direct Invocation
------------------------
- Run interactively from the checked-out directory:

```
./ebts
```

- Or use the Makefile helper:

```
make run
```

- The program is an interactive terminal: it prints a welcome message and a prompt, then reads commands from `stdin` and writes responses to `stdout`. Example prompt format:

```
[computer:user] root > 
```

- You can also send a single command via a pipe, but note interactive behavior might be affected by the lack of a terminal (PTY):

```
echo 'lookup .' | ./ebts
```

Invoking from the Kernel / Init / Supervisor
-------------------------------------------
When the kernel team needs to start `ebts` for an interactive session (for example, as a user login shell or on a virtual console), prefer spawning it attached to a pseudo-terminal (PTY). `ebts` expects a proper TTY for full interactive behavior (prompting, line editing, etc.).

Recommended approaches:

- Supervisor or init (userspace) that controls PTYs:
  - Allocate a PTY master/slave pair (via `posix_openpt` / `grantpt` / `unlockpt` or a higher-level library).
  - Fork and in the child: open the PTY slave, make it the controlling terminal (setsid() + ioctl TIOCSCTTY), dup2 slave FD to stdin/stdout/stderr, and exec `./ebts`.

- Quick examples (userspace helpers) for testing or prototyping:
  - Using `script` to allocate a PTY and run `ebts`:

```
script -q -c "./ebts" /dev/null
```

  - Using `socat` to create a PTY and run the program (useful for attaching another process):

```
socat -d -d pty,raw,echo=0 SYSTEM:"./ebts"
```

Notes for kernel-level implementers:
- If launching from very early userspace (init), ensure the process has a valid working directory and environment as needed.
- If you want `ebts` to serve as an actual login shell, you should run the `user_prompt_login()` flow implemented inside the program by leaving `stdin/stdout` connected to a proper TTY and providing any required PAM or authentication handshake externally if needed.
- Forward signals (SIGINT, SIGTERM, SIGHUP) from the controlling process to the `ebts` process group so the shell can clean up correctly.

Exit behavior and return codes
------------------------------
- Normal interactive exit (typing `exit`): program returns `0`.
- If the controlling TTY is closed or `stdin` EOF is received, the program will exit (also returning `0` unless the runtime environment or child process reports errors).

Debugging and development
-------------------------
- Build with `make debug` to enable debug symbols.
- Run under `gdb`:

```
gdb --args ./ebts
```

- Use `strace` to inspect syscalls and FD usage:

```
strace -f -o ebts.strace ./ebts
```

Troubleshooting
---------------
- Build fails: ensure `gcc` and `make` are installed (on Debian/Ubuntu: `sudo apt install build-essential`).
- Permission denied when running: `chmod +x ./ebts` or run as a user with execute permission.
- No prompt / no interactive features when attached to a pipe: ensure the process has a PTY, not a plain pipe, for full interactivity.
- If `ebts` cannot access resources or user DB used by `user_prompt_login()`, verify working directory and any expected files exist.

Contact
-------
If anything in this guide is unclear or `ebts` needs additional startup hooks for integration, contact the repository maintainers or add an issue referencing this guide.

Location
--------
This guide is in the repository root as `TERMINAL_USAGE.md`.
