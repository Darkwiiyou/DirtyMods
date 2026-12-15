# Simulation and lifecycle events on 27397682 and 27267753

For 27314317, use the [observed lifecycle service](CAPABILITIES.md). It uses the same subscription ABI and reports sampled ticks separately. On 27397682, DirtyLib checks both simulation call sites and the shared springs routine. A failed check leaves the observed service available when the solo site check passes.

Resolve `DirtyLib_GetRuntimeAPI(1)` using `dirtyruntime.h`, after loading DirtyLib with `dirtyLib()`. Check the returned version and size. The `simulation-events-v1` contract is optional; `DirtyLib_GetAPI(1)` and every older table retain their layouts.

`status` distinguishes adapter startup, readiness, an unsupported executable and unavailable/occupied native call sites. Readiness means the native phase attached. `active` separately reports whether a local solo site has been observed. A ready library in the main menu is not evidence of playable-site operation. The manifest declares support; the runtime status reports this process's actual availability.

```cpp
auto lib = GetModuleHandleW(L"DirtyLib.dll");
auto get = reinterpret_cast<DirtyGetRuntimeApi>(
    GetProcAddress(lib, "DirtyLib_GetRuntimeAPI"));
const auto runtime = get ? get(1) : nullptr;
if (runtime && runtime->version == 1 && runtime->size >= sizeof(*runtime)) {
    runtime->subscribe("MyImplement", "simulation", onSimulation, context);
}
```

Subscribe with a stable owner/id pair. Identical registration returns the existing token; a conflicting callback or context is rejected. There are 64 registrations. The callback's module is pinned until process exit. `unsubscribe(owner, token)` prevents further calls and waits for a current call to finish; self-unsubscribe is supported. Release the context after it returns. Callbacks must not wait for a thread that is itself waiting to unsubscribe. A C++ exception disables only that registration and increments the failure counter. Native access violations are not a supported recovery mechanism.

Only `TICK` comes from the native post-springs phase. The two checked call sites belong to alternative site-update paths; repeated observations of a tick produce no repeated `TICK`. They are not frame callbacks. First observation has `deltaTicks=0`; subsequent events report the number of elapsed 60 Hz ticks. Skipped ticks are delivered once with a larger delta, never replayed. Pause without a tick change does no work. Do not treat this phase as proof that every GPU/terrain operation has completed: use the terrain SDK's synchronization and transaction contract for edits.

On entry, late subscription, reload or rewind, use `ENTER` to discard transient caches and acquire the current roster. `epoch` is an in-process lifetime token, not a save ID. A change of site, walker or backwards tick ends the old epoch with `LEAVE`, followed by a new `ENTER`; rewind also sets `REWIND`. A backwards tick detected by the message loop is remembered for native re-entry. An unload/reload that reuses all observed identity fields without an intervening observation cannot be distinguished. Keep journal identity and save reconciliation separate.

`ROSTER` detects handle changes, including replacement at the same slot; `SEAT` reports the occupied handle. `FOCUS` reports whether a window in the game process has foreground focus. It does not claim that an in-game menu is closed. The existing main-thread message loop can emit focus loss or leave while the simulation is paused. Those notifications may only clear client state/release controls; they must not write terrain or advance material. Late subscription waits for a native observation to enter. No loaded site, network play, worker-thread calls or a mismatched session produces a simulation callback.

The status counters report total callback deliveries, quarantined C++ exceptions and the longest individual callback in microseconds. They include all subscribers and lifecycle notifications, not only paver material work. They are diagnostics, not a frame-time benchmark.

The post-springs location was identified in [veilednet's LightBuild table](https://github.com/veilednet/DirtTownModLoader/blob/main/src/kit.cpp) and checked against the exact executable fingerprint in `compatibility.json`. The adapter uses DirtyLib's aligned compare/exchange installation convention and refuses occupied sites; it does not chain an unknown loader's callback. No additional scripting VM or upstream loader dependency is introduced.

Run `Build.cmd` for lifecycle, callback-lifetime and native-relay fixtures. Run the installed DA-612C registry check to verify the real DLL attaches both call sites on the supported executable. A Steam-launched site is still required to verify live timing, paving, pause/unpause and save/reload end to end.
