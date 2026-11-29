// Adapted from the MIT-licensed Companion v0.1.10 probe.mjs.
// Inject esptool-js 0.7.1 and only the port the operator agreed to restart.
// A native USB reset returns before the factory demo has finished starting.
const nextProbe = new WeakMap();

export async function withProcessor(port, { ESPLoader, Transport }, inspect) {
  const remaining = (nextProbe.get(port) || 0) - Date.now();
  if (remaining > 0) await new Promise(resolve => setTimeout(resolve, remaining));
  const transport = new Transport(port);
  const terminal = { clean() {}, writeLine() {}, write() {} };
  const loader = new ESPLoader({ transport, baudrate: 115200, terminal });
  let operationError;
  try {
    await loader.detectChip("default_reset", 2);
    return await inspect(loader);
  } catch (error) {
    operationError = error;
    throw error;
  } finally {
    try {
      // On the native USB Serial/JTAG port, pulse RTS with GPIO0 released.
      // esptool-js 0.7.1's hard_reset only deasserts RTS on this transport.
      if (loader.chip) await loader.after("custom_reset", false, "D0|R1|W150|R0");
    } catch (error) {
      if (!operationError) throw error;
    } finally {
      nextProbe.set(port, Date.now() + 2000);
      if (port.readable || port.writable) {
        try { await transport.disconnect(); }
        catch (error) { if (!operationError) throw error; }
      }
    }
  }
}

export function readProcessor(port, tools) {
  return withProcessor(port, tools, async loader => {
    const chip = loader.chip.CHIP_NAME;
    if (chip !== "ESP32-S3") return { chip };
    await loader.flashSpiAttach(0);
    return { chip, flash: await loader.detectFlashSize() };
  });
}
