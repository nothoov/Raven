/* Copyright (c) 2020 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

import {injectStyle} from '//resources/brave/lit_overriding.js'
import {css} from '//resources/lit/v3_0/lit.rollup.js'

import {SettingsSectionElement} from '../settings_page/settings_section.js'

injectStyle(SettingsSectionElement, css`
  :host-context(settings-section:first-of-type) #header:has(.title:empty),
  #header[hidden] {
    display: none;
  }

  #header {
    align-items: center;
    padding-inline: 5px;
    gap: 12px;
    margin-block: 12px 13px;
  }

  #header #title.title {
    padding: 0;
    margin: 0;
    color: var(--rv-ink);
    font: 620 19px/1.35 'Segoe UI Variable Display', 'Segoe UI', sans-serif;
    letter-spacing: -.38px;
  }

  :host(:first-of-type) #header #title.title {
    font-size: clamp(20px, 1.62vw, 24px);
    letter-spacing: -.55px;
  }

  #feedback { margin-top: 0; }

  #card {
    margin-block-end: 22px;
  }

  :host(:not(.expanded)) #card {
    border-radius: var(--cr-card-border-radius, 18px);
    box-shadow: var(--rv-shadow);
    border: 1px solid var(--rv-line);
    background-color: var(--rv-sheet);
  }

  @media (forced-colors: active) {
    :host(:not(.expanded)) #card { border-color: CanvasText; }
  }
`)
