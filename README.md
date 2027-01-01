# Aether Server
 
A Linux-only chunked file storage server written in C++20. Clients upload files over a custom binary TCP protocol; the client splits them into 4 MiB chunks, sends each one over, server writes each chunk to disk with `io_uring`, forces it to stable storage with `fdatasync`, and acknowledges the upload only after **every** chunk is durable.
 
This repository section covers the **server**. The Windows client is documented separately. [AetherFS Client](https://github.com/Keerthi598/AetherFS_Client)

## Highlights
 
- **Custom binary TCP protocol** with endian-safe framing.
- **Preallocated chunk-file pool.** Chunks are written into a pool of 10k+ preallocated 4 MiB files, which keeps file creation and size changes off the write path.
- **Asynchronous durable writes.** Received chunks are handed to `io_uring` together with their disk address. A single completion handler reaps completions, resubmits partial writes, and submits a per-chunk `fdatasync`.
- **Acknowledge-after-durable semantics.** The client handler blocks until all of an upload's chunks have completed their `fdatasync`, then sends the final ack.
- **Concurrent clients.** The accept loop hands connections to a worker pool.
- **Graceful shutdown** through a `poll` loop woken by an `eventfd`; in-flight uploads and `io_uring` completions drain before exit.
- **Leak and UB checked.** Regularly run under AddressSanitizer and UndefinedBehaviorSanitizer; RAII and `std::jthread` manage resources and thread lifetimes.

## How an upload works
 
```
client                         server
  | --- connect ----------------> |  accept loop (poll on listener fd + stop eventfd)
  | --- request header ---------> |  worker thread takes the connection
  | <-- header ack -------------- |  server is ready for data
  | === 4 MiB chunks ==========> |  each chunk filled -> submitted to io_uring (write + disk address)
  |                               |  completion handler: reap CQE -> resubmit if partial
  |                               |                      full write -> submit fdatasync
  |                               |                      fdatasync done -> chunk durable
  | <-- final ack --------------- |  sent only after ALL chunks are durable
```
 
Network receive and disk writes overlap: while earlier chunks are being written and synced, the worker is already receiving the next one.

## Requirements
 
- Linux with `io_uring` support. 
- A C++20 compiler (uses `std::jthread`). 
- CMake 
- liburing 

## Build and run
 
Build scripts live in [`buildtools/`](buildtools/).
 
```bash
./aether.sh
```
 
The sanitizer build is compiled with `-fsanitize=address,undefined -fno-omit-frame-pointer`

A python script to initialize perma chunk pools can also be found in [`buildtools/`](buildtools/).
Run with

```bash
python3 generatePermaPool.py [Number Of files to be pre-allocated]
```

### Stopping the server
 
Type `stop` and press Enter in the server's terminal. The server stops accepting connections, lets in-flight uploads finish, drains all outstanding `io_uring` completions, joins its threads, and exits.

## Benchmarks
 
**Setup.** Server: Asus Zenbook Flip 13 (Intel i7-1065G7, 4 cores, 16 GB RAM, 512 GB SSD), Linux. Client: Asus ROG Strix (i9-14900HX), Windows. Connected directly over gigabit Ethernet (USB 3.0 adapter on the server). Release build, `-O3`, no sanitizers.
 
**Baseline.** A plain single-stream TCP sender/receiver (Python) measured **113.1 MiB/s** between the same machines, which is essentially the line rate of gigabit Ethernet.
 
**Latency definition.** Chunk-to-durable: the time from a chunk being handed to `io_uring` for writing until its `fdatasync` completes, measured on the server with `std::chrono::steady_clock`.
 
| Scenario | Throughput | vs. baseline | Chunk-to-durable latency |
|---|---|---|---|
| 1 client, 3 x 1 GiB | ~96 MiB/s (median) | ~85% | avg 4.9 ms, p90 7.2 ms, p99 10.1 ms, max 19.1 ms (768 chunks) |
| 2 clients, 2 x 500 MiB | 112.8 MiB/s | ~99.7% | avg 4.8 ms, p90 6.9 ms, p99 10.2 ms, max 17.1 ms (~250 chunks) |
| 8 clients, 8 x 500 MiB | 113.0 MiB/s | ~100% | avg 5.8 ms, p90 9.4 ms, p99 15.6 ms, max 21.0 ms (~1000 chunks) |
 
Notes:
 
- Two or more concurrent clients saturate the link while chunk-to-durable latency stays in the same range, so the write path is not the bottleneck. The gap for a single client (~85%) has not been investigated yet.
- The multi-client numbers come from multiple threads on one Windows client machine. That harness was occasionally unstable on the client side; the 8-client figures are from a clean run.
- Earlier runs over Wi-Fi varied from about 10 to 44 MiB/s depending on conditions, so all figures above are from the wired setup.
- Single-client uploads were verified byte-for-byte against their sources.
- p99.9 and beyond are not reported because the sample counts are too small to mean anything.

## Known limitations
 
- **No partial-upload persistence.** If a session breaks, the upload must start over. Resumable sessions are planned.
- **No payload checksums.** Validation is header-level only; per-chunk CRC32C is planned.
- **Single server, not distributed.** There is no replication or sharding.
- **Shutdown is stdin-only.** SIGINT and SIGTERM are not handled, and the drain waits for in-flight uploads without a timeout.
- Multi-client results come from a single client machine simulating several clients.
