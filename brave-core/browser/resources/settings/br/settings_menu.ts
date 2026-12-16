/* Copyright (c) 2020 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

import {injectStyle} from '//resources/brave/lit_overriding.js'
import {css} from '//resources/lit/v3_0/lit.rollup.js'

import {SettingsMenuElement} from '../settings_menu/settings_menu.js'
import 'chrome://resources/brave/leo.bundle.js'

injectStyle(SettingsMenuElement, css`
  :host {
    display: block;
    box-sizing: border-box;
    padding: 11px;
    color: var(--rv-ink);
    --rv-row-height: 40px;
    --rv-divider-gap: 15px;
    --rv-row-gap: 2px;
    --rv-icon: 19px;
  }

  #menu {
    display: flex;
    flex-direction: column;
    min-width: 0;
    gap: var(--rv-row-gap);
    color: inherit;
  }

  #menu .menu-separator,
  #menu a[href][hidden] {
    display: none;
  }

  #menu a[href]:not([hidden]) {
    --iron-icon-fill-color: currentColor;
    --iron-icon-height: var(--rv-icon);
    --iron-icon-width: var(--rv-icon);
    --leo-icon-size: var(--rv-icon);
    --leo-icon-color: currentColor;
    display: flex;
    align-items: center;
    position: relative;
    flex: none;
    gap: 13px;
    min-height: var(--rv-row-height);
    box-sizing: border-box;
    padding: 6px 13px;
    margin: 0;
    overflow: visible;
    border-radius: 11px;
    text-decoration: none;
    color: color-mix(in srgb, var(--rv-ink) 82%, var(--rv-faint));
    font: 490 13.5px/1.36 'Segoe UI Variable Text', 'Segoe UI', sans-serif;
    transition: background-color 120ms ease, color 120ms ease;
  }

  #menu a[href] :is(cr-icon, leo-icon),
  #menu .brave-about-graphic {
    display: inline-flex;
    align-items: center;
    justify-content: center;
    margin: 0;
    width: var(--rv-icon);
    height: var(--rv-icon);
    flex: 0 0 var(--rv-icon);
    color: var(--rv-faint);
    pointer-events: none;
  }

  #menu a[href] cr-ripple {
    border-radius: inherit;
    overflow: hidden;
  }

  #menu .menu-label,
  #menu .brave-about-meta {
    min-width: 0;
    white-space: normal;
    overflow-wrap: anywhere;
    opacity: 1;
    pointer-events: none;
  }

  #menu a[href]:not([hidden]):hover {
    background: var(--rv-hover);
    color: var(--rv-ink);
  }

  #menu a[href]:not([hidden]):is([selected], .selected, [aria-current=page]) {
    background: linear-gradient(108deg, var(--rv-select),
        color-mix(in srgb, var(--rv-select) 56%, var(--rv-side)));
    color: var(--rv-accent);
    font-weight: 630;
  }

  #menu a[href]:is([selected], .selected, [aria-current=page], :hover) :is(cr-icon, leo-icon) {
    color: inherit;
  }

  #menu a[href]:is([selected], .selected, [aria-current=page])::after {
    content: '';
    position: absolute;
    inset-inline-start: 0;
    top: calc(50% - 8px);
    height: 16px;
    width: 3px;
    border-radius: 4px;
    background: var(--rv-accent);
  }

  #menu a[href]:not([hidden]):focus-visible {
    outline: 2px solid var(--rv-accent);
    outline-offset: -2px;
    z-index: 1;
  }

  /* Keep real menu links adjacent for native arrow navigation. Draw the
     separators on visible items so disabled features leave no empty groups. */
  #menu a[href]:not([hidden]):is(#shields, #search, #accessibility, #about-menu) {
    margin-block-start: var(--rv-divider-gap);
  }

  #menu a[href]:not([hidden]):is(#shields, #search, #accessibility, #about-menu)::before {
    content: '';
    position: absolute;
    pointer-events: none;
    inset-inline: 13px;
    inset-block-start: calc((var(--rv-divider-gap) + var(--rv-row-gap)) / -2);
    height: 1px;
    background: var(--rv-line);
  }

  #menu #about-menu[href]:not([hidden]) {
    min-height: calc(var(--rv-row-height) + 9px);
  }

  #menu .brave-about-meta {
    display: flex;
    flex-direction: column;
    gap: 1px;
  }

  #menu .brave-about-menu-version {
    font-size: 11px;
    font-weight: 450;
    color: var(--rv-faint);
    font-variant-numeric: tabular-nums;
    letter-spacing: .15px;
  }

  @media (max-height: 815px) {
    :host {
      --rv-row-height: 35px;
      --rv-divider-gap: 11px;
      --rv-icon: 18px;
      padding: 9px;
    }
  }

  @media (max-height: 685px) {
    :host {
      --rv-row-height: 33px;
      --rv-divider-gap: 9px;
      --rv-row-gap: 1px;
    }
  }

  /* Retain localized accessible names. Hover and keyboard focus restore
     the labels without shrinking the settings cards or moving their icons. */
  @media (min-width: 661px) and (max-width: 908px) {
    :host(#leftMenu) {
      padding-inline: 7px;
    }
    :host(#leftMenu) #menu a[href]:not([hidden]) {
      padding-inline: 12px;
    }
    :host(#leftMenu:not(:hover):not(:focus-within)) #menu :is(.menu-label, .brave-about-meta) {
      position: absolute;
      width: 1px;
      height: 1px;
      overflow: hidden;
      clip-path: inset(50%);
      white-space: nowrap;
    }
    :host(#leftMenu:not(:hover):not(:focus-within)) #menu a[href]:not([hidden]) {
      gap: 0;
    }
  }

  @media (prefers-reduced-motion: reduce) {
    #menu a[href]:not([hidden]) { transition: none; }
  }

  @media (forced-colors: active) {
    #menu a[href]:not([hidden]):is([selected], .selected, [aria-current=page]) {
      forced-color-adjust: none;
      color: HighlightText;
      background: Highlight;
    }
    #menu a[href]:not([hidden]):focus-visible { outline-color: Highlight; }
  }
`)

// Raven category strip
const ravenMenu = document.querySelector('settings-ui')?.shadowRoot
    ?.querySelector('settings-menu')
if (ravenMenu instanceof SettingsMenuElement) {
  ravenMenu.shadowRoot.adoptedStyleSheets =
      SettingsMenuElement.elementStyles.map(
          s => s instanceof CSSStyleSheet ? s : s.styleSheet!)
}

// Raven's 24-unit line icons. Names are WebUI inputs, including variants
// used by the Chromium and Raven templates for the same control.
const ravenShapes: Array<[string, string]> = [
  // Primary navigation. About retains its current-channel Raven mark.
  ['rocket', 'M2 11.25 21.5 3 16 21 10.25 14.5Z M10.25 14.5 21.5 3 M10.25 14.5 9 20 13 17.75'],
  ['product-origin', 'M12 2 21 7.25V16.75L12 22 3 16.75V7.25Z M3 7.25 12 12.5 21 7.25 M12 12.5V22 M7.5 9.75 16.5 4.75'],
  ['palette appearance', 'M3 4.5 9 3 12.5 16.5A3.25 3.25 0 0 1 6.2 18.1Z M11 9 16.5 4 21 8.5 12 19 M16 15H21V20.5H10 M9.3 17.3H9.4'],
  ['window-content web', 'M3 4H17L21 8V20H3Z M3 9H21 M9 9V20 M12.5 13H17.5 M12.5 16H15'],
  ['shield-done shield-done-filled shield gshield', 'M12 2.25 18.75 4.5 20.5 6.25V10.25C20.5 15.5 17.25 19.1 12 21.75C6.75 19.1 3.5 15.5 3.5 10.25V6.25L5.25 4.5Z M12 2.25V21.75 M3.5 11 12 5.75 M4.9 15.5 12 11 M7.7 19 12 16.25'],
  ['security lock', 'M4.5 10H19.5V18L16.5 21H7.5L4.5 18Z M7.5 10V7A4.5 4.5 0 0 1 16.5 7V10 M12 14V17'],
  ['product-brave-wallet wallet', 'M3 7 16.5 3 18 7 M3 7H19V11 M19 17V20H5L3 18V7 M21 11H15L12.5 14 15 17H21Z'],
  ['product-brave-leo insight-spark', 'M11 2.5 14 9 20.5 12 14 15 11 21.5 8 15 1.5 12 8 9Z M11 2.5V12L8 15 M19 2V7 M16.5 4.5H21.5'],
  ['product-sync sync', 'M3 11A9 9 0 0 1 19 6.5L21 9 M21 4V9H16 M21 13A9 9 0 0 1 5 17.5L3 15 M3 20V15H8'],
  ['search', 'M18 10.5A7.5 7.5 0 1 1 3 10.5 7.5 7.5 0 0 1 18 10.5Z M16 16 21 21 M7 10.5A3.5 3.5 0 0 1 10.5 7'],
  ['browser-extensions chrome-extension apps', 'M3 3H10V10H3Z M17.5 2 22 6.5 17.5 11 13 6.5Z M3 14H10V21H3Z M14 14H21V18L18 21H14Z'],
  ['password-manager fact-check', 'M19 7V5H5L3 7V19H13 M6.5 9H13 M6.5 13H10 M12 17 19.5 9.5 22 12 14.5 19.5 11 20.5Z'],
  ['translate language product-translate', 'M2 5H14 M8 2.5V5 M12 5Q10 13 3 16 M5 8Q7 12 11 14 M11 21 16.5 9 22 21 M13 17H20'],
  ['download file-download', 'M12 3V15 M6.5 9.5 12 15 17.5 9.5 M3 15V18L6 21H18L21 18V15'],
  ['accessibility', 'M14.5 5A2.5 2.5 0 1 1 9.5 5 2.5 2.5 0 1 1 14.5 5Z M2.5 8 10 10H14L21.5 8 M10 10V14L6 21.5 M14 10V14L18 21.5'],
  ['build cpu-chip performance developer-board', 'M5 5H16L19 8V19H5Z M9 9H15V15H9Z M9 2V5 M14 2V5 M9 19V22 M14 19V22 M2 9H5 M2 15H5 M19 10H22 M19 15H22'],
  ['restart-alt backward undo', 'M4 4V10H10 M4 10A8.5 8.5 0 1 1 5 17 M12.5 7.5V12L16 14'],
  ['home', 'M2 11 12 2.5 22 11 M5 9V20.5H10V14H14V20.5H19V9'],
  ['person user account-circle account-circle-filled personal-recommendations', 'M16 7A4 4 0 1 1 8 7 4 4 0 0 1 16 7Z M4 20.5V18L8 14.5H16L20 18V20.5Z'],
  ['button-magic pen-spark', 'M3 18 14 7 17 10 6 21Z M10 11 13 14 M18.5 2V6 M16.5 4H20.5 M6 4V8 M4 6H8 M19 15V19 M17 17H21'],
  ['web-asset default-browser', 'M21 12V7L18 4H3V19H11 M3 9H21 M14 16.5 17 19.5 22 13.5'],
  ['power-settings-new', 'M12 2.5V12 M7 5.5A8.5 8.5 0 1 0 17 5.5'],
  ['settings-filled settings tune page-info', 'M3 6H8 M12 6H21 M3 12H14 M18 12H21 M3 18H6 M10 18H21 M8 4H12V8H8Z M14 10H18V14H14Z M6 16H10V20H6Z'],

  // Details, permission rows and the Controls and Privacy subpages.
  ['lock-open', 'M4.5 10H19.5V18L16.5 21H7.5L4.5 18Z M7.5 10V7A4.5 4.5 0 0 1 16 5 M12 14V17'],
  ['history', 'M3 4V10H9 M3 10A9 9 0 1 1 4.5 17 M12 7V12L8.5 15'],
  ['cookie', 'M21 12A9 9 0 1 1 12 3Q11 7 16 8 16 12 21 12Z M7.5 10H8 M10.5 16H11 M14 13H14.5 M17 3H17.5 M20 7H20.5'],
  ['incognito incognito-unfilled incognito-circle-filled', 'M3 11H21 M6 11 9 4 12 5 15 4 18 11 M10 17A3 3 0 1 1 4 17 3 3 0 1 1 10 17Z M20 17A3 3 0 1 1 14 17 3 3 0 1 1 20 17Z M10 17Q12 15 14 17'],
  ['location-on', 'M19 10Q19 15 12 22 5 15 5 10A7 7 0 0 1 19 10Z M14.5 10A2.5 2.5 0 1 1 9.5 10 2.5 2.5 0 0 1 14.5 10Z'],
  ['videocam video-camera', 'M3 5H13L15 7V19H5L3 17Z M15 10 21 6V18L15 14Z'],
  ['mic microphone', 'M9 5.5A3 3 0 0 1 15 5.5V11.5A3 3 0 0 1 9 11.5Z M5 10V11A7 7 0 0 0 19 11V10 M12 18V21.5 M9 21.5H15'],
  ['notifications notification', 'M3 17 6 13V9A6 6 0 0 1 18 9V13L21 17Z M9.5 20Q12 23 14.5 20'],
  ['sensors motion-sensor', 'M14 12A2 2 0 1 1 10 12 2 2 0 1 1 14 12Z M7.5 7.5Q3 12 7.5 16.5 M16.5 7.5Q21 12 16.5 16.5 M5 4.5Q-2 12 5 19.5 M19 4.5Q26 12 19 19.5'],
  ['code', 'M7 6 2 12 7 18 M17 6 22 12 17 18 M14 3 10 21'],
  ['imagesmode image background-replace', 'M3 4H18L21 7V20H3Z M3 17 8 12 12 16 16 11 21 16 M9.5 8.5H10'],
  ['content-paste copy', 'M8 8H18L21 11V21H8Z M4 16H3V3H15V5 M11.5 13H17 M11.5 16.5H15'],
  ['credit-card', 'M3 5H18L21 8V19H3Z M3 10H21 M6 15H10'],
  ['volume-up volume-on', 'M2 9H6L11 4V20L6 15H2Z M15 8Q19 12 15 16 M18 5Q25 12 18 19'],
  ['font-download font-size', 'M2 20 8 4 14 20 M4.5 14H11.5 M16 9H22 M19 9V20 M16 20H22'],
  ['zoom-in search-zoom-in', 'M18 10.5A7.5 7.5 0 1 1 3 10.5 7.5 7.5 0 1 1 18 10.5Z M16 16 21 21 M7 10.5H14 M10.5 7V14'],
  ['desktop-windows computer', 'M3 4H18L21 7V16H3Z M12 16V20 M7 20H17'],
  ['devices', 'M11 17H2V4H18V8 M6 20H11 M14 10H22V21H14Z M17.5 18H18.5'],
  ['smartphone', 'M6 2H15L18 5V22H6Z M10.5 18H13.5'],
  ['picture-in-picture', 'M3 4H18L21 7V20H3Z M12 11H18V17H12Z'],
  ['select-window windows-open', 'M3 3H17V7 M3 3V17H7 M7 7H18L21 10V21H7Z M7 12H21'],
  ['fullscreen fullscreen-on', 'M3 9V3H9 M15 3H21V9 M21 15V21H15 M9 21H3V15'],
  ['database', 'M20 6C20 10 4 10 4 6S20 2 20 6Z M4 6V18C4 22 20 22 20 18V6 M4 12C4 16 20 16 20 12'],
  ['domain work', 'M2 21H22 M5 21V3H13V21 M13 10H19V21 M8.5 7H9.5 M8.5 11H9.5 M8.5 15H9.5 M16 14H16.5 M16 17H16.5'],
  ['id-card account-box', 'M3 5H18L21 8V19H3Z M11 10A2 2 0 1 1 7 10 2 2 0 1 1 11 10Z M6 16Q9 12 12 16 M15 10H18 M15 14H17'],
  ['globe', 'M21 12A9 9 0 1 1 3 12 9 9 0 1 1 21 12Z M12 3Q4 12 12 21 20 12 12 3Z M3 12H21'],
  ['mail-filled', 'M3 5H21V19H3Z M3 6 12 13 21 6'],
  ['bluetooth bluetooth-searching', 'M5 6 17 17 11 22V2L17 7 5 18'],
  ['file-save drive-pdf file', 'M5 2H14L19 7V22H5Z M14 2V8H19 M8.5 13H15.5 M8.5 17H13'],
  ['print', 'M6 8V3H18V8 M6 17H3V8H19L21 10V17H18 M6 14H18V21H6Z M17.5 11H18'],
  ['speed', 'M4 19A9.5 9.5 0 1 1 20 19Z M12 15 17 9 M6 12H7 M12 7V8'],
  ['bar-chart', 'M4 20V12H8V20 M10 20V4H14V20 M16 20V8H20V20 M2 20H22'],
  ['filter-list filter', 'M2 5H22 M5 12H19 M8 19H16'],
  ['lightbulb lightbulb-2 lightbulb-tips idea', 'M9 17V15C2 9 6 2.5 12 2.5S22 9 15 15V17Z M10 21H14 M12 17V11L14 9'],

  // Shared actions within Settings. Status variants keep their semantics.
  ['open-in-new launch', 'M13 3H21V11 M21 3 10 14 M8 5H3V18L6 21H19V16'],
  ['refresh', 'M20 4V10H14 M20 10A8.5 8.5 0 1 0 19 17'],
  ['edit-pencil edit-filled edit-square edit', 'M4 15 16.5 2.5 21.5 7.5 9 20 3 21Z M13 6 18 11 M13 21H21'],
  ['trash delete', 'M3 6H21 M5.5 6 7 21H17L18.5 6 M9 6V3H15V6 M10 10V17 M14 10V17'],
  ['add plus-add', 'M4 12H20 M12 4V20'],
  ['clear close', 'M5 5 19 19 M5 19 19 5'],
  ['check', 'M3.5 12 9 17.5 20.5 6'],
  ['check-circle check-circle-outline', 'M21 12A9 9 0 1 1 3 12 9 9 0 1 1 21 12Z M8 12 11 15 16.5 9.5'],
  ['info info-filled', 'M21 12A9 9 0 1 1 3 12 9 9 0 1 1 21 12Z M10.5 11H12V16.5H13.5 M12 7.5V7.6'],
  ['help', 'M21 12A9 9 0 1 1 3 12 9 9 0 1 1 21 12Z M9 9C9 5 15 5 15 9 15 12 12 11 12 14 M12 17V17.1'],
  ['warning warning-triangle-filled warning-triangle-outline', 'M12 3 22 20H2Z M12 9V13 M12 17V17.1'],
  ['error-filled warning-circle-outline', 'M21 12A9 9 0 1 1 3 12 9 9 0 1 1 21 12Z M12 7.5V13 M12 16.5V16.6'],
  ['block', 'M21 12A9 9 0 1 1 3 12 9 9 0 1 1 21 12Z M5.75 5.75 18.25 18.25'],
]

const ravenPaths = new Map<string, string>()
for (const [names, path] of ravenShapes) {
  for (const name of names.split(' ')) ravenPaths.set(name, path)
}

function ravenPathFor(icon: string): string | undefined {
  // privacy:web-asset denotes protected content, settings:web-asset the
  // default browser shortcut. Keep the two roles distinct.
  const name = icon.replace(/-old$/, '').replace(/^privacy:web-asset/, 'lock')
      .replace(/^(?:cr|settings|privacy)(?:20)?:/, '')
  const path = ravenPaths.get(name)
  if (path) return path
  // Never substitute an enabled permission glyph for a blocked one.
  if (name.endsWith('-off') || name.endsWith('-disabled') || name === 'hide-image') {
    const base = name === 'hide-image' ? 'image' : name.replace(/-(?:off|disabled)$/, '')
    const enabled = ravenPaths.get(base === 'location' ? 'location-on' :
        base === 'volume' ? 'volume-up' : base)
    if (enabled) return enabled + ' M2.5 2.5 21.5 21.5'
  }
  return undefined
}

type RavenIconHost = HTMLElement & {icon: string}
function drawRavenSettingsIcon(host: RavenIconHost): boolean {
  const root = host.shadowRoot
  if (!root) return false
  const path = ravenPathFor(host.icon)
  if (!path) {
    root.querySelector('svg[class~="raven-settings-icon"]')?.remove()
    return false
  }
  const ns = 'http://www.w3.org/2000/svg'
  const svg = document.createElementNS(ns, 'svg')
  svg.classList.add('raven-settings-icon')
  svg.setAttribute('aria-hidden', 'true')
  svg.setAttribute('focusable', 'false')
  svg.setAttribute('viewBox', '0 0 24 24')
  svg.setAttribute('width', '100%')
  svg.setAttribute('height', '100%')
  svg.setAttribute('fill', 'none')
  svg.setAttribute('stroke', 'currentColor')
  svg.setAttribute('stroke-width', '1.75')
  svg.setAttribute('stroke-linecap', 'round')
  svg.setAttribute('stroke-linejoin', 'round')
  svg.style.color = 'var(--iron-icon-fill-color, currentColor)'
  svg.style.pointerEvents = 'none'
  const outline = document.createElementNS(ns, 'path')
  outline.setAttribute('d', path)
  svg.append(outline)
  for (const old of root.querySelectorAll('svg, leo-icon')) old.remove()
  root.prepend(svg)
  return true
}

// Use the existing cr-icon update hook in this WebUI only. Lit keeps its
// native elements, sizing, accessible labels, clicks and reactive icon swaps.
// No remote assets, data URLs, HTML sinks or observers are required.
function installRavenSettingsIcons() {
  const iconClass = customElements.get('cr-icon')
  if (!iconClass) return
  const proto = iconClass.prototype as {
    updateIcon_(this: RavenIconHost): void
  }
  const original = proto.updateIcon_
  proto.updateIcon_ = function(this: RavenIconHost) {
    if (!drawRavenSettingsIcon(this)) original.call(this)
  }

  // Some bundles upgrade settings-ui before the settings overrides run.
  // Refresh any icons already stamped once, including nested shadow trees.
  function refresh(root: ShadowRoot) {
    for (const child of root.querySelectorAll('*')) {
      if (child.localName === 'cr-icon') {
        drawRavenSettingsIcon(child as RavenIconHost)
      } else if (child.shadowRoot) {
        refresh(child.shadowRoot)
      }
    }
  }
  const root = document.querySelector('settings-ui')?.shadowRoot
  if (root) refresh(root)
}

installRavenSettingsIcons()
