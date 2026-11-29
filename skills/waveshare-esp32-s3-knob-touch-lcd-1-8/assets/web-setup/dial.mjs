// The same operations can travel over the temporary Wi-Fi AP or a selected USB port.
export const board = "waveshare-esp32-s3-knob-touch-lcd-1.8";
const prefix = "KNOB/1 ";

export function returningPort(selected, before, absent, after) {
  const ids = list => new Set(list);
  const removed = before.filter(port => !absent.includes(port));
  const arrived = after.filter(port => !absent.includes(port));
  if ([before, absent, after].some(list => ids(list).size !== list.length) ||
      absent.some(port => !before.includes(port) || !after.includes(port)) ||
      removed.length !== 1 || removed[0] !== selected || arrived.length !== 1) return null;
  return arrived[0];
}

export function orientation(chipName, flashBytes) {
  if (chipName === "ESP32") return "flip-at-dial";
  if (chipName === "ESP32-S3" && flashBytes === 16 * 1024 * 1024) return "s3-candidate";
  return "unconfirmed";
}

export function overHttp(fetcher = fetch) {
  return async (op, args = {}) => {
    const response = await fetcher("/api/setup", {method:"POST", cache:"no-store",
      headers:{"Content-Type":"application/json"}, body:JSON.stringify({op, args})});
    if (!response.ok) throw Error("Setup request failed. Refresh device status.");
    const message = await response.json();
    if (!message.ok) throw Error(message.error || "Device declined the request.");
    return message.result;
  };
}

// Keep this session open between identity and pulse. Closing or timing out rejects pending work.
export async function overUsb(port, timeoutMs = 4000) {
  await port.open({baudRate:115200});
  const reader = port.readable.getReader(), writer = port.writable.getWriter();
  const decoder = new TextDecoder(), encoder = new TextEncoder();
  let next = 0, pending, closing, closed = false, queue = Promise.resolve();
  function close() {
    if (closing) return closing;
    closed = true;
    pending?.reject(Error("USB session ended. Reconnect and read status before retrying."));
    closing = (async () => {
      await reader.cancel().catch(() => {});
      await writer.abort().catch(() => {});
      await reading;
      reader.releaseLock();
      writer.releaseLock();
      await port.close();
    })();
    return closing;
  }
  const reading = (async () => {
    let tail = "";
    try {
      while (!closed) {
        const {value, done} = await reader.read();
        if (done) break;
        const lines = (tail + decoder.decode(value, {stream:true})).split("\n");
        tail = lines.pop();
        if (tail.length > 65536) break;
        for (const line of lines) {
          if (!pending || !line.startsWith(prefix)) continue;
          const message = JSON.parse(line.slice(prefix.length));
          if (message.seq !== pending.seq) continue;
          if (message.ok === true) pending.resolve(message.result);
          else pending.reject(Error(message.error || "Device declined the request."));
        }
      }
    } finally { if (!closed) queueMicrotask(() => close().catch(() => {})); }
  })().catch(() => {});
  function request(op, args = {}) {
    async function send() {
      if (closed) throw Error("USB session ended.");
      const seq = ++next;
      const bytes = encoder.encode(prefix + JSON.stringify({seq, op, args}) + "\n");
      if (bytes.length > 4096) throw Error("Request exceeds 4096 bytes.");
      let timer;
      const reply = new Promise((resolve, reject) => {
        pending = {seq, resolve, reject};
        timer = setTimeout(() => close().catch(() => {}), timeoutMs);
      });
      try {
        const [, result] = await Promise.all([writer.write(bytes).catch(error => { close().catch(() => {}); throw error; }), reply]);
        return result;
      } catch (error) {
        if (closed) throw Error("USB session ended. Reconnect and read status before retrying.");
        throw error;
      } finally { clearTimeout(timer); pending = undefined; }
    }
    const result = queue.then(send);
    queue = result.catch(() => {});
    return result;
  }
  return {request, close};
}

export async function identify(request, expectedProduct) {
  if (!expectedProduct) throw Error("Specify this application's product identifier.");
  const id = await request("hello");
  if (!id || id.board !== board || id.protocol !== 1 || id.product !== expectedProduct ||
      typeof id.device !== "string" || !id.device) throw Error("This port did not identify the expected dial.");
  return id;
}

export async function pulseThisDial(request, expectedProduct, expectedDevice) {
  const id = await identify(request, expectedProduct);
  if (id.device !== expectedDevice) throw Error("The selected unit changed.");
  const reply = await request("locate");
  return reply?.acknowledged === true;
}
