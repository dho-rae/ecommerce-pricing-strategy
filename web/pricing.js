// Loads the WebAssembly build of the C++ pricing tool and exposes analyse().
// The module only needs a handful of system functions (WASI), so a tiny
// built-in shim is used instead of a third-party runtime.

export async function loadPricing(url = "pricing.wasm") {
  let memory;
  const encoder = new TextEncoder();
  const decoder = new TextDecoder();

  class ExitError extends Error {}

  const wasi = {
    environ_sizes_get(countPtr, sizePtr) {
      const view = new DataView(memory.buffer);
      view.setUint32(countPtr, 0, true);
      view.setUint32(sizePtr, 0, true);
      return 0;
    },
    environ_get() { return 0; },
    fd_close() { return 0; },
    fd_seek() { return 70; }, // ESPIPE: no seekable files in the browser
    fd_write(fd, iovs, iovsLen, writtenPtr) {
      const view = new DataView(memory.buffer);
      let written = 0;
      let text = "";
      for (let i = 0; i < iovsLen; i++) {
        const ptr = view.getUint32(iovs + i * 8, true);
        const len = view.getUint32(iovs + i * 8 + 4, true);
        text += decoder.decode(new Uint8Array(memory.buffer, ptr, len));
        written += len;
      }
      if (text) console.warn("[pricing.wasm]", text);
      view.setUint32(writtenPtr, written, true);
      return 0;
    },
    proc_exit(code) { throw new ExitError(`pricing.wasm exited with code ${code}`); },
  };

  const response = await fetch(url);
  const { instance } = await WebAssembly.instantiate(await response.arrayBuffer(), {
    wasi_snapshot_preview1: wasi,
  });
  const api = instance.exports;
  memory = api.memory;
  api._initialize();

  function writeString(text) {
    const bytes = encoder.encode(text);
    const ptr = api.web_alloc(bytes.length + 1);
    const view = new Uint8Array(memory.buffer, ptr, bytes.length + 1);
    view.set(bytes);
    view[bytes.length] = 0;
    return ptr;
  }

  function readString(ptr) {
    const bytes = new Uint8Array(memory.buffer);
    let end = ptr;
    while (bytes[end] !== 0) end++;
    return decoder.decode(bytes.subarray(ptr, end));
  }

  return {
    // Returns { ok: true, text: report } or { ok: false, text: error message }.
    // `weeks` is the pricing window.
    analyse(productsCsv, pricesCsv, weeks = 12) {
      const a = writeString(productsCsv);
      const b = writeString(pricesCsv);
      try {
        const text = readString(api.analyse(a, b, weeks));
        return { ok: api.last_status() === 0, text };
      } finally {
        api.web_free(a);
        api.web_free(b);
      }
    },
  };
}
