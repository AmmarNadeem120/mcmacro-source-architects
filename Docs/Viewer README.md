# MCMacro Replay Viewer

Static browser viewer for `MCMacro` rich replay ledgers.

Open `index.html` in a browser, choose a `replay.jsonl` file produced by:

```powershell
cd D:\thesi\Code\MCP\MCMacro
.\mcmacro.exe --seed 42 --runtime-seconds 10 --replay replay.tsv --replay-jsonl replay.jsonl --schem-dir schems
```

The viewer reads the JSONL locally in your browser. It does not upload files or require a server.

