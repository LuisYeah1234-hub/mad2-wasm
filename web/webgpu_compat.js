// web/webgpu_compat.js - Emscripten --pre-js (runs on the page and in every
// worker): browser compatibility shims for emdawnwebgpu.
//
// setBindGroup with dynamic offsets: emdawnwebgpu passes the whole wasm heap
// (HEAPU32) plus a start index and count. Firefox rejects typed-array views
// larger than 2 GiB ("Argument 3 can't be an ArrayBuffer or an ArrayBufferView
// larger than 2 GB") and the Memory64 heap is larger, so such calls pass just
// the offsets.
;(() => {
  const kMaxView = 0x7fffffff;
  for (const name of ['GPURenderPassEncoder', 'GPUComputePassEncoder', 'GPURenderBundleEncoder']) {
    const proto = globalThis[name] && globalThis[name].prototype;
    if (!proto || !proto.setBindGroup || proto.setBindGroup.mad2Compat) {
      continue;
    }
    const original = proto.setBindGroup;
    const wrapped = function(index, group, offsets, start, length) {
      if (arguments.length === 5 && offsets && offsets.byteLength > kMaxView) {
        return original.call(this, index, group, offsets.subarray(start, start + length), 0, length);
      }
      return original.apply(this, arguments);
    };
    wrapped.mad2Compat = true;
    proto.setBindGroup = wrapped;
  }
})();

// Observe /assets/ fetches (both fetch and XHR) inside WasmFS worker threads.
;(() => {
  if (typeof window !== 'undefined' || globalThis.__mad2WorkerNetHooked) return;
  globalThis.__mad2WorkerNetHooked = true;
  const bc = new BroadcastChannel('mad2_net');

  if (typeof globalThis.fetch === 'function') {
    const origFetch = globalThis.fetch.bind(globalThis);
    globalThis.fetch = function(input, init) {
      const url = typeof input === 'string' ? input : (input && input.url) || '';
      const p = origFetch(input, init);
      if (!url.includes('/assets')) return p;
      const file = url.slice(url.lastIndexOf('/') + 1);
      bc.postMessage({ delta: 1, bytes: 0, file });
      p.then(
        (r) => bc.postMessage({ delta: -1, bytes: parseInt(r?.headers?.get('content-length') || '0', 10) || 0 }),
        () => bc.postMessage({ delta: -1, bytes: 0 })
      );
      return p;
    };
  }

  if (typeof globalThis.XMLHttpRequest === 'function') {
    const origOpen = XMLHttpRequest.prototype.open;
    const origSend = XMLHttpRequest.prototype.send;
    XMLHttpRequest.prototype.open = function(method, url) {
      this.__mad2Url = typeof url === 'string' ? url : '';
      return origOpen.apply(this, arguments);
    };
    XMLHttpRequest.prototype.send = function() {
      if (this.__mad2Url && this.__mad2Url.includes('/assets')) {
        const file = this.__mad2Url.slice(this.__mad2Url.lastIndexOf('/') + 1);
        bc.postMessage({ delta: 1, bytes: 0, file });
        this.addEventListener('loadend', () => {
          const len = parseInt(this.getResponseHeader('content-length') || '0', 10) || 0;
          bc.postMessage({ delta: -1, bytes: len });
        }, { once: true });
      }
      return origSend.apply(this, arguments);
    };
  }
})();