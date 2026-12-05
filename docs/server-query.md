# Server query

Launchers can read a server's status without joining it. The request is a
raw UDP datagram sent to the game port. The server answers it before ENet
sees it (`ENetHost::intercept`), so a query never takes a peer slot.

Request (exactly 64 bytes):

| Offset | Size | Field |
|---|---|---|
| 0 | 8 | `COOPANDQ` |
| 8 | 4 | nonce, little-endian, echoed back |
| 12 | 52 | zero padding |

Response (at most 131 bytes, little-endian):

| Size | Field |
|---|---|
| 8 | `COOPANDR` |
| 4 | nonce |
| 4 | server version (packed semver) |
| 1 | players |
| 1 | max players |
| 1 | world status: 0 ready, 1 empty, 2 unavailable |
| 1 | flags: bit 0 autosave, bit 1 password required |
| 4 | world revision |
| 8 | last save, unix seconds |
| 1 + n | host nickname (n up to 32) |
| 1 + n | world name |
| 1 + n | last saved by |

The request is padded so a reply is never much larger than the datagram
that asked for it. The server answers at most 4 queries per second per
source address and 32 per second in total. `tests/query_tests.cpp` pins the byte layout with a golden
response that the launcher's tests also decode.
