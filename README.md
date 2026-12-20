# NEXUS DS launcher prototype

This project is based on `/home/tails1154/ytds`: it uses BlocksDS, the existing DSWiFi setup, and the same SD filesystem conventions.

Build both ROMs with:

```sh
make
```

Outputs:

- `nexus_launcher.nds` — graphic recursive library UI, browsing `/roms/**/*.nds` and `/Videos/**/*.dpg`.
- `nexus_downloader.nds` — downloads `http://tails1154.com:9782/nexus.nds` to `/nexus.nds`.

For `.nds` entries, the launcher writes `/_nds/nds-bootstrap.ini` with the selected `fat:/roms/...` path. TwilightMenu++ uses a GPL `runNdsFile()` loader/boot-stub to perform the final handoff to `/_nds/nds-bootstrap-hb-release.nds`; this prototype has not vendored that loader yet. DPG entries are handed off to MoonShell 2.10, which does not accept a DPG path through NDS command-line arguments.
