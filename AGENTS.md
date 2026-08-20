# Tompressor — Agent Notes

## How to run the executable

The project binary is `tom.exe`. It is a **command-line tool** — never "open" it like a document. Run it from the terminal with arguments:

```bash
./tom.exe -h                      # show help (always do this first if unsure)
./tom.exe -c <output> <file1> ... # compress files into <output>.tom
./tom.exe -x <archive.tom> <dir>  # decompress into <dir> (must already exist)
./tom.exe -o                      # easter egg, prints an ascii pircture of Barrack Obama
```

### Rules

1. **Always pass an argument.** Running `./tom.exe` with no args just prints a usage hint and exits — that is an error, not a working state.
2. **Check `-h` before guessing flags.** The help text is the source of truth for usage.
3. **The `-x` target directory must exist beforehand.** Create it with `mkdir -p <dir>` first.
4. **The `.tom` extension is appended automatically** when compressing (`-c out files...` → `out.tom`).
5. **Verify round-trips with `diff`** after decompressing: `diff original out/original`.
6. Small input files compress to a *larger* size than the original (Huffman tree header overhead). This is expected, not a bug.

### Example session

```bash
mkdir -p out
./tom.exe -c archive test1.txt test2.txt
./tom.exe -x archive.tom out
diff test1.txt out/test1.txt && echo OK
```

When the user asks you to execute or run a local executable file (.exe), you must invoke it using relative path syntax and append any necessary arguments.

Execution Rule:
- Always format local executable commands as: `./filename.exe -arg` or `./filename.exe [arguments]`
- Example: `./program.exe -arg`

Do not execute binaries without the `./` prefix when running local files in the current working directory.

## Response style

- **No emojis at all.** Plain text only — write `OK` / `FAIL` instead of ✅ / ❌, no decorative symbols in headers or status lines.