/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

import * as React from 'react'
import { Clock } from './common/clock'
import { TopSites } from './top_sites/top_sites'
import type { SettingsView } from './settings/settings_modal'
import { NewTabPageProxy } from '../state/new_tab_page_proxy'
import { useTopSitesState } from '../context/top_sites_context'
import { getString } from '../lib/strings'
import {
  useBackgroundActions,
  useBackgroundState,
  useCurrentBackground,
} from '../context/background_context'
import { SelectedBackgroundType } from '../state/background_store'
import { ravenWallpaperName } from '../state/background_images/raven_wallpapers'

type StageProps = React.PropsWithChildren<{
  openSettings: (view: SettingsView) => void
}>

const queueURL = 'chrome-extension://ddobmnjdofcpflbfhpaipoefiamobcgf/queue/index.html'
const discordURL = 'https://discord.gg/89YeTh3zgB'

export function RavenStage({ children, openSettings }: StageProps) {
  const bg = useCurrentBackground()
  const scene = bg?.type === 'brave' ? ravenWallpaperName(bg.imageUrl) : 'Custom'
  const shortcuts = useTopSitesState((s) => s.showTopSites)
  return (
    <>
      <div className='raven-stage' data-scene={scene}>
        <header className='raven-header'>
          <h1 className='raven-brand' dir='ltr'>
            <img width='36' height='36' alt='' src='/raven/raven.svg' />
            raven
          </h1>
          <nav className='raven-controls' aria-label='Raven tools'>
            <a id='discord' href={discordURL} referrerPolicy='no-referrer'
              title='Raven support on Discord' aria-label='Discord support'>
              <RavenIcon name='community' /><span>Discord</span>
            </a>
            <a href='chrome://settings/' title='Raven settings' aria-label='Raven settings'>
              <RavenIcon name='settings' /><span>Settings</span>
            </a>
            <button id='private-window' title='Private window' aria-label='Private window'
              onClick={() => NewTabPageProxy.getInstance().handler.openRavenPrivateWindow()}>
              <RavenIcon name='private' /><span>Private window</span>
            </button>
          </nav>
        </header>
        <div className='raven-focus'>
          <button id='clock' className='raven-clock'
            title={getString(S.NEW_TAB_CLOCK_SETTINGS_TITLE)}
            onClick={() => openSettings('clock')}>
            <Clock showDate />
          </button>
          <div className='raven-search'>{children}</div>
          {shortcuts && <Shortcuts />}
        </div>
        <footer>
          <nav className='raven-links' aria-label='Library'>
            {[
              ['bookmarks', 'Bookmarks'],
              ['history', 'History'],
              ['queue', 'Queue'],
              ['downloads', 'Downloads'],
            ].map(([page, label]) => (
              <a key={page} href={page === 'queue' ? queueURL : 'chrome://' + page + '/'}
                aria-label={label} title={label} onClick={(event) => {
                  if (page === 'queue' && !event.ctrlKey && !event.shiftKey && !event.metaKey) {
                    event.preventDefault()
                    NewTabPageProxy.getInstance().handler.openRavenQueue()
                  }
                }}>
                <RavenIcon name={page} /><span>{label}</span>
              </a>
            ))}
          </nav>
          <WallpaperPicker onCustomize={() => openSettings('background')} />
        </footer>
      </div>
      <div className='raven-sites'><TopSites /></div>
    </>
  )
}

type Shortcut = { name: string; url: string }
const initialSites = [
  { name: 'GitHub', url: 'https://github.com/' },
  { name: 'YouTube', url: 'https://www.youtube.com/' },
  { name: 'Gmail', url: 'https://mail.google.com/' },
  { name: 'Reddit', url: 'https://www.reddit.com/' },
  { name: 'Spotify', url: 'https://open.spotify.com/' },
]
const storageKey = 'raven.home.shortcuts.v1'
const limit = 18

export function website(value: string) {
  if (typeof value !== 'string') return null
  const text = value.trim()
  if (!text || text.length > 4096 || /[\s\\\p{Cc}\p{Cf}]/u.test(text)) return null
  const explicit = /^https?:\/\//i.test(text)
  if (!explicit && !/^(?:[^/?#:]+\.[^/?#:]+|localhost|\[[\da-f:.]+\])(?::\d+)?(?:[/?#]|$)/i.test(text)) {
    return null
  }
  try {
    const url = new URL(explicit ? text : 'https://' + text)
    if (url.username || url.password || !/^https?:$/.test(url.protocol)) return null
    if (!url.hostname || url.hostname.startsWith('.') || url.hostname.includes('..')) return null
    // URL escaping can expand a short Unicode path past the stored limit.
    return url.href.length <= 4096 ? url.href : null
  } catch {
    return null
  }
}

function loadShortcuts(): Shortcut[] {
  try {
    const raw = JSON.parse(window.localStorage.getItem(storageKey) ?? 'null')
    if (!Array.isArray(raw)) return initialSites
    const entries: Shortcut[] = []
    for (const item of raw) {
      const name = typeof item?.name === 'string' ? item.name.trim().slice(0, 48) : ''
      const url = website(item?.url)
      if (name && url && !entries.some((s) => s.url === url)) entries.push({ name, url })
      if (entries.length === limit) break
    }
    return entries
  } catch {
    return initialSites
  }
}

function Shortcuts() {
  const [sites, setSites] = React.useState(loadShortcuts)
  const [editing, setEditing] = React.useState(-1)
  const [error, setError] = React.useState('')
  const dialog = React.useRef<HTMLDialogElement>(null)
  const entry = sites[editing]
  React.useEffect(() => {
    const sync = (event: StorageEvent) => {
      if (event.key === storageKey || event.key === null) {
        dialog.current?.close()
        setSites(loadShortcuts())
      }
    }
    window.addEventListener('storage', sync)
    return () => window.removeEventListener('storage', sync)
  }, [])
  function edit(index: number) {
    setError('')
    setEditing(index)
    dialog.current?.showModal()
  }
  function save(next: Shortcut[]) {
    try {
      window.localStorage.setItem(storageKey, JSON.stringify(next))
    } catch {
      setError('Unable to save shortcuts in this profile.')
      return
    }
    setSites(next)
    dialog.current?.close()
  }
  function submit(event: React.FormEvent<HTMLFormElement>) {
    event.preventDefault()
    const values = new FormData(event.currentTarget)
    const name = String(values.get('name') ?? '').trim()
    const url = website(String(values.get('url') ?? ''))
    if (!name || !url) {
      setError('Enter a name and a valid HTTP or HTTPS address.')
      return
    }
    const next = sites.filter((_, i) => i !== editing)
    if (next.some((s) => s.url === url)) {
      setError('This address is already in your shortcuts.')
      return
    }
    next.splice(Number(values.get('position')), 0, { name, url })
    save(next)
  }
  return (
    <>
      <div id='sites' role='group' aria-label='Shortcuts'>
        {sites.map(({ name, url }, i) => {
          const brand = initialSites.find((item) => item.url === url)
          return (
            <div key={url} className='shortcut'>
              <a href={url} title={name} referrerPolicy='no-referrer'>
                <span className='glyph'>
                  {brand
                    ? <img src={'/raven/' + brand.name.toLowerCase() + '.svg'} alt='' />
                    : name.slice(0, 1).toUpperCase()}
                </span>
                <span className='caption'>{name}</span>
              </a>
              <button className='edit' title={'Edit ' + name} aria-label={'Edit ' + name}
                onClick={() => edit(i)}><RavenIcon name='edit' /></button>
            </div>
          )
        })}
        {sites.length < limit && (
          <div className='shortcut'>
            <button id='add' onClick={() => edit(sites.length)}>
              <span className='glyph'><RavenIcon name='plus' /></span>Add
            </button>
          </div>
        )}
      </div>
      <dialog id='editor' aria-labelledby='editor-title' ref={dialog} onClose={() => setEditing(-1)}>
        <form key={editing} autoComplete='off' onSubmit={submit}>
          <h2 id='editor-title'>{entry ? 'Edit shortcut' : 'Add shortcut'}</h2>
          <label>Name<input id='name' name='name' maxLength={48} required autoFocus
            defaultValue={entry?.name ?? ''} /></label>
          <label>Address<input id='url' name='url' maxLength={4096} required
            placeholder='example.com' spellCheck={false} defaultValue={entry?.url ?? ''} /></label>
          <label>Position<select id='position' name='position' defaultValue={editing}>
            {Array.from({ length: sites.length + (entry ? 0 : 1) }, (_, index) =>
              <option key={index} value={index}>{index + 1}</option>)}
          </select></label>
          <p className='error' role='alert'>{error}</p>
          <div className='actions'>
            {entry && <button id='remove' type='button'
              onClick={() => save(sites.filter((_, i) => i !== editing))}>Remove</button>}
            <button type='button' onClick={() => dialog.current?.close()}>Cancel</button>
            <button className='primary' type='submit'>Save</button>
          </div>
        </form>
      </dialog>
    </>
  )
}

const strokes: Record<string, string> = {
  community: 'M21 12a9 9 0 0 1-12 8.5L3 22l1.5-5A9 9 0 1 1 21 12ZM8 12h.1m3.9 0h.1m3.9 0h.1',
  settings: 'M15.5 12a3.5 3.5 0 1 1-7 0 3.5 3.5 0 1 1 7 0ZM10 2h4l.7 2.6 2.2 1.2 2.5-.7 2 3.6-1.8 2v2.6l1.8 2-2 3.6-2.5-.7-2.2 1.2L14 22h-4l-.7-2.6-2.2-1.2-2.5.7-2-3.6 1.8-2v-2.6l-1.8-2 2-3.6 2.5.7 2.2-1.2Z',
  private: 'M3 3l18 18M8 5.8c1.3-.5 2.6-.8 4-.8 4 0 7.4 2.7 10 7a21 21 0 0 1-3.2 4.2M5 8c-1.2 1.2-2.2 2.5-3 4 2.6 4.3 6 7 10 7 1.4 0 2.8-.3 4-.8M10 10a3 3 0 0 0 4 4',
  queue: 'M3 5h17M3 11h10M3 17h6m9-5v8m-4-4h8',
  plus: 'M12 3v18M3 12h18',
  edit: 'm4 16 12-12q1-1 2 0l2 2q1 1 0 2L8 20l-5 1Z M14 6l4 4',
  search: 'M17 10a7 7 0 1 1-14 0 7 7 0 1 1 14 0ZM15 15l6 6',
  history: 'M3 10a9 9 0 1 1 2 8M3 5v5h5m4-3v6l4 2',
  bookmarks: 'M5 21V5a2 2 0 0 1 2-2h10a2 2 0 0 1 2 2v16l-7-4.5Z',
  downloads: 'M3 16v4h18v-4M12 3v12m-5-5 5 5 5-5',
  tune: 'M3 7h9m5.5 0H21M3 17h3m5.5 0H21M17.5 7a2.75 2.75 0 1 1-5.5 0 2.75 2.75 0 1 1 5.5 0ZM11.5 17a2.75 2.75 0 1 1-5.5 0 2.75 2.75 0 1 1 5.5 0Z',
  image: 'M3 5h18v14H3zM3 16l5-5 5 5 4-4 4 4M15.5 8.5h.2',
  left: 'M15 5l-7 7 7 7',
  right: 'M9 5l7 7-7 7',
  guard: 'M12 2.5 20 6v5c0 5-3.9 8.5-8 10.5C7.9 19.5 4 16 4 11V6ZM8.2 11.6l2.55 2.55L16.3 8.6',
  news: 'M20 20H5a2 2 0 0 1-2-2V4h15v14a2 2 0 0 0 4 0V8h-4M7 8h7m-7 4h7m-7 4h4',
}

export function RavenIcon({ name }: { name: string }) {
  if (name === 'journal') {
    return (
      <svg viewBox='0 0 126 92' fill='none' aria-hidden='true'>
        <path fill='#aa97ee' d='m5 24 79-21 19 66-80 21z' />
        <path fill='#fcf8ff' d='m26 4 93 16-12 69-93-16z' />
        <path fill='#735ac6' d='m33 16 33 6-6 34-33-6z' />
        <path fill='#e6ddff' d='m27 50 14-14 8 9 14-7-3 18z' />
        <circle cx='54' cy='29' r='4.4' fill='#ffdaac' />
        <path stroke='#443374' strokeWidth='3.6' d='m74 26 33 6M72 36l33 6M70 46l24 4M26 60l76 13' />
        <path fill='#ffdaa9' d='m12 1 2.8 8.2L23 12l-8.2 2.8L12 23l-2.8-8.2L1 12l8.2-2.8z' />
      </svg>
    )
  }
  return (
    <svg className={'raven-icon raven-icon-' + name} width='20' height='20'
      viewBox='0 0 24 24' fill='none' stroke='currentColor' strokeWidth='1.75'
      strokeLinecap='round' strokeLinejoin='round' aria-hidden='true'>
      <path fill='none' stroke='currentColor' d={strokes[name]} />
    </svg>
  )
}

function WallpaperPicker({ onCustomize }: { onCustomize: () => void }) {
  const customizable = useBackgroundState((s) => s.backgroundsCustomizable)
  const collection = useBackgroundState((s) => s.braveBackgrounds)
  const background = useCurrentBackground()
  const actions = useBackgroundActions()
  const index = background?.type === 'brave'
    ? collection.findIndex((item) => item.imageUrl === background.imageUrl)
    : -1
  function adjacent(step: 1 | -1) {
    if (!customizable || collection.length < 2) return null
    const n = collection.length
    const value = collection[(index < 0 ? (step === 1 ? 0 : n - 1) : (index + step + n) % n)].imageUrl
    return (
      <button id={step < 0 ? 'previous' : 'next'} title={ravenWallpaperName(value)}
        aria-label={ravenWallpaperName(value)}
        onClick={() => actions.selectBackground(SelectedBackgroundType.kBrave, value)}>
        <RavenIcon name={step < 0 ? 'left' : 'right'} />
      </button>
    )
  }
  return (
    <div id='scenes' className='raven-gallery' role='group' aria-label='Wallpaper'>
      {adjacent(-1)}
      <button id='customize' className='raven-customize'
        title='Customize Raven' aria-label='Customize Raven' onClick={onCustomize}>
        <RavenIcon name='tune' />
        <span aria-live='polite'>
          {index >= 0 ? ravenWallpaperName(collection[index].imageUrl) : 'Customize'}
        </span>
      </button>
      {adjacent(1)}
    </div>
  )
}
