# DFS hot reload

Replaces files in the DFS image while the game runs. SummerCart64 only.

1. `make`
2. `UNFLoader -r hotload.z64 -dfs filesystem`
   (don't add `-l`: a full rebuild would re-upload the ROM and reset it)
3. Edit `assets/message.txt` or `assets/n64brew.png`.
4. `make assets` — rebuilds only `filesystem/`, which UNFLoader is watching.

The game calls `dfs_hotload_poll()` once per frame, checks
`dfs_hotload_is_changed()` for the files it uses, reloads them and then
calls `dfs_hotload_clear_changed()`.
