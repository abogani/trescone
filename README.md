# Trescone

A minimal C++17 library for writing [Tango Controls](https://www.tango-controls.org/)
device servers without Pogo.

A Trescone device server is one class: derive from `Trescone::Device`, bind
attributes to plain data members and commands to plain methods in the
constructor, implement the lifecycle hooks you need, and hand the class to
`Trescone::run`. No code generation, no XML, no boilerplate to regenerate when
the interface changes.

```cpp
#include <trescone/device.h>
#include <trescone/real_main.h>

using namespace Trescone;

class PowerSupply : public Device
{
    public:
        PowerSupply(Tango::DeviceClass *cl, const char *name) : Device(cl, name)
        {
            add_attribute("Current",  READ_WRITE, &PowerSupply::current,
                    &PowerSupply::is_current_allowed, {.unit="A"});
            add_attribute("Setpoint", READ_WRITE, &PowerSupply::setpoint,
                    {.unit="A", .memorized=true});

            add_command("On",  &PowerSupply::on);
            add_command("Off", &PowerSupply::off);
        }

        void init(void) override
        {
            get_property("CurrentLimit", currentlimit, 10.0); // fallback if unset
            current = 0.0;
            set_on();
        }

        void read_hardware(void) override
        {
            if (is_requested("Current")) {
                // current = ... read from the instrument ...
            }
        }

        void write_hardware(void) override
        {
            if (is_requested("Current")) {
                // ... push `current` to the instrument ...
            }
        }

        void on(void)  { set_on(); }
        void off(void) { set_off(); }

    protected:
        void is_current_allowed(AttReqType req)
        {
            is_default_allowed(req);
            if (req == WRITE_REQ && get_state() == FAULT)
                throw_exception("Current cannot be written in FAULT");
        }

        Tango::DevDouble current, setpoint, currentlimit;
};

int main(int argc, char *argv[])
{
    return Trescone::run<PowerSupply>(argc, argv);
}
```

The result behaves like a hand-written (Pogo-style) Tango device server: same
lifecycle, same state machine, same database/nodb/file-db modes, same tools
(Jive, AtkPanel, ...). Multi-class servers list every class:
`run<PowerSupply, Magnet>(argc, argv)`.

The complete, commented reference example lives in [`skel/`](skel/).

## Design goals

1. Writing a device server must be as easy as possible, without Pogo.
2. The result should stay as close as possible to a traditional Tango device
   server — same concepts, same vocabulary, same runtime behaviour.
3. The library is minimal: it wraps only the most common patterns and reuses
   what cppTango already provides (`Device` *is a* `Tango::Device_6Impl`, so
   anything Trescone does not wrap — events, polling, extra attribute config —
   is available natively).
4. No ABI or API compatibility promises: anything may change if it serves the
   goals above.

## What the library provides

**Lifecycle hooks** (the request-side hooks each map 1:1 onto a Tango hook;
`collect()` is the exception — the library's own thread, opt-in, see
[The collector](#the-collector-optional)):

| Trescone hook       | Called on                          |
| ------------------- | ---------------------------------- |
| `init()`            | device creation and `Init`         |
| `deinit()`          | `Init` / `DevRestart` teardown (at most once per successful `init`) |
| `is_init_allowed()` | before `deinit()`; throw to veto the restart |
| `always_executed()` | before every request               |
| `read_hardware()`   | before attribute reads (`is_requested()` tells which) |
| `write_hardware()`  | after attribute writes             |
| `collect()`         | every collector period, on the collector thread, outside the device monitor (opt-in via `start_collector()`) |

Note: Tango 10.4 has no hook on the live device at *process shutdown*, so
`deinit()` runs only on `Init`/`DevRestart`; final resource release is left to
the OS. The collector is the exception: `Trescone::Device`'s destructor stops
and joins it as a backstop, so no `collect()` runs past shutdown. One residual
window remains — a turn already in flight when the *derived* class destructor
begins can touch members being destroyed; the one-line author mitigation is to
call `stop_collector()` at the top of your own destructor.

**Attributes** — `add_attribute(name, rw, &Class::member [, &Class::gate] [, props])`
binds a Tango attribute to a data member. Member types are the Tango scalar
vocabulary: `Tango::DevBoolean`, `DevUChar`, `DevShort`, `DevUShort`,
`DevLong`, `DevULong`, `DevLong64`, `DevULong64`, `DevFloat`, `DevDouble`,
`DevState`, plus `std::string`. A C-array member (`Tango::DevDouble wave[64]`)
becomes a spectrum. Anything else — notably bare `long`, whose Tango width is
platform-dependent — is rejected at compile time with a message naming the
supported types. `AttrProps` carries the static configuration
(`{.unit="A", .min_value="0", .memorized=true, ...}`); memorized attributes
use Tango's native persistence.

**Commands** — `add_command(name, &Class::method [, &Class::gate] [, in/out descriptions])`.
The method signature is `O method(I&)`, `O method()`, `void method(I&)` or
`void method()`, with `I`/`O` raw Tango types (including `DevVarXxxArray*`
for arrays).

**Allow gates** — attribute gates are `void gate(AttReqType)`, command gates
`void gate()`; both deny by throwing. Omitting the gate uses
`is_default_allowed()`, which denies while the device is uninitialised, in
communication fault, or in `UNKNOWN` state.

**Device properties** — `get_property(name, out)` throws if the property is
missing or empty; `get_property(name, out, fallback)` falls back instead;
`put_property(name, value)` writes back. Vector-valued properties extract into
`std::vector<T>`.

**State machine** — `set_on()`, `set_off()`, `set_fault()`, `set_moving()`,
`set_standby()`, `set_alarm()`, `set_open()`, `set_close()`, `set_init()`,
`set_comm_fault()`; each sets state + status and logs the transition.

**Logging** — `DEBUG << ...`, `INFO << ...`, `WARNING << ...`, `ERROR << ...`,
`FATAL << ...` prepend the enclosing function to the message; they are thin
sugar over Tango's native `*_STREAM` macros, which work too.

## The collector (optional)

A device whose instrument is slow has a problem: every native path (a
request-driven read, a write, a polled attribute) runs the I/O while holding
the device monitor, so one sluggish transaction stalls every queued client.
Past Tango's 3200 ms timeout they fail with `API_CommandTimedOut`. The only
escape the kernel offers is turning the monitor off for everything, which is
worse.

The collector is a library-owned thread that fixes this for one device. You
opt in from `init()` with `start_collector(period_ms)`; the library then calls
your `collect()` hook every period, **outside** the monitor. Inside `collect()`
you do the slow I/O under your own lock, then hand the results back through
`publish()`, which takes the monitor only to assign the members. Clients keep
reading the last published values at monitor speed while the instrument is
busy. The collector is **read-only** — writes and commands stay on the request
thread, exactly as before.

```cpp
void init(void) override
{
    get_property("CurrentLimit", currentlimit, 10.0);
    current = 0.0;
    set_on();
    start_collector(1000);   // refresh Temperature every second
}

void collect(void) override
{
    Tango::DevDouble t;
    {
        std::lock_guard<std::mutex> tx(comm_lock);   // one wire transaction,
        t = read_temperature();                      // slow I/O off the monitor
    }
    // One closure = one coherent batch; asserting the state ends a good turn
    // (and clears any comm fault). Throw from collect() instead and the library
    // puts the device in FAULT, marks it comm-faulted, and retries next turn.
    publish([&]{ temperature = t; set_on(); });
}

protected:
    std::mutex comm_lock;        // author-owned, next to the connection it protects
    Tango::DevDouble temperature;
```

The contracts:

- **Armed start.** `start_collector()` called during `init()` only records the
  period; the thread spawns once `init()` has *succeeded*. A failed init means
  the collector never ran. Called after init (e.g. from a command) it spawns
  immediately. At most one collector per device.
- **Stop barrier.** `stop_collector()` sets the stop flag under the device lock
  and returns — it never joins. From that moment every publication still coming
  from the collector is discarded, so `stop_collector(); set_standby();` is a
  correct idiom: no late turn can overwrite the state you just set. The join
  happens at the next `Init`/`DevRestart` (or at shutdown).
- **Read back from the turn.** A write changes the instrument; the truth is
  what the next `collect()` reads back, so a covered value is at most one period
  stale (age ≈ period). Want a write reflected immediately? Echo it into the
  member under the monitor as well — but the collector's read-back is the source
  of truth.
- **Comm-fault gate.** A `collect()` that throws leaves the device comm-faulted;
  the default allow-gate then refuses reads until a later turn succeeds and
  asserts a healthy state. Give a covered attribute a custom gate to change that.
- **Memorized.** Restore is an ordinary write, serialised by the monitor like
  any other; `collect()` must not assume the restored value is on the wire yet
  (restore can even fail). It reads the instrument as it is, and the next turn
  realigns.

**Events** are entirely native — the library adds no event API. The
recommended posture is **kernel-driven**: turn on native polling for a covered
attribute and the change events come for free (latency ≈ period + poll). When
you need lower latency, push **with data, inside the publish closure**, so the
event and the published value change together:

```cpp
publish([&]{ temperature = t; push_change_event("Temperature", &t, 1); });
```

Call `set_change_event(true, ...)` at init to pass the subscribe gate. Never
push *without* data from the collector (it would read stale attribute storage).
The library itself never pushes events — not even for the FAULT it sets on a
failed turn — so a client that wants reliable State events must poll State.

**Comm-lock discipline.** The lock is yours, not the library's, and it lives
next to the connection it guards. Hold it around a single wire transaction and
never across `publish()`/`set_*()`. Keep each transaction well under Tango's
3200 ms timeout budget. Two devices sharing one bus share one lock — that is
how the multi-device case stays correct with a collector per device.

## Requirements

- cppTango **10.4** (headers under `tango/server/...`)
- CMake ≥ 3.18, a C++17 compiler (GCC/Clang; `AttrProps` designated
  initialisers are C++20 accepted as a GNU extension in C++17 mode — clean
  under `-Wall -Wextra`, warns only with `-pedantic`)

## Building and installing

With Tango installed where CMake can see it (`CMAKE_PREFIX_PATH`), the usual:

```sh
cmake -S . -B build
cmake --build build
cmake --install build
```

Against a cppTango build tree, point CMake at its package config and find
modules explicitly (this is the tested invocation):

```sh
cmake -S . -B build \
  -DTango_DIR=/path/to/cppTango/build/tango \
  -DCMAKE_MODULE_PATH=/path/to/cppTango/TangoCMakeModules
cmake --build build
```

## Using it in your server

```cmake
find_package(Trescone REQUIRED)
target_link_libraries(myserver PRIVATE Trescone::trescone)
```

`Trescone::trescone` carries Tango (and C++17) transitively — see
[`skel/CMakeLists.txt`](skel/CMakeLists.txt). A `trescone-1.0` pkg-config file
is installed for non-CMake consumers.

## Tests

`tests/` holds two compile-and-run type-mapping tests and script-driven
runtime suites that boot real servers in `-nodb` / file-db mode and drive them
with `DeviceProxy` clients (attribute and command round-trips including string
and spectrum marshalling, memorized-attribute restore, and the
`init`/`deinit`/`DevRestart` lifecycle). `tests/collector/` is the dedicated
collector suite — decoupling under a saturated instrument, spectrum coherence,
the fault cycle, writes, events, lifecycle and memorized restore — with
`tests/collector/run_all.sh` running the whole plan as one aggregated command.
The scripts are wired to a local cppTango checkout — adjust the `CT` variable at
the top of each script.

```sh
tests/run.sh tests/attribute_type_test.cpp
tests/run.sh tests/command_type_test.cpp
tests/tracer/run_tracer.sh
tests/skel/run_skel.sh tests/skel/skel_attr_cmd_client.cpp
tests/skel/run_memorized.sh
tests/skel/run_deinit.sh
tests/collector/run_all.sh
```

## License

LGPL-3.0 — see [COPYING](COPYING).
Copyleft Sincrotrone Trieste S.C.p.A. (Elettra), Basovizza, Trieste, Italy.
