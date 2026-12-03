# Hardware, buses and diagnostics

## Reaching hardware

Component code never touches a register, a vendor driver or an RTOS call. It talks to a BSP interface.

- Define the interface in terms the component needs (`readMillivolts()`), not in terms of the peripheral (`startConversion()`, `readDataRegister()`).
- The implementation lives under the platform directory. The component, its interface and its mock live in the module.
- Platform specifics (pin, channel, scaling) are configuration of the implementation, in a separate source per platform.
- No `#ifdef` on the platform in component code.
- The module must build and run its tests on a PC. If it cannot, hardware has leaked into it.

The skeleton's `IAnalogInput` is such an interface; its only implementation in the tree is the mock.

## Messages and bytes

- Validate length before content, for everything that comes from a bus.
- Read and write multi-byte fields through wire integer types or explicit shifts and masks. Never cast a receive buffer to a struct, and never depend on host byte order.
- Build responses into the buffer the transport provides. Do not allocate or keep a private copy.
- A bad frame is dropped and counted, never asserted on.
- A handler reports its outcome as a return code and leaves retries and negative responses to the layer that owns the connection.

## Diagnostic services (UDS)

The skeleton has no diagnostic stack. These rules describe the structure in Eclipse OpenBSW (`libs/bsw/uds`), which is the model for this profile; see `../../patterns/08-communication-and-diagnostics.md`.

- **One job class per data identifier, or per family of identifiers.** The job declares the request bytes it implements and is linked into the job tree as a static object.
- **Derive from the data-identifier base** for `0x22` and `0x2E`: it already matches the service ID and the two identifier bytes, so the job overrides only `process(connection, request, requestLength)`.
- **Access conditions are data.** Sessions and security levels are passed to the base constructor as a mask. The handler contains no session checks.
- **In `process`:** check `requestLength` first; get the response buffer from the connection; append the data; send the positive response; return the code.
- **Return codes are the ISO 14229 negative response codes**, plus success. Use the specific one: request out of range, conditions not correct, incorrect message length.
- **The job touches only its data source and the connection.** It takes the source by reference in its constructor. No global tables edited in several places.
- **Use the ready-made jobs** for the common shapes (read a fixed memory location, read a span, write to memory) before writing a new class.
- **A job that cannot answer immediately** must not block. Use the framework's mechanism for sending the response later from the job's own context.

A read job in this style:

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
    static uint8_t const IMPLEMENTED_REQUEST[3];
};
```
