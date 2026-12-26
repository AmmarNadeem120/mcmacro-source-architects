# MCMacro Replay Viewer

Static browser viewer specification for `MCMacro` rich replay ledgers (`replay.jsonl`).

Generate a replay ledger with:

```powershell
.\Native\mcmacro.exe --seed 42 --runtime-seconds 10 --replay replay.tsv --replay-jsonl replay.jsonl --schem-dir schems
```

Open the viewer's `index.html` in a browser and select the generated `replay.jsonl`. The viewer parses the JSONL locally in the browser without uploading files or requiring a backend server.

Note: The static frontend assets (`index.html`, `styles.css`, `app.js`) are not currently committed to this repository.
