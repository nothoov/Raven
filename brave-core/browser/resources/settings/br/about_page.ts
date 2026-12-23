/* Copyright (c) 2020 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

import { injectStyle } from '//resources/brave/lit_overriding.js'
import { css } from '//resources/lit/v3_0/lit.rollup.js'
import type { PropertyValues } from '//resources/lit/v3_0/lit.rollup.js'

import { SettingsAboutPageElement } from '../about_page/about_page.js'
import { sendWithPromise } from 'chrome://resources/js/cr.js'
import { addWebUiListener, removeWebUiListener } from 'chrome://resources/js/cr.js'
// Raven release about begin
// The browser process owns checks and installs. A single local-state listener
// updates each About page, including when another window starts a check.
const ravenReleaseCopy = {
  en: {
    check: 'Check again', checking: 'Checking for updates…', current: 'Raven is up to date.',
    disabled: 'Automatic update checks are disabled for this session.',
    failedCheck: 'Unable to check for updates. Raven will retry automatically.',
    unverified: 'Raven could not verify this update. No changes were made.',
    manual: '$1 is available.', download: 'Download for Windows',
    ready: '$1 is ready. Restart to finish updating.', restart: 'Restart now',
    failed: 'Could not update to $1.', retry: 'Retry',
    skipped: 'You skipped $1.', resume: 'Update now',
    downloading: 'Downloading $1…', skip: 'Skip this version',
    installing: 'Installing $1…', preparing: 'Preparing $1…',
  },
  de: {
    check: 'Erneut prüfen', checking: 'Updates werden gesucht…', current: 'Raven ist aktuell.',
    disabled: 'Automatische Updateprüfungen sind in dieser Sitzung deaktiviert.',
    failedCheck: 'Updates konnten nicht gesucht werden. Raven versucht es später erneut.',
    unverified: 'Raven konnte das Update nicht verifizieren. Es wurde nichts geändert.',
    manual: '$1 ist verfügbar.', download: 'Für Windows herunterladen',
    ready: '$1 ist bereit. Zum Abschließen neu starten.', restart: 'Jetzt neu starten',
    failed: 'Update auf $1 fehlgeschlagen.', retry: 'Erneut versuchen',
    skipped: '$1 wurde übersprungen.', resume: 'Jetzt aktualisieren',
    downloading: '$1 wird heruntergeladen…', skip: 'Diese Version überspringen',
    installing: '$1 wird installiert…', preparing: '$1 wird vorbereitet…',
  },
  es: {
    check: 'Volver a buscar', checking: 'Buscando actualizaciones…', current: 'Raven está actualizado.',
    disabled: 'Las comprobaciones automáticas están desactivadas en esta sesión.',
    failedCheck: 'No se pudieron buscar actualizaciones. Raven volverá a intentarlo.',
    unverified: 'Raven no pudo verificar la actualización. No se realizaron cambios.',
    manual: '$1 está disponible.', download: 'Descargar para Windows',
    ready: '$1 está listo. Reinicia para terminar la actualización.', restart: 'Reiniciar ahora',
    failed: 'No se pudo actualizar a $1.', retry: 'Reintentar',
    skipped: 'Omitiste $1.', resume: 'Actualizar ahora',
    downloading: 'Descargando $1…', skip: 'Omitir esta versión',
    installing: 'Instalando $1…', preparing: 'Preparando $1…',
  },
  fr: {
    check: 'Vérifier à nouveau', checking: 'Recherche de mises à jour…', current: 'Raven est à jour.',
    disabled: 'La recherche automatique des mises à jour est désactivée pour cette session.',
    failedCheck: 'Impossible de rechercher les mises à jour. Raven réessaiera automatiquement.',
    unverified: 'Raven n’a pas pu vérifier cette mise à jour. Aucune modification effectuée.',
    manual: '$1 est disponible.', download: 'Télécharger pour Windows',
    ready: '$1 est prêt. Redémarrez pour terminer la mise à jour.', restart: 'Redémarrer',
    failed: 'Échec de la mise à jour vers $1.', retry: 'Réessayer',
    skipped: 'Vous avez ignoré $1.', resume: 'Mettre à jour',
    downloading: 'Téléchargement de $1…', skip: 'Ignorer cette version',
    installing: 'Installation de $1…', preparing: 'Préparation de $1…',
  },
  ar: {
    check: 'البحث مجددًا', checking: 'جارٍ البحث عن تحديثات…', current: 'لديك أحدث إصدار من Raven.',
    disabled: 'البحث التلقائي عن التحديثات معطّل في هذه الجلسة.',
    failedCheck: 'تعذّر البحث عن تحديثات. سيعيد Raven المحاولة تلقائيًا.',
    unverified: 'تعذّر التحقق من التحديث. لم يتم إجراء أي تغييرات.',
    manual: 'يتوفر $1.', download: 'تنزيل لنظام Windows',
    ready: '$1 جاهز. أعد التشغيل لإكمال التحديث.', restart: 'إعادة التشغيل الآن',
    failed: 'تعذّر التحديث إلى $1.', retry: 'إعادة المحاولة',
    skipped: 'تخطيت $1.', resume: 'التحديث الآن',
    downloading: 'جارٍ تنزيل $1…', skip: 'تخطي هذا الإصدار',
    installing: 'جارٍ تثبيت $1…', preparing: 'جارٍ تحضير $1…',
  },
}

const ravenReleaseLanguage = () => {
  const lang = document.documentElement.lang.toLowerCase().split('-')[0]
  return lang === 'ar' || lang === 'es' || lang === 'de' || lang === 'fr' ? lang : 'en'
}

const ravenRenderRelease = (host: HTMLElement, installed: string, result: string) => {
  const lang = ravenReleaseLanguage()
  const copy = ravenReleaseCopy[lang]
  // Keep the action separate from the live status read by assistive software.
  if (host.nextElementSibling?.id === 'raven-check-again') host.nextElementSibling.remove()
  const buttonFor = (text: string, command: string) => {
    const button = document.createElement('button')
    button.type = 'button'
    button.className = 'raven-update-action'
    button.textContent = text
    button.onclick = () => {
      chrome.send('ravenUpdateRequiringGesture', [command, result])
    }
    return button
  }
  const allowCheck = () => {
    const button = buttonFor(copy.check, 'check')
    button.id = 'raven-check-again'
    host.after(button)
  }
  if (result === 'disabled' || result === 'checking') {
    host.textContent = copy[result]
    return
  }
  if (result === 'current' || result === 'unverified') {
    host.textContent = copy[result]
    allowCheck()
    return
  }
  const valid = (s: string) =>
    /^(?:0|[1-9][0-9]{0,9})(?:\.(?:0|[1-9][0-9]{0,9})){2}$/.test(s) &&
    s.split('.').every(n => Number(n) <= 4294967295)
  const fields = result.split(':')
  const phase = fields.length === 2 ? fields[0] : 'manual'
  const version = fields.length === 2 ? (fields[1] ?? '') : result
  if (valid(installed) && valid(version)) {
    const previous = installed.split('.').map(Number)
    const next = version.split('.').map(Number)
    const diff = next.findIndex((n, i) => n !== previous[i])
    if (diff >= 0 && (next[diff] ?? 0) > (previous[diff] ?? 0)) {
      const product = 'Raven ' + version
      const label = lang === 'ar' ? '\u2066' + product + '\u2069' : product
      if (phase === 'manual') {
        const download = document.createElement('a')
        download.id = 'raven-download-release'
        download.target = '_blank'
        download.rel = 'noopener noreferrer'
        download.href = 'https://github.com/nothoov/Raven/releases/download/v' +
            version + '/Raven-' + version + '-Setup-x64.exe'
        download.textContent = copy.download
        host.replaceChildren(copy.manual.replace('$1', label) + ' ', download)
        allowCheck()
        return
      }
      const action = (message: string, text: string, command: string) => {
        host.replaceChildren(message.replace('$1', label) + ' ', buttonFor(text, command))
      }
      if (phase === 'ready') {
        action(copy.ready, copy.restart, 'restart')
        return
      }
      if (phase === 'failed' || phase === 'skipped') {
        action(copy[phase], phase === 'failed' ? copy.retry : copy.resume, 'resume')
        allowCheck()
        return
      }
      if (phase === 'downloading') {
        action(copy.downloading, copy.skip, 'skip')
        return
      }
      if (phase === 'installing' || phase === 'preparing') {
        host.textContent = copy[phase].replace('$1', label)
        return
      }
    }
  }
  host.textContent = copy.failedCheck
  allowCheck()
}

let ravenListener: ReturnType<typeof addWebUiListener> | undefined
const ravenReleaseStatus = async (host: HTMLElement, installed: string) => {
  host.setAttribute('role', 'status')
  const ref = new WeakRef(host)
  if (ravenListener) removeWebUiListener(ravenListener)
  let received = false
  ravenListener = addWebUiListener('raven-release-status', (status: string) => {
    received = true
    const element = ref.deref()
    if (element) ravenRenderRelease(element, installed, status)
  })
  let result: string
  try {
    result = await sendWithPromise<string>('getRavenReleaseStatus')
  } catch {
    result = 'unavailable'
  }
  if (!received) ravenRenderRelease(host, installed, result)
}
// Raven release about end

injectStyle(SettingsAboutPageElement, css`
  .cr-row.first {
    min-height: 170px;
    box-sizing: border-box;
    padding-inline: 30px;
    background:
      linear-gradient(90deg, rgba(14,14,34,.82), rgba(25,25,53,.35) 55%, transparent),
      url("chrome://settings/raven/dusk.png") 95% 26% / cover;
    color: white;
  }

  .product-title {
    font-size: 38px;
    letter-spacing: -.045em;
    font-weight: 650;
    text-shadow: 0 2px 12px #08091b55;
  }

  #productLogo {
    height: 48px;
    width: 48px;
    filter: drop-shadow(0 2px 10px #06071d33);
  }

  #release-notes {
    display: block;
    font-size: 15px;
    line-height: 24px;
    font-weight: 600;
    text-decoration: none;
    color: var(--cr-primary-text-color);
  }

  #release-notes:hover, #release-notes:focus-visible {
    color: var(--cr-link-color);
    text-decoration: underline;
  }

  .raven-update-action {
    background: #c1afff;
    color: #18112c;
    border: none;
    font: inherit;
    font-weight: 600;
    border-radius: 9px;
    padding: 7px 13px;
    cursor: pointer;
    margin-inline-start: 6px;
  }
  .raven-update-action:hover { background: #d4c8ff; }
  .raven-update-action:focus-visible { outline: 2px solid currentColor; outline-offset: 2px; }
  .raven-update-note {
    padding-block-start: 6px;
    font-size: 13px;
    color: var(--cr-secondary-text-color);
  }

  .raven-credits > summary {
    padding: 18px 20px;
    cursor: pointer;
    font-size: 14px;
    font-weight: 550;
    color: var(--cr-primary-text-color);
  }

  .raven-credits[open] > summary {
    border-bottom: 1px solid var(--cr-separator-color);
  }

  .raven-credits .info-sections {
    line-height: 1.65;
  }

  .raven-credits nav {
    display: flex;
    flex-wrap: wrap;
    gap: 8px 20px;
    margin-block-start: 10px;
  }

  .raven-credits a {
    text-decoration: underline;
    color: var(--cr-link-color);
  }

  .raven-guide {
    padding: 20px 24px;
    color: var(--cr-primary-text-color);
    background: light-dark(#f3efff, #232139);
    border-inline-start: 3px solid light-dark(#724bcc, #b49bff);
    line-height: 1.6;
  }
  .raven-guide h2 {
    font: 600 18px/1.3 "Segoe UI", sans-serif;
    margin: 0 0 8px;
  }
  .raven-guide p { margin: 0; }

  @media (forced-colors: active) {
    .cr-row.first { background: Canvas; color: CanvasText; }
  }
`)

const modifyAboutPage = (root: ShadowRoot) => {
  const guides: Record<string, [string, string]> = {
    reset: ['Before you reset', 'A reset can sign you out of sites and turn off extensions. Bookmarks, saved passwords and browsing history stay in Raven. To switch an extension back on, open Extensions from the Raven menu.'],
    performance: ['Manage memory and battery use', 'In Settings, open System to choose how quickly Memory Saver puts idle tabs to sleep. Add a site to the list of sites to keep active if you need it to stay loaded. Sleeping tabs reload when you return.'],
    search: ['Choose how you search', 'In Settings, open Search engine. You can change the regular and private search providers separately. Use Manage search engines and site search to edit shortcuts.'],
    privacy: ['Control what sites can use', 'Use the Guard button beside the address to adjust protection for one site. To change defaults, open Guard in Settings. Blocking cookies or scripts can affect sign-in and playback. Review site permissions under Privacy and security.'],
    filters: ['Custom filters', 'Use one rule per line. For example, example.org##.promo hides elements with the promo class on example.org. If a page stops working, remove the last rule, save and reload the page.'],
    extensions: ['Manage extensions', 'Open Extensions from the Raven menu. Turn off an extension to test a problem without removing it. Review its site access before turning it back on. Older extensions may be incompatible with this release.'],
    reader: ['Read an article', 'On supported articles, use the reading control in the address bar for a simpler view. Use it again to return to the original page.'],
    import: ['Bring your data to Raven', 'Close the source browser, open Import bookmarks and settings, then choose a profile. Select the data types you need. Repeat for each profile. You may need to sign in to websites again.'],
    downloads: ['Find saved files', 'Open Downloads with Ctrl+J. For media saved through Raven Audio, open Queue from Raven Home. Playback and saving depend on the format and site permissions.'],
    security: ['Site and download warnings', 'Check the site address and the source of a file before continuing. Leave a site if you do not recognize it. You can review site permissions under Privacy and security.'],
    support: ['Raven support', 'Use Get help with Raven to visit the community on Discord. Include the version number and the steps that led to the problem. Keep account details and other private information out of screenshots.'],
  }
  const showGuide = () => {
    root.querySelector('.raven-guide')?.remove()
    const topic = location.hash.match(/^#guide-([a-z]+)$/)?.[1]
    if (!topic || !Object.hasOwn(guides, topic)) return
    const section = document.createElement('section')
    section.className = 'raven-guide'
    const title = document.createElement('h2')
    const text = document.createElement('p')
    const guide = guides[topic]
    title.textContent = guide[0]
    text.textContent = guide[1]
    section.append(title, text)
    root.querySelector('.cr-row.first')?.after(section)
  }
  showGuide()
  window.addEventListener('hashchange', showGuide)
  const logo = root.querySelector<HTMLImageElement>('#productLogo')
  if (logo) {
    logo.removeAttribute('srcset')
    logo.src = 'chrome://settings/raven/mark.svg'
  }
  // Product release label. The linked diagnostics page retains engine build details.
  const version = root.querySelector<HTMLElement>('#updateStatusMessage ~ .secondary')
  const parts = version?.textContent?.match(/(\d+\.\d+(?:\.\d+)*)\D+(\d+\.\d+(?:\.\d+)*)(.*)/)
  if (version && parts && !root.querySelector('#release-notes')) {
    const link = document.createElement('a')
    link.id = 'release-notes'
    link.target = '_blank'
    link.rel = 'noopener noreferrer'
    link.href = 'chrome://version/'
    link.textContent = 'Raven ' + parts[1] + ' (Official Release) (64-bit)'
    const engine = document.createElement('div')
    engine.className = 'secondary'
    engine.textContent = 'Engine ' + parts[2]
    const updates = document.createElement('div')
    updates.className = 'raven-update-note'
    void ravenReleaseStatus(updates, parts[1] ?? '')
    version.replaceWith(link, engine, updates)
  }

  // Full unmodified attributions are linked separately from product credits.
  const info = root.querySelector<HTMLElement>('.info-sections')
  if (info && !info.closest('details')) {
    const credits = document.createElement('details')
    credits.className = 'raven-credits'
    const heading = document.createElement('summary')
    heading.textContent = 'Credits and licenses'
    const sections = info.querySelectorAll<HTMLElement>('.info-section')
    if (sections.length >= 2) {
      const credit = document.createElement('strong')
      credit.textContent = 'Copyright © 2026 Raven All rights reserved.'
      const summary = document.createElement('div')
      summary.textContent =
          'Raven includes open source software under the licenses listed below.'
      const links = document.createElement('nav')
      for (const [label, url] of [
        ['Mozilla Public License 2.0', 'https://www.mozilla.org/MPL/2.0/'],
        ['Raven MPL source', 'https://github.com/nothoov/Raven/tree/mpl-1.101.67'],
        ['Open source credits', 'chrome://credits/'],
        ['Original notices and source', 'chrome://version/#notices'],
      ] as const) {
        const link = document.createElement('a')
        link.href = url
        link.textContent = label
        link.target = '_blank'
        link.rel = 'noopener noreferrer'
        links.append(link)
      }
      sections[0].replaceChildren(credit, summary, links)
      sections[1].remove()
    }
    info.replaceWith(credits)
    credits.append(heading, info)
  }
}

// `firstUpdated` is `protected` on ReactiveElement, so reach it through an
// untyped view of the prototype to patch it from outside the class hierarchy.
const proto = SettingsAboutPageElement.prototype as unknown as {
  firstUpdated?: (changedProperties: PropertyValues) => void
}
const originalFirstUpdated = proto.firstUpdated
proto.firstUpdated = function(
    this: SettingsAboutPageElement, changedProperties: PropertyValues) {
  originalFirstUpdated?.call(this, changedProperties)
  if (this.shadowRoot) {
    modifyAboutPage(this.shadowRoot)
  }
}
