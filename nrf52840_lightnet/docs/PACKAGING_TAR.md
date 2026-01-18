# How to prepare a `.tar.gz` for sharing

This project is designed to be shared as **source-only**, without bundling the Nordic SDK.

## Recommended package contents
Include:
- `include/`
- `stack/`
- `examples/`
- `docs/`
- `tools/`
- `README.md`, `LICENSE`

Exclude:
- Nordic SDK sources
- build outputs (`_build/`)
- editor and OS junk files

## Step-by-step

From the folder **containing** `nrf52840_lightnet/`:

1) Clean any build artifacts (if you built before):

```bash
rm -rf nrf52840_lightnet/examples/*/_build
```

2) Create tarball:

```bash
tar -czf nrf52840_lightnet.tar.gz \
  --exclude='*/_build' \
  --exclude='*.o' \
  --exclude='*.elf' \
  --exclude='*.hex' \
  --exclude='*.bin' \
  --exclude='.DS_Store' \
  --exclude='*/.vscode' \
  --exclude='*/.idea' \
  nrf52840_lightnet/
```

3) Verify tarball contents:

```bash
tar -tzf nrf52840_lightnet.tar.gz | head
```

4) Share `nrf52840_lightnet.tar.gz`.
