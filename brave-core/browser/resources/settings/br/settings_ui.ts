/* Copyright (c) 2020 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

import {sendWithPromise} from 'chrome://resources/js/cr.js'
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
#rvBackupOpen,
  #rvBackup button {
    appearance: none;
    font: inherit;
    cursor: pointer;
    color: var(--rv-ink);
    background: transparent;
    border: 0;
  }
  #rvBackupOpen {
    display: inline-flex;
    align-items: center;
    white-space: nowrap;
    gap: 9px;
    margin-inline-start: 12px;
    background: var(--rv-select);
    color: var(--rv-accent);
    border-radius: 14px;
    min-height: 42px;
    padding-inline: 15px;
    font: 600 13px 'Segoe UI Variable Text', 'Segoe UI', sans-serif;
  }
  #rvBackupOpen svg {
    fill: none;
    stroke: currentColor;
    stroke-width: 1.75;
    stroke-linejoin: round;
    stroke-linecap: round;
    height: 19px;
    width: 19px;
  }
  #rvBackup {
    box-sizing: border-box;
    width: min(440px, calc(100vw - 24px));
    max-height: calc(100dvh - 30px);
    padding: clamp(18px, 4vw, 26px);
    border: 1px solid var(--rv-line);
    border-radius: 22px;
    box-shadow: 0 18px 80px #09051c3d;
    background: var(--rv-sheet);
    color: var(--rv-ink);
    font: 400 14px/1.48 'Segoe UI Variable Text', 'Segoe UI', sans-serif;
  }
  #rvBackup::backdrop { background: #09091e88; }
  #rvBackupHead, #rvBackupActions:not([hidden]) {
    display: flex;
    gap: 8px;
    align-items: center;
    justify-content: space-between;
  }
  #rvBackupTitle { margin: 0; font-size: 21px; font-weight: 620; }
  #rvBackup p { margin: 9px 0 18px; color: var(--rv-faint); }
  #rvBackup #rvBackupClose {
    padding: 0;
    border-radius: 50%;
    background: var(--rv-hover);
    font-size: 22px;
    width: 32px;
    height: 32px;
  }
  #rvBackup :is(#rvExport, #rvImport) {
    width: 100%;
    text-align: start;
    background: var(--rv-side);
    padding: 14px 16px;
    border-radius: 14px;
    border: 1px solid var(--rv-line);
    margin-bottom: 8px;
  }
  #rvBackup :is(#rvExport, #rvImport)::after {
    content: '→';
    float: inline-end;
    color: var(--rv-accent);
    margin-block-start: -35px;
    font-size: 18px;
  }
  #rvBackup button span { display: block; font-size: 13px; color: var(--rv-faint); padding-inline-end: 18px; }
  #rvBackup button strong { font-weight: 620; }
  #rvBackup button:disabled { cursor: progress; opacity: .64; }
  #rvBackup :is(#rvExport, #rvImport):hover,
  #rvBackupOpen:hover { background: var(--rv-select); box-shadow: inset 0 0 0 1px var(--rv-accent); }
  #rvBackup details { font-size: 13px; margin: 10px 0 12px; }
  #rvBackup summary { cursor: pointer; color: var(--rv-accent); font-weight: 600; }
  #rvBackupChanges > div { max-height: min(25dvh, 180px); overflow: auto; overflow-wrap: anywhere; }
  #rvBackupChanges p { margin: 6px 0; }
  #rvBackup #rvBackupNote { font-size: 12px; margin-bottom: 0; }
  #rvBackupStatus:not(:empty) {
    border-radius: 12px;
    background: var(--rv-select);
    padding: 12px 14px;
    margin-top: 15px;
    overflow-wrap: anywhere;
  }
  #rvBackupStatus.error { border-inline-start: 3px solid #ed707a; }
  #rvBackupActions:not([hidden]) { margin-top: 16px; justify-content: flex-end; }
  #rvBackupActions button { padding: 9px 18px; border-radius: 11px; font-weight: 600; }
  #rvBackupActions #rvRestore { color: var(--rv-sheet); background: var(--rv-accent); }
  #rvBackupOpen:focus-visible, #rvBackup :focus-visible {
    outline: 2px solid var(--rv-accent);
    outline-offset: 2px;
  }
  @media (max-width: 1040px) {
    #rvBackupOpen { padding-inline: 11px; margin-inline-start: 4px; }
    #rvBackupOpen span { display: none; }
  }
  @media (max-width: 660px) {
    #toolbar[showing-search] #rvBackupOpen { display: none; }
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

// Back up portable values by name. New settings require a deliberate decision
// before they can enter a user's file. Never copy Preferences or Local State.
type RavenPrefValue = boolean|number|string
type RavenItems = Record<string, RavenPrefValue>
type RavenTree = {bar: unknown[], other: unknown[], mobile: unknown[]}
type RavenTransfer = {
  error?: string, bookmarks?: RavenTree, skipped?: number, added?: number,
  links?: number, folders?: number, matched?: number,
}
type RavenExtras = {
  home?: Array<{name: string, url: string}>,
  translation?: {target?: string, offers?: boolean, oneClick?: boolean},
}
type RavenBackup = {
  format: 'raven-profile', version: 1|2, settings: RavenItems, bookmarks: RavenTree,
  extras?: RavenExtras,
}
const ravenMaxBytes = 16 * 1024 * 1024
const ravenOptions = new Set([
  'accessibility.captions.live_caption_enabled',
  'accessibility.captions.live_caption_mask_offensive_words',
  'accessibility.captions.live_translate_enabled',
  'auto_pin_new_tab_groups', 'bookmark_bar.show_on_all_tabs', 'bookmark_bar.show_tab_groups',
  'browser.ctrl_tab_mru', 'browser.enable_spellchecking',
  'browser.hovercard.image_previews_enabled', 'browser.hovercard.memory_usage_enabled',
  'browser.pin_split_tab_button', 'browser.show_forward_button', 'browser.show_home_button',
  'browser.split_view_drag_and_drop_enabled', 'download.prompt_for_download',
  'download_bubble.partial_view_enabled', 'enable_do_not_track', 'homepage_is_newtabpage',
  'omnibox.keyword_space_triggering_enabled', 'omnibox.prevent_url_elisions',
  'performance_tuning.discard_ring_treatment.enabled',
  'performance_tuning.intervention_notification.enabled',
  'plugins.always_open_pdf_externally',
  'profile.content_settings.enable_quiet_permission_ui.notifications',
  'safety_hub.unused_site_permissions_revocation.enabled',
  'search.suggest_enabled', 'settings.a11y.apply_page_colors_only_on_increased_contrast',
  'settings.a11y.caretbrowsing.enabled', 'settings.a11y.enable_ax_tree_fixing',
  'settings.a11y.enable_main_node_annotations', 'settings.a11y.focus_highlight',
  'settings.a11y.overscroll_history_navigation', 'tab_scroll_buttons.pinned_to_tabstrip',
  'tab_search.pinned_to_tabstrip', 'translate.enabled', 'universal_optout.enabled',
  'raven.darker_mode', 'raven.show_menu_bar', 'raven.autocomplete_enabled', 'raven.ask_widevine_install', 'raven.de_amp.enabled',
  'raven.debounce.enabled', 'raven.enable_closing_last_tab', 'raven.enable_window_closing_confirm',
  'raven.location_bar_is_wide', 'raven.new_tab_page.show_background_image',
  'raven.new_tab_page.show_clock', 'raven.omnibox.bookmark_suggestions_enabled',
  'raven.omnibox.history_suggestions_enabled', 'raven.reduce_language',
  'raven.shields.advanced_view_enabled', 'raven.shields.stats_badge_visible',
  'raven.show_bookmarks_button', 'raven.show_fullscreen_reminder',
  'raven.speedreader.enabled_for_all_sites', 'raven.speedreader.feature_enabled',
  'raven.tabs.always_hide_tab_close_button', 'raven.tabs.always_use_mini_accent_icon',
  'raven.tabs.compact_horizontal_tabs', 'raven.tabs.middle_click_close_tab_enabled',
  'raven.tabs.mute_indicator_not_clickable', 'raven.tabs.scrollable_horizontal_tab_strip',
  'raven.tabs.shared_pinned_tab', 'raven.tabs.show_horizontal_tab_scroll_buttons',
  'raven.top_site_suggestions_enabled', 'raven.web_view_rounded_corners',
])
const ravenRanges = new Map<string, [number, number]>([
  ['accessibility.captions.background_opacity', [0, 100]],
  ['accessibility.captions.text_opacity', [0, 100]],
  ['bookmark_bar.visibility_state', [0, 2]], ['raven.new_tab_page.shows_options', [0, 2]],
  ['raven.tabs.hover_mode', [0, 2]], ['raven.tabs.min_width_mode', [0, 2]],
  ['performance_tuning.battery_saver_mode.state', [0, 2]],
  ['performance_tuning.high_efficiency_mode.aggressiveness', [0, 2]],
  ['performance_tuning.high_efficiency_mode.state', [0, 2]],
  ['performance_tuning.high_efficiency_mode.time_before_discard_in_minutes', [1, 1440]],
  ['profile.cookie_controls_mode', [0, 2]],
  ['settings.a11y.requested_page_colors', [0, 4]],
  ['webkit.webprefs.default_fixed_font_size', [6, 72]],
  ['webkit.webprefs.default_font_size', [6, 72]],
  ['webkit.webprefs.minimum_font_size', [0, 72]],
])
function ravenWebLink(input: unknown): boolean {
  if (typeof input !== 'string' || input.length > 16384 || /[\u0000-\u001f]/.test(input)) return false
  try {
    const url = new URL(input)
    return (url.protocol === 'https:' || url.protocol === 'http:') && !url.username && !url.password
  } catch {
    return false
  }
}
function ravenPortable(key: string, value: unknown): value is RavenPrefValue {
  if (typeof value === 'boolean') return ravenOptions.has(key)
  if (typeof value === 'number') {
    if (key === 'defaultZoom') return value >= 0.25 && value <= 5
    if (key === 'session.restore_on_startup') return [1, 5].includes(value)
    const range = ravenRanges.get(key)
    return !!range && Number.isInteger(value) && value >= range[0] && value <= range[1]
  }
  if (typeof value !== 'string' || value.length > 512) return false
  if (key === 'homepage') return value === '' || ravenWebLink(value)
  if (key === 'intl.selected_languages' || key === 'translate_recent_target' ||
      key === 'accessibility.captions.live_caption_language' ||
      key === 'accessibility.captions.live_translate_target_language') {
    return /^[A-Za-z0-9,-]*$/.test(value)
  }
  return /^webkit\.webprefs\.fonts\.(fixed|math|sansserif|serif|standard)\.Zyyy$/.test(key) &&
      /^[\p{L}\p{N} _.-]{1,128}$/u.test(value)
}
async function ravenReadOptions() {
  const settings: RavenItems = {}
  const nativeKeys = new Map<string, string>()
  const api = chrome.settingsPrivate
  for (const pref of await api.getAllPrefs()) {
    if (pref.enforcement || pref.controlledBy || pref.userControlDisabled) continue
    const key = pref.key.replace(/^brave\./, 'raven.')
    if (!ravenPortable(key, pref.value)) continue
    nativeKeys.set(key, pref.key)
    settings[key] = pref.value
  }
  settings['defaultZoom'] = await api.getDefaultZoom()
  return {settings, nativeKeys}
}
function ravenValidate(input: unknown): {backup: RavenBackup, count: number, folders: number} {
  const bad = () => new Error('Choose a valid Raven profile backup. No changes were made.')
  const object = (v: unknown): v is Record<string, unknown> =>
      typeof v === 'object' && v !== null && !Array.isArray(v)
  if (!object(input) || input['format'] !== 'raven-profile' ||
      (input['version'] !== 1 && input['version'] !== 2) ||
      Object.keys(input).length !== (input['version'] === 1 ? 4 : 5) || !object(input['settings']) ||
      !object(input['bookmarks']) || Object.keys(input['bookmarks']).length !== 3) throw bad()
  if (input['version'] === 2) {
    const extras = input['extras']
    if (!object(extras) || Object.keys(extras).some(k => k !== 'home' && k !== 'translation')) throw bad()
    const links = extras['home']
    if (links !== undefined) {
      if (!Array.isArray(links) || links.length > 18) throw bad()
      const seen = new Set<string>()
      for (const item of links) {
        if (!object(item) || Object.keys(item).length !== 2 ||
            typeof item['name'] !== 'string' || !item['name'].trim() || item['name'].length > 48 ||
            typeof item['url'] !== 'string' || item['url'].length > 4096 ||
            !ravenWebLink(item['url']) || new URL(item['url']).href !== item['url'] ||
            seen.has(item['url'])) throw bad()
        seen.add(item['url'])
      }
    }
    const translation = extras['translation']
    if (translation !== undefined) {
      if (!object(translation)) throw bad()
      for (const [key, value] of Object.entries(translation)) {
        if (key === 'target') {
          if (typeof value !== 'string' || !/^[a-z]{2,3}(-[A-Z][a-z]{3})?$/.test(value)) throw bad()
        } else if (!['offers', 'oneClick'].includes(key) || typeof value !== 'boolean') throw bad()
      }
    }
  }
  const settings = input['settings']
  for (const [key, value] of Object.entries(settings)) {
    if (!ravenPortable(key, value)) throw bad()
  }
  let count = 0
  let nodes = 0
  const encoder = new TextEncoder()
  let remaining = 12 * 1024 * 1024
  function consume(text: string) {
    const size = encoder.encode(text).length
    remaining -= size
    if (size > 16384 || remaining < 0) throw bad()
  }
  function visit(items: unknown, depth: number) {
    if (!Array.isArray(items) || depth > 32) throw bad()
    for (const item of items) {
      if (++nodes > 25000 || !object(item) || Object.keys(item).length !== 2 ||
          typeof item['title'] !== 'string' || item['title'].length > 16384) throw bad()
      consume(item['title'])
      if ('children' in item) visit(item['children'], depth + 1)
      else if (typeof item['url'] === 'string' && ravenWebLink(item['url'])) {
        consume(item['url'])
        count++
      }
      else throw bad()
    }
  }
  for (const key of ['bar', 'other', 'mobile']) visit(input['bookmarks'][key], 0)
  return {backup: input as unknown as RavenBackup, count, folders: nodes - count}
}

function ravenCount(n: number, noun: string) {
  return String(n) + ' ' + noun + (n === 1 ? '' : 's')
}

async function ravenExtras() {
  const extras: RavenExtras = {}
  const unavailable: string[] = []
  for (const key of ['home', 'translation'] as const) {
    const result = await sendWithPromise<{ok: boolean, value?: unknown}>('ravenTransferPortable', key)
    if (!result.ok) unavailable.push(key)
    else if (result.value !== undefined) Object.assign(extras, {[key]: result.value})
  }
  return {extras, unavailable}
}

function ravenDescribe(key: string) {
  const label = key.replace(/^raven\./, '').replace(/[._]+/g, ' ').replace(/([a-z])([A-Z])/g, '$1 $2')
  return label.charAt(0).toUpperCase() + label.slice(1)
}

async function ravenPlan(backup: RavenBackup) {
  const tree = await sendWithPromise<RavenTransfer>('ravenTransferBookmarks', backup.bookmarks, true)
  if (tree.error || typeof tree.added !== 'number') {
    throw new Error((tree.error || 'Unable to check bookmarks.') + ' No changes were made.')
  }
  const {settings, nativeKeys} = await ravenReadOptions()
  const {extras, unavailable} = backup.extras ? await ravenExtras() : {extras: {} as RavenExtras, unavailable: [] as string[]}
  const changes: string[] = []
  const skipped: string[] = []
  const updates: RavenExtras = {}
  for (const [key, value] of Object.entries(backup.settings)) {
    if (!Object.hasOwn(settings, key)) skipped.push(ravenDescribe(key))
    else if (value !== settings[key]) changes.push(ravenDescribe(key) + ' → ' + String(value))
  }
  const home = backup.extras?.home
  if (home && JSON.stringify(home) !== JSON.stringify(extras.home)) {
    if (unavailable.includes('home')) skipped.push('Home shortcuts')
    else {
      updates.home = home
      changes.push('Replace Home shortcuts with ' + ravenCount(home.length, 'link'))
    }
  }
  const translation = backup.extras?.translation
  if (translation) {
    for (const key of ['target', 'offers', 'oneClick'] as const) {
      const value = translation[key]
      if (value === undefined || value === extras.translation?.[key]) continue
      const name = ravenDescribe('translation.' + key)
      if (unavailable.includes('translation')) skipped.push(name)
      else {
        updates.translation = {...updates.translation, [key]: value}
        changes.push(name + ' → ' + String(value))
      }
    }
  }
  return {tree, settings, nativeKeys, updates, changes, skipped}
}

function mountRavenBackup(ui: SettingsUiElement) {
  const toolbar = ui.$.toolbar
  if (!toolbar || toolbar.querySelector('#rvBackupOpen')) return
  const make = <K extends 'div'|'h2'|'button'|'span'|'strong'|'input'|'details'|'summary'|'p'>(
      tag: K, parent: HTMLElement, text = '', id = '') => {
    const el = document.createElement(tag)
    if (id) el.id = id
    el.textContent = text
    parent.append(el)
    return el
  }
  const open = make('button', toolbar, '', 'rvBackupOpen')
  open.title = 'Profile backup'
  open.setAttribute('aria-label', open.title)
  const svg = document.createElementNS('http://www.w3.org/2000/svg', 'svg')
  svg.setAttribute('viewBox', '0 0 24 24')
  svg.setAttribute('aria-hidden', 'true')
  const icon = document.createElementNS(svg.namespaceURI, 'path')
  icon.setAttribute('d', 'M4 4h16l2 5v1H2V9z M4 11v7q0 2 2 2h12q2 0 2-2v-7 M10 14h4')
  svg.append(icon)
  open.append(svg)
  make('span', open, 'Profile backup')
  const dialog = document.createElement('dialog')
  dialog.id = 'rvBackup'
  dialog.setAttribute('aria-labelledby', 'rvBackupTitle')
  ui.shadowRoot.append(dialog)
  const heading = make('div', dialog, '', 'rvBackupHead')
  make('h2', heading, 'Profile backup', 'rvBackupTitle')
  const close = make('button', heading, '×', 'rvBackupClose')
  close.setAttribute('aria-label', 'Close')
  make('p', dialog, 'Move your web bookmarks, folders and portable settings to another Raven profile.')
  const exportButton = make('button', dialog, '', 'rvExport')
  make('strong', exportButton, 'Export profile')
  make('span', exportButton, 'Save a Raven backup to a JSON file')
  const importButton = make('button', dialog, '', 'rvImport')
  make('strong', importButton, 'Import profile')
  make('span', importButton, 'Choose a backup and review changes')
  const file = make('input', dialog, '', 'rvBackupFile')
  file.type = 'file'
  file.accept = '.json,application/json'
  file.hidden = true
  const info = make('details', dialog)
  make('summary', info, 'What’s included?')
  make('p', info, 'Web bookmarks and folders, custom Home shortcuts, translation choices, tab and toolbar preferences, zoom, fonts, languages, accessibility, performance and selected privacy settings. Device paths, extensions, managed settings, site permissions, passwords, cookies, history and login sessions stay on this device.')
  make('p', dialog, 'The file is unencrypted and may contain private links. Keep it somewhere safe.', 'rvBackupNote')
  const status = make('div', dialog, '', 'rvBackupStatus')
  status.setAttribute('role', 'status')
  const details = make('details', dialog, '', 'rvBackupChanges')
  make('summary', details, 'Review settings')
  const list = make('div', details)
  const actions = make('div', dialog, '', 'rvBackupActions')
  const cancel = make('button', actions, 'Cancel')
  const apply = make('button', actions, 'Restore', 'rvRestore')
  let pending: RavenBackup|undefined
  let busy = false
  type Plan = Awaited<ReturnType<typeof ravenPlan>>
  let reviewed = ''
  function fingerprint(plan: Plan) {
    return JSON.stringify([plan.tree, plan.updates, plan.changes, plan.skipped])
  }
  function preview(value?: RavenBackup, plan?: Plan) {
    pending = value
    actions.hidden = !pending
    exportButton.hidden = importButton.hidden = !!pending
    list.replaceChildren()
    details.hidden = true
    reviewed = plan ? fingerprint(plan) : ''
    if (!plan) return
    const {tree, changes, skipped} = plan
    message('Merge ' + ravenCount(tree.links ?? 0, 'bookmark') + ' and ' +
        ravenCount(tree.folders ?? 0, 'folder') + '? Keep ' +
        ravenCount(tree.matched ?? 0, 'matching item') + ' unchanged. Change ' +
        ravenCount(changes.length, 'setting') + ' and skip ' +
        ravenCount(skipped.length, 'unavailable setting') + '. Only restore files you trust.')
    details.hidden = changes.length + skipped.length === 0
    details.open = true
    for (const name of changes) make('p', list, name)
    for (const name of skipped) make('p', list, 'Skip ' + name)
  }
  function message(text: string, error = false) {
    status.textContent = text
    status.classList.toggle('error', error)
  }
  async function perform(job: () => Promise<void>) {
    if (busy) return
    busy = true
    exportButton.disabled = importButton.disabled = close.disabled = true
    cancel.disabled = apply.disabled = true
    try {
      await job()
    } catch (e) {
      message(e instanceof Error ? e.message : 'Unable to complete the backup.', true)
    } finally {
      busy = false
      exportButton.disabled = importButton.disabled = close.disabled = false
      cancel.disabled = apply.disabled = false
    }
  }
  open.onclick = () => {
    preview()
    message('')
    info.open = false
    dialog.showModal()
  }
  dialog.oncancel = event => { if (busy) event.preventDefault() }
  close.onclick = () => dialog.close()
  cancel.onclick = () => { preview(); message(''); importButton.focus() }
  exportButton.onclick = () => void perform(async () => {
    message('Preparing backup…')
    const {settings} = await ravenReadOptions()
    const result = await sendWithPromise<RavenTransfer>('ravenTransferBookmarks')
    if (!result.bookmarks) throw new Error(result.error || 'Unable to read bookmarks.')
    const {extras, unavailable} = await ravenExtras()
    const {backup, count, folders} = ravenValidate({
      format: 'raven-profile', version: 2, settings, bookmarks: result.bookmarks, extras,
    })
    const blob = new Blob([JSON.stringify(backup)], {type: 'application/json'})
    if (blob.size > ravenMaxBytes) throw new Error('This backup exceeds the 16 MB limit.')
    const link = document.createElement('a')
    link.href = URL.createObjectURL(blob)
    link.download = 'Raven-profile-' + new Date().toISOString().slice(0, 10) + '.json'
    link.click()
    window.setTimeout(() => URL.revokeObjectURL(link.href), 30000)
    message('Download requested for ' + ravenCount(count, 'bookmark') + ', ' +
        ravenCount(folders, 'folder') + ' and ' +
        ravenCount(Object.keys(settings).length + Number(!!extras.home) +
            Object.keys(extras.translation ?? {}).length, 'setting') + '.' +
        (unavailable.length ? ' Could not read ' + unavailable.join(' or ') + ' preferences.' : '') +
        (result.skipped ? ' Skipped ' + result.skipped + ' unsupported links.' : ''))
  })
  importButton.onclick = () => { file.value = ''; file.click() }
  file.onchange = () => void perform(async () => {
    const selection = file.files?.item(0)
    if (!selection) return
    preview()
    message('Checking file…')
    if (selection.size > ravenMaxBytes) throw new Error('Choose a file smaller than 16 MB.')
    const source = await selection.text()
    let parsed: unknown
    try { parsed = JSON.parse(source) } catch { throw new Error('This file is not valid JSON.') }
    const {backup} = ravenValidate(parsed)
    preview(backup, await ravenPlan(backup))
  })
  apply.onclick = () => void perform(async () => {
    const backup = pending
    if (!backup) return
    message('Restoring profile…')
    const plan = await ravenPlan(backup)
    if (reviewed !== fingerprint(plan)) {
      preview(backup, plan)
      message('Your profile changed. Review the updated counts before restoring. ' + status.textContent)
      return
    }
    const {settings, nativeKeys} = plan
    const result = await sendWithPromise<RavenTransfer>('ravenTransferBookmarks', backup.bookmarks)
    if (result.error || typeof result.added !== 'number') {
      throw new Error(result.error || 'Unable to restore bookmarks.')
    }
    let changed = 0
    let skipped = plan.skipped.length
    for (const [key, value] of Object.entries(backup.settings)) {
      if (!Object.hasOwn(settings, key) || value === settings[key]) continue
      const nativeKey = nativeKeys.get(key)
      try {
        if (key === 'defaultZoom' && typeof value === 'number') {
          chrome.settingsPrivate.setDefaultZoom(value)
        } else if (!nativeKey || !await chrome.settingsPrivate.setPref(nativeKey, value)) {
          skipped++
          continue
        }
        changed++
      } catch {
        skipped++
      }
    }
    for (const [key, value] of Object.entries(plan.updates)) {
      const count = key === 'home' ? 1 : Object.keys(value).length
      try {
        const reply = await sendWithPromise<{ok: boolean}>('ravenTransferPortable', key, value)
        if (reply.ok) changed += count
        else skipped += count
      } catch {
        skipped += count
      }
    }
    preview()
    message('Added ' + result.added + (result.added === 1 ? ' bookmark or folder' : ' bookmarks or folders') +
        ' and changed ' + ravenCount(changed, 'setting') + '.' +
        (skipped ? ' Skipped ' + ravenCount(skipped, 'unavailable setting') + '.' : ''))
  })
}

function addAlertCenter(this: SettingsUiElement) {
  mountRavenWordmark(this)
  mountRavenBackup(this)
  // Not a lit_mangler, as upstream's template holds a nested template in an
  // attribute value, which can't be round-tripped. Lit only manages the nodes
  // between its own markers, so this one is left alone by renders.
  const alertCenter = document.createElement('leo-alertcenter')
  alertCenter.style.position = 'fixed'
  alertCenter.style.zIndex = '1'
  this.shadowRoot.prepend(alertCenter)
}

// The shell owns the settings palette, including nested cards and the drawer.
// Let CSS handle color-mode and accessibility changes without extra observers.
const ravenOledStyle = css`
  @media (prefers-color-scheme: dark) and (forced-colors: none) {
    :host-context(html[raven-oled]) {
      --rv-bg: #000;
      --rv-side: #000;
      --rv-sheet: #000;
      --rv-line: #34343b;
      --rv-hover: #18181e;
      --rv-select: #29243a;
      --rv-shadow: 0 0 0 transparent;
      --cr-dialog-background-color: #000;
      --cr-menu-background-color: #000;
      --cr-dropdown-background-color: #000;
      background: #000;
    }
  }
`
injectStyle(SettingsUiElement, ravenOledStyle)

const ravenOledPref = 'brave.darker_mode'
function showRavenOled(pref?: chrome.settingsPrivate.PrefObject) {
  const root = document.documentElement
  root.toggleAttribute('raven-oled', pref?.value === true)
  root.toggleAttribute('raven-oled-unavailable', !pref)
}
chrome.settingsPrivate.onPrefsChanged.addListener(prefs => {
  const changed = prefs.find(pref => pref.key === ravenOledPref)
  if (changed) showRavenOled(changed)
})
// Disabled feature flags skip registration of this pref for the entire run.
chrome.settingsPrivate.getPref(ravenOledPref).then(showRavenOled, () => showRavenOled())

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
