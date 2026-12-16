// Copyright (c) 2024 The Brave Authors. All rights reserved.
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this file,
// You can obtain one at https://mozilla.org/MPL/2.0/.

import {injectStyle} from '//resources/brave/lit_overriding.js'
import {css} from '//resources/lit/v3_0/lit.rollup.js'

import {SettingsSubpageElement} from '../settings_page/settings_subpage.js'

injectStyle(SettingsSubpageElement, css`
  :host {
    display: inline-block;
    min-height: auto;
    padding-bottom: 20px;
    position: relative;
    width: 100%;
  }

  :host(:not(.multi-card)) {
    background-color: transparent;
    box-shadow: none;
  }

  :host(:not(.multi-card):not([id=safetyHub])) slot:not([name]) {
    display: block;
    box-sizing: border-box;
    padding-bottom: 8px;
    border-radius: var(--cr-card-border-radius, 18px);
    background-color: var(--rv-sheet);
    border: 1px solid var(--rv-line);
    box-shadow: var(--rv-shadow);
  }

  #headerLine {
    padding: 0 6px;
    margin-block: 8px 14px;
    min-height: 42px;
  }

  #headerLine .cr-title-text {
    color: var(--rv-ink);
    font: 620 20px/1.35 'Segoe UI Variable Display', 'Segoe UI', sans-serif;
    letter-spacing: -.42px;
  }

  @media (forced-colors: active) {
    :host(:not(.multi-card):not([id=safetyHub])) slot:not([name]) {
      border-color: CanvasText;
    }
  }
`)
