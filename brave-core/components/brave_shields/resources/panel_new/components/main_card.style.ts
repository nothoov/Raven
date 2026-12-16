/* Copyright (c) 2026 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

import { scoped } from '$web-common/scoped_css'

export const style = scoped.css`
  & {
    padding: 0 20px;
    background:
      radial-gradient(ellipse at 98% 110%, light-dark(#e5dfff,#302948), transparent 66%),
      var(--guard-paper);
  }
  .protection, .domain, .total, .report { display:flex; align-items:center; gap:9px; }
  .protection {
    min-height:57px;
    border-bottom:1px solid var(--guard-edge);
    --leo-toggle-width:42px;
    --leo-toggle-height:24px;
    --leo-toggle-padding:3px;
  }
  .protection svg { color:var(--guard-accent); }
  .protection h1 {
    font:650 17px/1.25 "Segoe UI", sans-serif;
    margin-inline-end:auto;
    letter-spacing:-.025em;
  }
  .protection strong { font:600 12px/1.4 "Segoe UI",sans-serif; color:var(--guard-accent); }
  .summary { padding:13px 0 14px; }
  .domain { font-weight:600; gap:7px; }
  .domain img { border-radius:4px; flex-shrink:0; }
  .total, .report { margin-top:7px; gap:13px; color:var(--guard-muted); }
  .total b { font:600 40px/1 "Segoe UI",sans-serif; letter-spacing:-.055em; color:var(--guard-accent); }
  .total span { max-width:147px; font:500 13px/1.32 "Segoe UI",sans-serif; }
  .report leo-button { margin-inline-start:auto; }
  &[data-shields-off=true] { background:var(--guard-paper); }
  &[data-shields-off=true] strong { color:var(--guard-muted); }
`
