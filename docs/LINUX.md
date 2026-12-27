# The servers on Linux

The server programs build for x86-64 Linux from the same sources as on Windows. They run as console
programs; there is no window code (`OPENVSRO_NO_UI`, as in a Windows `NO_UI=1` build). The client,
the launcher and the tools are Windows programs.

This is work in progress: see [State](#state).

## Build

GCC 14 or later, Python 3, Ninja and the headers of unixODBC (Debian and Ubuntu: `g++-14 ninja-build
python3 unixodbc-dev`). clang does not work: the servers need `-fnon-call-exceptions`.

```
python3 Platform/Linux/build.py
ninja -f build/linux/build.ninja servers        # build/linux/bin
ninja -f build/linux/build.ninja tests          # builds and runs tests/
python3 Platform/Linux/check_layouts.py         # needs gdb
```

`CXX` chooses the compiler (default `g++-14`). `build.py` takes the source lists from `targets.py`,
so a new source file needs no second entry.

## Run

The configuration and the data are those of Windows: `Server.cfg`, `Data`, `Script` and the rest next
to the program. Differences:

- The programs have no `.exe`, the libraries are `lib<name>.so` next to the program
  (`libGFXFileManager.so`). MachineManager finds the servers under their module names.
- Paths may keep `\` and any case; `BSPath` (`Win32File.cpp`) finds the file.
- Ctrl+C and `SIGTERM` stop a server in order, as `quit` does in its console. A server started without
  a terminal does not read commands.
- `OPENVSRO_CODEPAGE` is the ANSI code page of the texts (default 1252). On Windows it is a setting of
  the system.
- The connection strings name the ODBC driver of the machine, as `/etc/odbcinst.ini` has it.
- `IBUVEnabled "0"` in the GatewayServer block: there is no `ImageTrans` library yet.
- An uncaught fault writes `<module>_[time].txt` with the call stack next to the program, instead of a
  minidump. There is no crash report to a server.

## How it works

`Platform/Linux` has the part of the Windows API and of the Microsoft C library the servers use, in
`include/windows.h` and the headers next to it. The sources of the servers do not know about Linux
apart from a few `#ifdef _WIN32`.

| Part | On Linux |
|---|---|
| Sockets of the network engine | Asio, `epoll` |
| Handles, events, semaphores, threads, queues, timers | `Win32.cpp`, `Win32Process.cpp`: mutexes and condition variables. A semaphore with a name takes an abstract Unix socket, for the check that a module runs once |
| Files, folders, `.ini` files, file mappings | `Win32File.cpp` |
| Formatted text, `*_s` functions, code pages | `Crt.cpp`; `iconv` |
| Processes, console, libraries | `Win32Process.cpp` |
| Performance counters | `Win32Pdh.cpp`: `/proc/stat`, `/proc/meminfo` |
| WinINet (web login, billing pages, crest upload) | `Win32Inet.cpp`: HTTP and FTP. No HTTPS |
| Assertions, crash dumps | `BSDebugLinux.cpp`, `CrashDumpLinux.cpp` |

**Types.** `DWORD` and `LONG` have 4 bytes, `wchar_t` has 2 (`-fshort-wchar`). `long` has 8 bytes on
Linux: use `LONG` or `int`. `check_layouts.py` compares every field of the structures that go over the
network or into a file with `tests/expected/PacketLayouts.txt`, which comes from the Windows build.

`rand()` gives 0 to 32767 with the sequence of the Microsoft library, `atoi` and `strtol` stop at the
largest 32-bit number, and each thread has its own `strtok` and `rand` state (`crt_win.h`).

**Faults.** On Windows `catch (...)` also takes an access violation (`/EHa`), and the servers depend on
it: a bad packet ends in the handler of its message and not with the process. On Linux the signal
handler throws the C++ exception (`Fault.cpp`). For that

- the code is compiled with `-fnon-call-exceptions -fasynchronous-unwind-tables`,
- `gen_stl.py` copies the headers of the C++ library without `noexcept`, and with checks of indexes and
  iterators that throw, as `BSLib/Toolset.h` has them on Windows,
- frames of functions that do not expect an exception are passed over (`__wrap___gxx_personality_v0`).

`tests/StlChecks.cpp` has the cases. The one gap: `*end()` of a `std::deque` is not caught.

**Not the same as on Windows.** `printf` rounds a number halfway between two others to the even one.
A thread cannot be ended from outside (`TerminateThread` fails). Without `CAP_SYS_TIME` the message
that sets the clock of the machine is refused.

## State

| | |
|---|---|
| Build | all nine servers and GFXFileManager; the packet structures are those of Windows |
| BSLib, BSNet | tests pass |
| Run | each server starts, takes commands and stops; not yet tried as a farm |
| ODBC | not yet tried with a database |
| `ImageTrans`, `XTrap4Server` | missing |

Linux and Windows servers can work in one farm: the packets between them are the same.
