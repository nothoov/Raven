// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. https://mozilla.org/MPL/2.0/
// Adapted from @browsermt/bergamot-translator 0.4.9 worker/translator-worker.js.
// This dedicated worker loads only packaged resources. Its inputs are text
// and already-verified model buffers transferred by the component page.
'use strict'

var Module = { print() {}, printErr() {} }
const models = []
let service
const config = [
  'beam-size: 1', 'normalize: 1.0', 'word-penalty: 0', 'cpu-threads: 0',
  'gemm-precision: int8shiftAlphaAll', 'skip-cost: true', 'alignment: soft',
  'quiet: true', 'quiet-translation: true', 'max-length-break: 128',
  'mini-batch-words: 512', 'workspace: 64', 'max-length-factor: 2.0', ''
].join('\n')

async function initialize() {
  const wasm = await fetch(new URL('./bergamot-translator-worker.wasm', self.location),
    { credentials: 'omit', redirect: 'error' })
  if (!wasm.ok) throw Error()
  const bytes = await wasm.arrayBuffer()
  await new Promise((resolve, reject) => {
    Module.onRuntimeInitialized = resolve
    Module.onAbort = reject
    Module.instantiateWasm = (imports, receive) => {
      // Portable SIMD implementations shipped inside the same binary.
      const fallback = {}
      for (const name of [
        'int8_prepare_a', 'int8_prepare_b', 'int8_prepare_b_from_transposed',
        'int8_prepare_b_from_quantized_transposed', 'int8_prepare_bias',
        'int8_multiply_and_add_bias', 'int8_select_columns_of_b',
      ]) {
        const symbol = name.replace(/_(.)/g, (_, c) => c.toUpperCase()) + 'Fallback'
        fallback[name] = (...args) => Module.asm[symbol](...args)
      }
      WebAssembly.instantiate(bytes, { ...imports, wasm_gemm: fallback })
        .then(({ instance }) => receive(instance)).catch(reject)
      return {}
    }
    importScripts('./bergamot-translator-worker.js')
  })
  delete Module.instantiateWasm
  service = new Module.BlockingService({ cacheSize: 0 })
}

function aligned(bytes, boundary) {
  const memory = new Module.AlignedMemory(bytes.byteLength, boundary)
  memory.getByteArrayView().set(new Int8Array(bytes))
  return memory
}

function addModel([weights, shortlist, ...vocabs]) {
  if (models.length >= 2 || !service || !vocabs.length) throw Error()
  const list = new Module.AlignedMemoryList()
  for (const vocab of vocabs) list.push_back(aligned(vocab, 64))
  models.push(new Module.TranslationModel(
    config, aligned(weights, 256), aligned(shortlist, 64), list, null))
}

function runBatch(texts) {
  const input = new Module.VectorString()
  const options = new Module.VectorResponseOptions()
  let results
  try {
    for (const text of texts) {
      input.push_back(text)
      options.push_back({ alignment: false, html: false, qualityScores: false })
    }
    results = models.length === 2
      ? service.translateViaPivoting(models[0], models[1], input, options)
      : service.translate(models[0], input, options)
    return texts.map((_, i) => {
      const response = results.get(i)
      try { return response.getTranslatedText() }
      finally { response.delete() }
    })
  } finally {
    results?.delete()
    options.delete()
    input.delete()
  }
}

self.onmessage = async ({ data: { id, op, data } }) => {
  try {
    let result
    switch (op) {
      case 'init': await initialize(); break
      case 'model': addModel(data); break
      case 'translate': result = runBatch(data); break
      default: throw Error()
    }
    self.postMessage({ id, result })
  } catch {
    // No page text or model contents in logs or diagnostics.
    self.postMessage({ id, failed: true })
  }
}
