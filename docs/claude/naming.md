# Naming

- Unknown functions: `func_<address>` (e.g. `func_80012345`).
- Data: `D_<address>`; jump tables: `jtbl_<address>`; local labels: `.L<address>`.
- Once the purpose is understood, rename **in `symbol_addrs.txt`** (not by editing the asm), e.g. `Player_Update = 0x80012345; // type:func`.
- In C code, keep a comment with the original address next to each function: `// 0x80012345`.
