# Nova Switch

This is the initial native Switch frontend and Java runtime selection layer.
It is a development preview. It does not start Minecraft, include a JVM, or
install mods yet. The source includes a JNI host for a future linked JVM. The desktop Nova application remains unchanged.

## Build

Use devkitPro with devkitA64 and libnx. From this directory run `make`.
The result is `NovaSwitch.nro`. The GitHub Actions workflow also builds the
NRO on a hosted runner and uploads it as an artifact.

For host-side metadata tests run:

```sh
c++ -std=c++17 -Wall -Wextra -pedantic tests/metadata_test.cpp -o metadata-test
./metadata-test
```

## Preview on Switch

Copy the NRO to `sdmc:/switch/Nova/`. The preview reads local Minecraft
version metadata from `sdmc:/switch/Nova/versions/<id>/<id>.json`.
Use version JSON files obtained from your own Minecraft installation.
Up and Down select a version, A opens its details, B goes back, and Plus exits.

The required Java major is read from `javaVersion.majorVersion`. Older
manifests without that field use the legacy Java 8 default, which is shown
as an assumption in the details. Invalid metadata is skipped.

Optional descriptors can be placed at
`sdmc:/switch/Nova/runtimes/<directory>/runtime.json`:

```json
{"id":"example-switch-21","abi":"switch-aarch64","majorVersion":21}
```

Descriptors are declarations only. They do not install or verify a JVM.
The preview displays a matching declaration only when both the ABI and
major version match. It cannot execute Java.

## Java host

`source/jvm_host.cpp` creates a JVM through the JNI invocation API and calls
a Java main method with UTF-8 arguments converted to UTF-16. The hosted CI
test links it against a real desktop JDK. This does not validate Switch JVM
compatibility. The preview NRO does not link this host yet.

A Switch build must link a compatible port of OpenJDK and its native
libraries, provide the classpath and JVM options, and call the host from
an appropriate worker thread. JVM shutdown and native service lifetime
need device testing. The desktop JDK cannot be copied onto the SD card
and executed on Switch.

## Remaining work

- Build and integrate a real Switch OpenJDK runtime and its native libraries.
  Switch cannot start a desktop `java` executable using the desktop process API.
  A native host must create the VM through JNI and run the game entry point.
- Port LWJGL, graphics, audio, input, networking and filesystem integration.
- Reuse Nova's version, library, asset and loader installation logic with a
  Switch platform layer. Select runtime components from the game metadata.
- Adapt the Nova UI for the console and integrate accounts and mod management.
- Validate actual game launches on hardware, then test each loader and version.
  A successful NRO build alone does not establish game compatibility.

The preview uses an English text interface. The desktop Tauri webview is not
available in libnx. No claim of full Nova feature parity is made.
