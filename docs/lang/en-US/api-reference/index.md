# API Reference

Reference documentation for the implemented public APIs of CatalystUI Crystal.

CRYWNLIB currently contains draft windowing declarations only; it has no built library or implemented operations.

The draft window contract borrows event arguments for the duration of invocation. Ordinary events receive the window pointer; errored and closing receive their argument records. Disposing precedes native teardown, closed follows teardown, and the logical window remains live until free. Subscribers return normally and do not destroy the window during invocation. Keep the dispatcher, associated thread, and subscriber contexts live throughout use. Native operations respect owning-thread affinity, including Darwin's main-thread requirement. Serialize access and release; unless stated otherwise, native operations require a created window and distinct writable outputs. The title and fullscreen-mode getters return established window-owned state directly; the title remains borrowed until replacement or free.

| Module | Description |
| --- | --- |
| [CRYDPLIB](crydplib/index.md) | Display snapshots, native EDID retrieval, and EDID field extraction. |
