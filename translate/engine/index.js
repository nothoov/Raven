// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. https://mozilla.org/MPL/2.0/
import { packs } from './registry.js'

const origin = 'https://huggingface.co/'
const cacheName = 'raven-translation-models-v1'
const languages = ['en', ...Object.keys(packs).filter(k => k.startsWith('en/')).map(k => k.slice(3))]

function language(code) {
  const tag = new Intl.Locale(code)
  if (tag.language === 'zh') return tag.maximize().script === 'Hant' ? 'zh-Hant' : 'zh-Hans'
  return ({ fil: 'tl', no: 'nb' })[tag.language] || tag.language
}

export function supportedPairs() {
  return languages.flatMap(from => languages.filter(to => from !== to).map(to => [from, to]))
}

// Count the manifest size of cached files without loading their bodies.
// Both directions share some assets, so count each URL only once.
export async function localPacks(remove) {
  const registry = new Map()
  for (const [pair, files] of Object.entries(packs)) {
    const code = pair.split('/').find(c => c !== 'en')
    for (const [file, size] of files) {
      const url = origin + file
      if (!registry.has(url)) registry.set(url, {code, size})
      else if (registry.get(url).code !== code) throw Error('Shared model needs review.')
    }
  }
  if (remove !== undefined && (remove === 'en' || !languages.includes(remove))) {
    throw Error('Unknown language pack.')
  }
  if (!await caches.has(cacheName)) return {}
  const cache = await caches.open(cacheName)
  const bytes = {}
  for (const request of await cache.keys()) {
    const entry = registry.get(request.url)
    if (!entry) continue
    const {code, size} = entry
    if (code === remove && await cache.delete(request)) continue
    bytes[code] = (bytes[code] || 0) + size
  }
  return bytes
}

// Cache only raw, verified model binaries. Never persist text, translations or
// page URLs. Both cache hits and downloads must match the build-time manifest.
async function readAsset(response, size, hash, tick, signal) {
  if (!response.ok || !response.body) throw Error('Language file unavailable.')
  const reader = response.body.getReader()
  const bytes = new Uint8Array(size)
  let pos = 0
  try {
    for (;;) {
      signal.throwIfAborted()
      const chunk = await reader.read()
      if (chunk.done) break
      if (pos + chunk.value.length > size) throw Error('Incorrect language file size.')
      bytes.set(chunk.value, pos)
      pos += chunk.value.length
      tick?.(chunk.value.length)
    }
  } finally {
    await reader.cancel().catch(() => {})
  }
  if (pos !== size) throw Error('Incomplete language file.')
  const digest = await crypto.subtle.digest('SHA-256', bytes)
  const hex = Array.from(new Uint8Array(digest), b => b.toString(16).padStart(2, '0')).join('')
  if (hex !== hash) throw Error('Language file failed verification.')
  return bytes.buffer
}

async function asset([file, size, hash], signal, tick) {
  const url = origin + file
  let cache
  try {
    cache = await caches.open(cacheName)
    const hit = await cache.match(url)
    if (hit) {
      try {
        const data = await readAsset(hit, size, hash, null, signal)
        tick(size, true)
        return data
      } catch {
        signal.throwIfAborted()
        await cache.delete(url)
      }
    }
  } catch {
    signal.throwIfAborted()
    // Unavailable storage in restricted profiles need not prevent local use.
  }
  const download = AbortSignal.any([signal, AbortSignal.timeout(120000)])
  let bytes
  try {
    const response = await fetch(url, {
      credentials: 'omit', redirect: 'follow', referrerPolicy: 'no-referrer',
      cache: 'no-store', signal: download,
    })
    bytes = await readAsset(response, size, hash, tick, download)
  } catch {
    signal.throwIfAborted()
    throw Error('Could not download or verify the language pack. Check your connection and retry.')
  }
  signal.throwIfAborted()
  if (cache) await cache.put(url, new Response(bytes)).catch(() => {})
  return bytes
}

// A single, isolated worker holds only the current route. Drop its entire
// linear memory on a language change, on cancellation, or after brief idle.
class Session {
  worker = new Worker(new URL('./worker.js', import.meta.url))
  controller = new AbortController()
  seq = 0

  constructor(route) {
    this.key = route.join(',')
    this.worker.onmessage = ({data}) => {
      if (data.id !== this.seq) return
      if (data.failed) this.stop(new Error('The local translation engine could not translate this page.'))
      else this.resolve(data.result)
    }
    this.worker.onerror = this.worker.onmessageerror = event => {
      event.preventDefault()
      this.stop(new Error('The local translation engine could not start.'))
    }
  }

  stop(error = new DOMException('Translation cancelled.', 'AbortError')) {
    this.controller.abort(error)
    this.reject?.(error)
    this.worker.terminate()
  }

  async call(op, data, transfers = []) {
    this.controller.signal.throwIfAborted()
    const timeout = setTimeout(() => this.stop(new Error('Local translation timed out.')), 90000)
    try {
      return await new Promise((resolve, reject) => {
        this.resolve = resolve
        this.reject = reject
        this.worker.postMessage({id: ++this.seq, op, data}, transfers)
      })
    } finally {
      clearTimeout(timeout)
      this.resolve = this.reject = null
    }
  }

  async prepare(route, status) {
    status('Loading language packs…')
    await this.call('init')
    const total = route.flatMap(key => packs[key]).reduce((n, [,size]) => n + size, 0)
    let done = 0, last = -1
    const progress = (size, cached = false) => {
      if (this.controller.signal.aborted) return
      done += size
      const percent = Math.floor(100 * done / total)
      if (!cached && percent > last) {
        last = percent
        status('Downloading language packs… ' + percent + '%')
      }
    }
    // Transfer, rather than copy, each model into the worker before loading
    // the next leg of a two-model route.
    for (const key of route) {
      const buffers = await Promise.all(packs[key].map(f => asset(f, this.controller.signal, progress)))
      await this.call('model', buffers, buffers)
    }
  }
}

let generation = 0, session, idle
let tail = Promise.resolve()

export function dispose() {
  ++generation
  clearTimeout(idle)
  session?.stop()
  session = null
}

export async function translate(from, to, texts, onStatus = () => {}) {
  const src = language(from), dst = language(to)
  if (!languages.includes(src) || !languages.includes(dst)) {
    throw Error('No offline language pack is available for this pair.')
  }
  if (!Array.isArray(texts) || texts.some(t => typeof t !== 'string')) throw TypeError('Expected text.')
  if (src === dst || !texts.some(t => t.trim())) return texts.slice()
  const route = src === 'en' || dst === 'en' ? [src + '/' + dst] : [src + '/en', 'en/' + dst]
  const epoch = generation
  const run = async () => {
    if (epoch !== generation) throw new DOMException('Translation cancelled.', 'AbortError')
    clearTimeout(idle)
    try {
      if (!session || session.key !== route.join(',') || session.controller.signal.aborted) {
        session?.stop()
        session = new Session(route)
        await session.prepare(route, onStatus)
      }
      onStatus('Translating on this device…')
      const output = texts.slice()
      const jobs = new Map()
      for (const [index, text] of texts.entries()) {
        const value = text.trim()
        if (!value) continue
        if (!jobs.has(value)) jobs.set(value, [])
        jobs.get(value).push(index)
      }
      const entries = [...jobs.keys()]
      for (let i = 0; i < entries.length;) {
        const batch = []
        let chars = 0
        while (i < entries.length && batch.length < 24 && chars < 5000) {
          const text = entries[i++]
          batch.push(text)
          chars += text.length
        }
        const translated = await session.call('translate', batch)
        for (const [n, value] of batch.entries()) {
          for (const index of jobs.get(value)) {
            output[index] = texts[index].replace(value, () => translated[n] || value)
          }
        }
      }
      idle = setTimeout(() => { session?.stop(); session = null }, 15000)
      return output
    } catch (error) {
      session?.stop()
      session = null
      throw error
    }
  }
  const result = tail.then(run)
  tail = result.catch(() => {})
  return result
}
