# ArctosConsole

## File Exploration Rules

- Use `glob` to find file paths and `read` (with directory paths for listings or file paths for contents) to inspect project structure.
- Only use `grep` when searching for a specific symbol, error string, or exact code pattern across unknown files.
- Read whole relevant files with `read` instead of running multiple narrow `grep` queries on the same file.
