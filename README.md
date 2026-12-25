# ALTROM SDK

A software development kit for **ALTROM**, allowing developers to create applications that can be loaded and executed directly from an SD card.

## What's Included?

- **`sdk.h`** – A single header that provides useful functions and APIs for ALTROM applications to be included in your app's source code.
- **Other source files** - contain the actual implementation.
- **Examples** – Sample applications to help developers understand how to use the SDK.
- **CHIP-8 Emulator** – Because why not? :)
- **Bad-Apple**  :)
- **So much more**
## For Developers
A few things to keep in mind when developing ALTROM applications:

- **No privilege levels:** All applications run with the highest system privileges.
- **Single-tasking:** ALTROM is a single-task operating system, meaning only one application can run at a time.
- **Watchdog timer:** Applications must call `watchdog_feed()` regularly inside loops to prevent unexpected watchdog resets.
- **Memory layout:** Applications are currently loaded at the beginning of PSRAM, mapped to `0x00001000` or if using sram , to `0x70000000`.
- **Returning to OS** Applications only return back to os after finishing execution only if `jump(ALTROM_RETURN)` is called! else it hangs or trips the WDT.
### Building an Application

To build an application:

1. Copy the following files into your application directory:
   - `app.ld`
   - `Makefile`
   - `start.s`
2. Add your application source files.
3. Run:

```bash
make NAME=<your_app_name>
```

For smaller binaries, enable Link-Time Optimization (LTO):

```bash
make NAME=<your_app_name> LTO=1
```

LTO can significantly reduce application size.

## Notes

Nothing much else. :)

Have fun building for ALTROM!
