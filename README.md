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

**Lifecycle hooks** (each maps 1:1 onto a Tango hook):

| Trescone hook       | Called by Tango on                 |
| ------------------- | ---------------------------------- |
| `init()`            | device creation and `Init`         |
| `deinit()`          | `Init` / `DevRestart` teardown (at most once per successful `init`) |
| `is_init_allowed()` | before `deinit()`; throw to veto the restart |
| `always_executed()` | before every request               |
| `read_hardware()`   | before attribute reads (`is_requested()` tells which) |
| `write_hardware()`  | after attribute writes             |

Note: Tango 10.4 has no hook on the live device at *process shutdown*, so
`deinit()` runs only on `Init`/`DevRestart`; final resource release is left to
the OS.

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

`tests/` holds two compile-and-run type-mapping tests and three script-driven
runtime suites that boot real servers in `-nodb` / file-db mode and drive them
with `DeviceProxy` clients (attribute and command round-trips including string
and spectrum marshalling, memorized-attribute restore, and the
`init`/`deinit`/`DevRestart` lifecycle). The scripts are wired to a local
cppTango checkout — adjust the `CT` variable at the top of each script.

```sh
tests/run.sh tests/attribute_type_test.cpp
tests/run.sh tests/command_type_test.cpp
tests/tracer/run_tracer.sh
tests/skel/run_skel.sh tests/skel/skel_attr_cmd_client.cpp
tests/skel/run_memorized.sh
tests/skel/run_deinit.sh
```

## License

LGPL-3.0 — see [COPYING](COPYING).
Copyleft Sincrotrone Trieste S.C.p.A. (Elettra), Basovizza, Trieste, Italy.
