/* Copyright (c) 2026 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

import { scoped } from '$web-common/scoped_css'

export const style = scoped.css`
  & { border-top:1px solid var(--guard-edge); }
  button.view-toggle {
    display:flex;
    padding:10px 20px;
    align-items:center;
    gap:12px;
    width:100%;
    font:650 12px/1.4 "Segoe UI",sans-serif;
    color:var(--guard-accent);
  }
  .view-toggle span { flex:1; }
  .view-toggle:hover { background:var(--guard-hover); }
  [aria-expanded=true] svg { transform:rotate(180deg); }
`
