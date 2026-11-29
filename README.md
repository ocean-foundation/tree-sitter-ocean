# tree-sitter-ocean

Tree-sitter grammar for the [Ocean Programming Language](https://ocean-lang.dev), targeting ABI 14 with a zero-dependency C99 external scanner (`src/scanner.c`).

## Features

- All reserved keywords, parameterized integer types (`varint`, `varuint`), `match` (`=>`), and `forward panic`
- `package` clauses, single and grouped `import` declarations (with `as`, `.`, and `_` aliases)
- `extern` support in highlight queries: `extern func` definitions, C `extern` declarations (`extern i32 puts(...)`), and `extern.name(...)` calls
- Nested `/* /* ... */ */` block comments and `//` line comments
- Inline assembly blocks (`asm <arch>[/<platform>] { ... }`) with braced `${var}` operands, comments, and immediate prefixes
- Interpreted strings with escapes (including `"/* ... */"` and space literals `' '`), multiline raw strings (`` `...` ``), Unicode identifiers (`XID_Start` / `XID_Continue`), and hex/binary/octal/decimal numeric literals
- Pre-generated ABI 14 C parser (`src/parser.c`) for direct compilation by Zed, Gram, Helix, and Neovim without requiring `tree-sitter` CLI at install time

## Development

```bash
npm install
npm run generate   # tree-sitter generate --abi 14
npm test           # tree-sitter test
```
