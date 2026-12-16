/* Copyright (c) 2020 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

import {injectStyle} from '//resources/brave/lit_overriding.js'
import {css} from '//resources/lit/v3_0/lit.rollup.js'
// Registers <leo-alertcenter>.
import 'chrome://resources/brave/leo.bundle.js'

import {SettingsUiElement} from '../settings_ui/settings_ui.js'
import {setGlobalScrollTarget, resetGlobalScrollTargetForTesting} from '../global_scroll_target_mixin.js';
import * as BraveOriginMojom from '../brave_origin_settings.mojom-webui.js';

// Expose BraveOriginHandler to window object for devtools console access
function initializeBraveOriginHandler() {
  const handler = BraveOriginMojom.BraveOriginSettingsHandler.getRemote();
  (window as unknown as {
    BraveOriginHandler: BraveOriginMojom.BraveOriginSettingsHandlerRemote
  }).BraveOriginHandler = handler;
}

// Initialize when DOM is ready
if (document.readyState === 'loading') {
  document.addEventListener('DOMContentLoaded', initializeBraveOriginHandler);
} else {
  initializeBraveOriginHandler();
}

// TODO: move throttle utility to a chrome://resources module
function throttle (callback: () => void, maxWaitTime: number = 30) {
  // Call on first invocation
  let shouldWait = false
  return function (this: unknown, ...args: []) {
    if (!shouldWait) {
      callback.apply(this, args)
      shouldWait = true
      setTimeout(function () {
        shouldWait = false
      }, maxWaitTime)
    }
  }
}

injectStyle(SettingsUiElement, css`
  /* Raven Settings. Align the category rail, main cards and persistent search. */
  :host {
    --rv-bg: #f3f3f8;
    --rv-sheet: #fff;
    --rv-side: #fdfdff;
    --rv-line: #28244316;
    --rv-faint: #686675;
    --rv-ink: #1b1a27;
    --rv-accent: #6342b1;
    --rv-select: #eee8ff;
    --rv-hover: #5443870e;
    --rv-shadow: 0 3px 7px #24194004, 0 11px 30px #24194009;
    --rv-content-width: 900px;
    --rv-nav-width: clamp(242px, 20vw, 272px);
    --rv-gap: clamp(12px, 2vw, 32px);
    --rv-inset: clamp(18px, 3.1vw, 54px);
    --rv-layout: calc(var(--rv-content-width) + var(--rv-nav-width) +
        var(--rv-gap) + 2 * var(--rv-inset) + 36px);
    --cr-toolbar-height: 78px;
    --cr-section-padding: clamp(18px, 2vw, 26px);
    --cr-section-min-height: 58px;
    --cr-section-vertical-margin: 20px;
    --cr-centered-card-max-width: var(--rv-content-width);
    --cr-centered-card-width-percentage: 1;
    --cr-focus-outline-color: var(--rv-accent);
    --cr-card-background-color: var(--rv-sheet);
    --cr-card-border-radius: 18px;
    --cr-card-shadow: inset 0 0 0 1px var(--rv-line), var(--rv-shadow);
    background: radial-gradient(ellipse 580px 420px at 15% -8%,
        color-mix(in srgb, var(--rv-accent) 9%, transparent), transparent),
        var(--rv-bg);
    color: var(--rv-ink);
    font-family: 'Segoe UI Variable Text', 'Segoe UI', sans-serif;
  }

  @media (prefers-color-scheme: dark) {
    :host {
      --rv-bg: #111117;
      --rv-sheet: #22222d;
      --rv-side: #1b1b25;
      --rv-line: #f0eaff15;
      --rv-faint: #b3b2c3;
      --rv-ink: #faf9ff;
      --rv-accent: #c1afff;
      --rv-select: #38304f;
      --rv-hover: #e7dfff0d;
      --rv-shadow: 0 3px 8px #0001, 0 16px 32px #05041224;
    }
  }

  #toolbar,
  #container {
    width: min(100%, var(--rv-layout));
    box-sizing: border-box;
    margin-inline: auto;
    padding-inline: var(--rv-inset);
  }

  #toolbar {
    --cr-toolbar-left-spacer-width: calc(var(--rv-nav-width) + var(--rv-gap) + 6px);
    --cr-toolbar-center-basis: var(--rv-content-width);
    --cr-toolbar-header-font-weight: 560;
    --cr-toolbar-field-width: 100%;
    --cr-toolbar-field-max-width: var(--rv-content-width);
    --cr-toolbar-search-field-input-text-color: var(--rv-ink);
    --cr-toolbar-search-field-input-caret-color: var(--rv-accent);
    --cr-toolbar-search-field-background: var(--rv-side);
    --cr-toolbar-icon-container-size: 30px;
    --leo-color-text-tertiary: var(--rv-faint);
    --leo-color-icon-default: var(--rv-faint);
    --leo-color-container-background: var(--rv-side);
    --leo-color-divider-subtle: transparent;
    --leo-radius-m: 16px;
    flex: none;
    color: var(--rv-ink);
    background: transparent;
    font-size: 11px;
  }

  #toolbar:not([narrow])::part(search-field) {
    box-sizing: border-box;
    height: 46px;
    padding: 0 12px;
    border: 1px solid var(--rv-line);
    border-radius: 16px;
    box-shadow: 0 3px 12px #15122b06;
    background: var(--rv-side);
  }

  #toolbar:not([narrow]):focus-within::part(search-field) {
    border-color: var(--rv-accent);
    outline: 3px solid color-mix(in srgb, var(--rv-accent) 18%, transparent);
    outline-offset: 0;
  }

  #toolbar::part(search-input) {
    color: var(--rv-ink);
    font: 450 14px/1.5 'Segoe UI Variable Text', 'Segoe UI', sans-serif;
  }

  .raven-wordmark {
    display: inline-flex;
    align-items: center;
    gap: 9px;
    color: var(--rv-ink);
    font-size: 22px;
    font-weight: 680;
    letter-spacing: -.7px;
    line-height: 1;
    user-select: none;
  }

  .raven-wordmark img {
    width: 36px;
    height: 36px;
  }

  .raven-wordmark::after {
    content: '';
    height: 22px;
    width: 1px;
    margin-inline: 5px 8px;
    background: var(--rv-line);
  }

  .cr-scrollable-top-shadow,
  #right {
    display: none;
  }

  #container {
    flex-direction: row;
    gap: var(--rv-gap);
    overflow: hidden;
    scrollbar-gutter: auto;
    min-height: 0;
    padding-bottom: 0;
  }

  #left {
    position: relative;
    flex: 0 0 var(--rv-nav-width);
    height: auto;
    min-height: 0;
    min-width: 0;
    box-sizing: border-box;
    padding-bottom: 18px;
    z-index: 1;
  }

  #left[hidden] { display: none; }

  #left #leftMenu {
    display: block;
    width: var(--rv-nav-width);
    max-height: 100%;
    overflow-y: auto;
    overflow-x: hidden;
    scroll-padding-block: 10px;
    overscroll-behavior: contain;
    scrollbar-width: thin;
    scrollbar-color: color-mix(in srgb, var(--rv-faint) 32%, transparent) transparent;
    border: 1px solid var(--rv-line);
    border-radius: 21px;
    background: linear-gradient(155deg,
        color-mix(in srgb, var(--rv-accent) 4%, var(--rv-side)),
        var(--rv-side) 46%);
    box-shadow: var(--rv-shadow);
  }

  #drawer {
    --cr-drawer-width: min(294px, 90vw);
    --cr-drawer-header-font-weight: 580;
    --cr-drawer-background-color: var(--rv-side);
    --cr-drawer-header-color: var(--rv-ink);
  }

  #drawer .raven-wordmark {
    font-size: 19px;
    margin-inline-end: 6px;
  }

  #main {
    flex: 1 1 0;
    min-width: 0;
    min-height: 0;
    margin: 0;
    box-sizing: border-box;
    padding: 0 12px 48px;
    overflow: auto;
    scrollbar-gutter: stable both-edges;
    scrollbar-width: thin;
    scroll-padding-top: 20px;
    scrollbar-color: color-mix(in srgb, var(--rv-faint) 45%, transparent) transparent;
  }

  @media (max-width: 1050px) {
    :host {
      --rv-inset: 16px;
      --rv-gap: 14px;
      --cr-section-padding: 17px;
      --cr-section-min-height: 54px;
    }
    #main { padding-inline: 5px; }
  }

  @media (max-width: 908px) {
    :host {
      --rv-nav-width: 62px;
      --rv-inset: 12px;
      --rv-gap: 10px;
      --cr-toolbar-height: 66px;
    }
    #toolbar {
      --cr-toolbar-left-spacer-width: auto;
      padding-inline: 0;
    }
    #left #leftMenu {
      border-radius: 17px;
      scrollbar-width: none;
    }
    #left #leftMenu:is(:hover, :focus-within) {
      width: 246px;
      scrollbar-width: thin;
      box-shadow: 0 16px 46px #0905113b, 0 2px 6px #0905111a;
    }
    #main { padding-inline: 3px; scrollbar-gutter: auto; }
  }

  @media (max-width: 660px) {
    #toolbar { font-size: 10px; }
    #toolbar .raven-wordmark { font-size: 19px; }
    #toolbar .raven-wordmark img { width: 28px; height: 28px; }
  }

  @media (max-width: 390px) {
    #toolbar .raven-wordmark { font-size: 0; gap: 0; }
    #toolbar .raven-wordmark::after { display: none; }
  }

  @media (forced-colors: active) {
    #left #leftMenu,
    #toolbar::part(search-field) {
      border: 1px solid CanvasText;
    }
  }
`)

function clearSettingsMenuHighlight(this: SettingsUiElement) {
  // Clear menu selection after scrolling away.
  // Chromium's menu is not persistant, so does not have
  // this issue.
  const container = this.shadowRoot.getElementById('container')
  if (!container) {
    console.error('Could not find #container in settings-ui module')
    return
  }
  const menu = this.shadowRoot.querySelector('settings-menu')
  if (!menu) {
    console.error('Could not find settings-menu in settings-ui module')
    return
  }
  let onScroll: ((event: Event) => void) | null = null
  function stopObservingScroll() {
    if (onScroll) {
      if (container) {
        container.removeEventListener('scroll', onScroll)
      }
      onScroll = null
    }
  }
  // @ts-expect-error
  window.addEventListener('showing-section', ({ detail: section }) => {
    // Currently showing or about to scroll to `section`. If we're getting
    // further away from section top then section is no longer 'selected'.
    // TODO(petemill): If this wasn't a chromium module, we'd simply add a
    // handler for scrolling away, or have the menu change selection as we
    // scroll.
    stopObservingScroll()
    function calcDistance() {
      const sectionScrollTop = section.offsetTop
      const currentScrollTop = container?.scrollTop || 0
      return Math.abs(sectionScrollTop - currentScrollTop)
    }
    let distance = calcDistance()
    onScroll = throttle(() => {
      const latestDistance = calcDistance()
      if (latestDistance > distance) {
        if (menu) {
          (menu as unknown as {
            setSelectedPath_(path: string): void
          }).setSelectedPath_('')
        }
        stopObservingScroll()
      } else {
        distance = latestDistance
      }
    }, 100)
    container.addEventListener('scroll', onScroll)
  })
}

// In Brave we scroll the settings-main element, not the container.
function useMainAsScrollTarget(this: SettingsUiElement) {
  // Note: We abuse resetGlobalScrollTargetForTesting() to clear the global
  // scroll target, as the promise it uses can only be resolved once.
  resetGlobalScrollTargetForTesting()
  setGlobalScrollTarget(this.$.main)
}

// Raven Settings toolbar
function mountRavenWordmark(ui: SettingsUiElement) {
  const {toolbar, drawer, leftMenu} = ui.$
  if (!toolbar || toolbar.querySelector('[slot="product-logo"]')) return

  // Retain the native localized page title, search field and drawer controls.
  const brand = document.createElement('span')
  brand.className = 'raven-wordmark'
  brand.slot = 'product-logo'
  brand.dir = 'ltr'
  const image = document.createElement('img')
  image.src = 'chrome://theme/current-channel-logo@2x'
  image.width = image.height = 36
  image.alt = ''
  brand.append(image, 'Raven')
  toolbar.prepend(brand)
  const drawerBrand = brand.cloneNode(true) as HTMLElement
  drawerBrand.slot = 'header-icon'
  drawer.prepend(drawerBrand)
  toolbar.setAttribute('disable-right-content-grow', '')
  toolbar.narrowThreshold = 660

  // At phone widths use the native modal drawer, including its Escape and
  // focus handling. At intermediate widths the same navigation list expands
  // over the content when a keyboard or pointer enters the compact rail.
  Object.assign(ui, {
    getLeftMenuHidden_: () => toolbar.narrow,
    getLeftMenuCollapsed_: () => false,
  })
  ui.requestUpdate()

  const menu = leftMenu.$.menu
  menu.setAttribute('aria-orientation', 'vertical')
  function revealCurrent() {
    if (toolbar.narrow) return
    const active = menu.querySelector<HTMLElement>(
        '[role=menuitem][selected]:not([hidden])')
    active?.scrollIntoView({block: 'nearest', inline: 'nearest'})
  }
  menu.addEventListener('iron-select', () => requestAnimationFrame(revealCurrent))
  toolbar.addEventListener('narrow-changed', () => requestAnimationFrame(revealCurrent))
  requestAnimationFrame(revealCurrent)
}

function addAlertCenter(this: SettingsUiElement) {
  mountRavenWordmark(this)
  // Not a lit_mangler, as upstream's template holds a nested template in an
  // attribute value, which can't be round-tripped. Lit only manages the nodes
  // between its own markers, so this one is left alone by renders.
  const alertCenter = document.createElement('leo-alertcenter')
  alertCenter.style.position = 'fixed'
  alertCenter.style.zIndex = '1'
  this.shadowRoot.prepend(alertCenter)
}

const connectedCallback = SettingsUiElement.prototype.connectedCallback
SettingsUiElement.prototype.connectedCallback = function() {
  connectedCallback.call(this)
  useMainAsScrollTarget.call(this)
}

const firstUpdated = SettingsUiElement.prototype.firstUpdated
SettingsUiElement.prototype.firstUpdated = function() {
  firstUpdated.call(this)
  addAlertCenter.call(this)
  clearSettingsMenuHighlight.call(this)
}

// <settings-ui> is in settings.html, so upstream's define() upgrades and
// renders it before the overrides above are installed. Apply them to it.
const settingsUi = document.querySelector('settings-ui')
if (settingsUi instanceof SettingsUiElement) {
  settingsUi.shadowRoot.adoptedStyleSheets =
      SettingsUiElement.elementStyles.map(
          s => s instanceof CSSStyleSheet ? s : s.styleSheet!)
  addAlertCenter.call(settingsUi)
  clearSettingsMenuHighlight.call(settingsUi)
  useMainAsScrollTarget.call(settingsUi)
}
