# Windows host

Lumenlife-3.exe is an x64 WinForms app that hosts one embedded page in Microsoft Edge WebView2. It uses the .NET Framework 4.x runtime and WebView2 Evergreen runtime on the PC. The app has no listening port, admin installer or service. The executable is unsigned.

The local profile under `%LOCALAPPDATA%\LumenlifeLandfall3\Profile` holds the browser's IndexedDB and settings. The physical native WebView2 loader, licence and notices go under `%LOCALAPPDATA%\LumenlifeLandfall3\Runtime`. The host checks the cached loader against the embedded copy at startup. Closing the app ends the simulation. Sleep, hibernation and termination by Windows interrupt it.

## Build

Use the extracted [Microsoft.Web.WebView2 1.0.2903.40 NuGet package](https://www.nuget.org/packages/Microsoft.Web.WebView2/1.0.2903.40) as the SDK directory. The script uses the Windows .NET Framework compiler and includes the two managed WebView2 assemblies, x64 loader and notices in the executable. If present, it also uses `src/lumen.ico`. Run these commands from the source directory after generating `dist/index.html`.

```powershell
& ./windows/build.ps1 -OutputDirectory ./dist/windows -SdkDirectory ./toolchain/webview2 -Html ./dist/index.html
& ./windows/smoke.ps1 -Exe ./dist/windows/Lumenlife-3.exe
```

The hidden, muted smoke test uses a separate profile in `windows/.smoke`. It waits for the simulation clock, draws a shore frame in WebView2 when available, verifies the six-legged walker and active neural network and checks a saved state against replay. The host also checks script errors, page origin, a 1 MiB JSON transfer, fullscreen messages, Escape and the closing save handshake. It bypasses visible dialogs, so manual testing is still useful for OS picker interactions. Keep `.smoke` and any test binaries out of release source archives. For an isolated host test, build against `windows/probe.html` instead of the game. Two consecutive runs should show an incremented save count in the second report.

## Page contract

- The origin `https://lumen.invalid/index.html` is served from embedded bytes. External navigation is blocked. Use inline resources or blob URLs.
- For file export, `await window.lumenSaveAs(filename, blobOrString)` opens a native Save As picker. It resolves to true for success or false for cancellation, and rejects on error. Names may end in .json, .lumen or .png. The host stages the file beside the chosen destination before replacing an existing save. File input elements use the Windows picker through WebView2.
- For fullscreen, `window.chrome.webview.postMessage('fullscreen')` toggles the native borderless window. Read `window.lumenFullscreen` or the boolean `detail` of the `lumenfullscreen` event. F11 and Escape are handled in the host.
- Set `window.lumenBeforeClose` to a function that returns a promise for the final IndexedDB transaction. The host waits up to five seconds for that promise. It asks whether to proceed if the transaction rejects or times out. Maintain periodic autosaves too, since a force-quit or Windows shutdown can bypass the hook.
- The host allows autoplay inside this private WebView and requests active background timers. A minimized window can lose animation frames. Keep simulation advancement on an elapsed-time clock with a timer fallback.
