/* Copyright (c) 2026 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

import { scoped } from '$web-common/scoped_css'

export const style = scoped.css`
  & {
    padding:0 12px 6px;
    scrollbar-width:thin;
    font:500 13px/1.4 "Segoe UI",sans-serif;
    --leo-icon-size:16px;
    --leo-icon-color:var(--guard-muted);
    --leo-control-padding:5px 3px;
    --leo-control-border-color:transparent;
    --leo-control-color:transparent;
    --leo-control-icon-color:var(--guard-muted);
    --leo-control-icon-size:15px;
    --leo-control-radius:6px;
    --leo-button-padding:4px;
    --leo-toggle-width:32px;
    --leo-toggle-height:19px;
    --leo-toggle-padding:3px;
  }
  & > h2 {
    margin:5px 8px 0;
    padding:10px 0 5px;
    border-top:1px solid var(--guard-edge);
    font:650 12px/1.4 "Segoe UI",sans-serif;
    color:var(--guard-accent);
  }
  & > div {
    display:grid;
    grid-template-columns:20px minmax(0,1fr) 24px;
    align-items:center;
    gap:7px;
    padding:2px 3px 2px 8px;
    min-height:39px;
    border-radius:8px;
  }
  & > div:hover { background:var(--guard-hover); }
  & > div > svg { color:var(--guard-muted); }
  leo-button { color:var(--guard-accent); }
  leo-button[isdisabled=true] { visibility:hidden; }
  leo-button svg:dir(rtl) { transform:scaleX(-1); }
  .toggle, .block-scripts-text > div, [slot=value] { display:flex; align-items:center; gap:6px; }
  .toggle { padding:4px; }
  .toggle > leo-toggle { margin-inline-start:auto; }
  leo-dropdown { min-width:0; }
  [slot=value] { width:100%; font:500 13px/1.4 "Segoe UI",sans-serif; color:var(--guard-ink); }
  .label { flex:1; min-width:0; overflow:hidden; text-overflow:ellipsis; white-space:nowrap; }
  .mode { color:var(--guard-accent); font-weight:600; font-size:12px; white-space:nowrap; }
  .counter {
    order:-1;
    font:650 11px/1.55 "Segoe UI",sans-serif;
    text-align:center;
    min-width:16px;
    padding:0 4px;
    border-radius:4px;
    background:light-dark(#e5e0fb,#33304c);
    color:var(--guard-accent);
  }
  .note { font-size:11px; color:var(--guard-muted); }
  .block-elements button { text-decoration:underline; color:var(--guard-accent); }
`
