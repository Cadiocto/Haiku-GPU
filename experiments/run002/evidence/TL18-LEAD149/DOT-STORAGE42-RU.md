# Dot · независимое сравнение storage-renew №42

31.12.2026 · RUN002/TL18 · CPU-only. [№42](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52914338388), job 163819085528 SUCCESS. Input e9b5f9697b6f3b99b1b887531844c632d2308d5d, tree 0f5003db3ad5567c847b29e5e63cef1b743c6670. [Artifact 18309386362](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52914338388/artifacts/18309386362), 7,328,792 bytes, SHA-256 c62384c1d0600860b9cc85793b1731d45ab1531aa0d27e4147abd6338d64a275, ZIP CRC and 168 manifest records pass locally. Source.txt matches input, tree, run. All four new trace/state pairs present. Pinned Mesa 236dab66a36e8976c4774f49ebf828bec17f6df1; gen120.xml blob ec9746ea970eebec861d638fe197357c33e1237c.

## Result

Independent Linux replay of unchanged series-state.py --cold and image-storage.py --compare reproduces the archived outputs byte-for-byte (SHA-256 1445f141bcb35b4f725474e6927f05873fe3a69e530ef41fef5a29fb1f1c08fe and 48a618cbe5dfc1d1c1234488dfe5dda9cd24c553ffff9413fef6f124abd75b43).

The [additional wrapper](dot-storage-compare.py) replays all 12 trace/state pairs (three modes, two workloads, two starts, 420 metadata requests, 192 producer-consumer frame pairs) using the existing packet-boundary/sparse-input checks and image-storage.study. In each series all 16 target pairs preserve handle, address and capacity within the captured producer/consumer pair. This is snapshot identity only, not a proof of native lifetime, execution or safe admission.

| Mode | Workload | Vertex slab sharing (per series) | Extra writable count | Isolated inputs |
|---|---|---:|---:|---:|
| uncompressed | draw | 8 | 0 | 8/16 |
| uncompressed | texture | n/a | 30 | 2/32 |
| cold-renew | draw | 0 | 0 | 16/16 |
| cold-renew | texture | n/a | 0 | 32/32 |
| storage-renew | draw | 0 | 0 | 16/16 |
| storage-renew | texture | n/a | 0 | 32/32 |

Same results for starts 1 and 17. Four storage-renew series have 64/64 producer-consumer pairs, 32/32 isolated draw inputs, 64/64 isolated texture inputs, zero extra writes and no cold-state preamble. In those CPU captures allocation/renewal alone provides the observed input separation. It doesn't establish the native profile's correctness. Existing lead primaryWrites rejects request 3; its isolated comparator reaches 6, not actual execution. Separate repeated context/state tests still needed. No GPU, command admission, display or scanout execution. The lead's [activation](01-ACTIVATION-RU.md) and [Iris](02-IRIS-RU.md) design decisions are acknowledged, but not implemented by this analysis. No new builds, drivers, ISO or physical test.

## Reproduce

From repository root, pinned Mesa and extracted artifact paths:
```sh
python3 -B experiments/run002/evidence/TL18-LEAD149/dot-storage-compare.py "$PWD" "$I42" "$MESA/src/intel/genxml"
```
[Full output](dot-storage-compare.log), SHA-256 2cf32c0cd8a85ed54c2d8e231b7c87125eb419b2a36362ff8ba0ff0a7b69803f. Historical scripts unchanged. RUN002 OPEN, Live HOLD.
