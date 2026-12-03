# 08 Communication and diagnostics

The four cover different layers, so this category is less a comparison than a map of who to learn each layer from.

| Layer | Best source | Why |
|---|---|---|
| UDS diagnostics, DID handlers | OpenBSW | The only one with a diagnostic stack |
| Vehicle buses and transport (CAN, DoCAN, DoIP) | OpenBSW | Layered transport with routing |
| Zero-copy inter-process pub/sub | iceoryx, S-CORE | Both built for it |
| Service-oriented proxy/skeleton API | S-CORE | `mw::com` events, fields, methods |
| Byte-stream framing and RPC to a host | Pigweed | `pw_hdlc`, `pw_rpc`, `pw_stream` |

## What all four agree on

- Parse and build messages through spans with explicit lengths. Never cast a receive buffer to a struct.
- Byte order is handled explicitly, by type or by helper, at the edge.
- The sender does not allocate per message. Buffers come from a pool, a loan, or the caller.
- A handler reports its outcome as a status and leaves the response to transport failure to the layer that owns the connection.
- Everything received from outside is validated before use (length first, then content).

## UDS and DID handling (OpenBSW)

The structure is a tree of *jobs*. Each job declares the request prefix it implements and the sessions in which it is allowed; the dispatcher walks the tree.

- `AbstractDiagJob` is the base. A job is constructed with the bytes it implements, how many of them are a prefix, and a session mask.
- `DataIdentifierJob` specialises this for `0x22`/`0x2E`: three implemented bytes (service ID plus the two DID bytes), with `verify()` already written.
- A concrete DID handler overrides only `process(connection, request, requestLength)`.
- `process` obtains the response buffer from the connection, appends data, sends the positive response, and returns a `DiagReturnCode`.
- Return codes are the ISO 14229 negative response codes, plus `OK` and `NOT_RESPONSIBLE`. Returning anything other than `NOT_RESPONSIBLE` from `verify` claims the request, and no other job sees it.
- Jobs are static objects registered with `addAbstractDiagJob`. Session and security checks are data (the mask), not code in the handler.
- Ready-made jobs exist for the common shapes: read from a fixed memory location, read from a span reference, write to memory, read with authentication.

A new read DID in this style is about fifteen lines:

```cpp
class ReadBatteryVoltage final : public ::uds::DataIdentifierJob
{
public:
    explicit ReadBatteryVoltage(IVoltageSource& source);

private:
    ::uds::DiagReturnCode::Type process(
        ::uds::IncomingDiagConnection& connection,
        uint8_t const* request,
        uint16_t requestLength) override;

    IVoltageSource& _source;
    static uint8_t const IMPLEMENTED_REQUEST[3];   // 0x22, DID high, DID low
};
```

What to copy: one class per DID or per family of DIDs; access conditions as constructor data; the handler touches only its source and the connection; no global lookup tables edited in several places.

## Zero-copy IPC (iceoryx, S-CORE)

- **Loan, write, publish.** The publisher asks the middleware for a chunk, constructs the sample in place, and publishes. Subscribers receive a reference-counted view. Nothing is serialised or copied.
- **Payload types must be self-contained**: fixed size, no heap members, no raw pointers, no virtual functions. This is why both projects carry fixed-capacity containers and offset pointers (see [01](01-memory-and-ownership.md)).
- **Loaning can fail** (pool exhausted), so it returns an `expected`/`Result`, and the caller must have a policy.
- **S-CORE's `mw::com`** puts a typed proxy/skeleton API on top: a service has events, fields and methods; the skeleton offers the service, the proxy finds it and subscribes.
- **S-CORE `message_passing`** is the small control channel beside the data path: Unix domain sockets on Linux, native dispatch on QNX. The project treats the QNX path as the safety-relevant one and the Linux path as QM, and says any ASIL claim must rest on the path actually used.

## Host link and RPC (Pigweed)

- `pw_stream` defines reader and writer interfaces over byte spans: `Read` returns a `Result<ByteSpan>` of what was actually read, `Write` returns a `Status`.
- `pw_hdlc` frames a byte stream; `pw_rpc` runs protobuf-defined services over any framed channel; `pw_protobuf` provides the encoder and decoder.
- `pw_bytes` provides a byte builder and endian conversions for hand-rolled formats.

## Where to look

- `openbsw/libs/bsw/uds/include/uds/base/AbstractDiagJob.h`, `openbsw/libs/bsw/uds/include/uds/jobs/DataIdentifierJob.h`, `openbsw/libs/bsw/uds/include/uds/jobs/ReadIdentifierFromMemory.h`, `openbsw/libs/bsw/uds/include/uds/DiagReturnCode.h`.
- `openbsw/libs/bsw/transport`, `openbsw/libs/bsw/docan`, `openbsw/libs/bsw/cpp2can`.
- `iceoryx/doc/design/request_response_communication.md`, `iceoryx/doc/design/chunk_header.md`.
- `score-communication/score/mw/com`, `score-communication/score/message_passing`.
- `pigweed/pw_stream`, `pigweed/pw_hdlc`, `pigweed/pw_rpc`, `pigweed/pw_protobuf`.

## Rule

**MCU profile.** Implement each DID as a `final` job class deriving from the data-identifier base. Express session and security restrictions through the constructor mask. In `process`, validate `requestLength` first, write into the connection's response buffer, and return an ISO code. Read and write multi-byte fields through endian-typed fields or explicit shifts, never by casting.

**POSIX profile.** Design payload types as fixed-size, pointer-free structs. Loan, fill in place, publish; handle loan failure explicitly. Keep the service interface (events, fields, methods) in one header shared by both sides.

**Both.** Validate length before content. Return a status and let the caller decide. Do not block in a message handler; defer long work.
