# NEXUS DS launcher prototype

This project is based on `/home/tails1154/ytds`: it uses BlocksDS, the existing DSWiFi setup, and the same SD filesystem conventions.

Build both ROMs with:

```sh
make
```

Outputs:

- `nexus_launcher.nds` — graphic DPG library UI, browsing `/Videos/*.dpg`.
- `nexus_downloader.nds` — downloads `http://tails1154.com:9782/nexus.nds` to `/nexus.nds`.

MoonShell 2.10 does not accept a DPG path through NDS command-line arguments, so the launcher currently provides the selected-file handoff screen and leaves playback to MoonShell’s file browser. The next step for true one-button playback is a MoonShell-specific integration or a small DPG player built into NEXUS.
