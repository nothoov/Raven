/* Copyright (c) 2026 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

import { scoped } from '$web-common/scoped_css'

export const style = scoped.css`
  & { padding:3px 20px 12px; border-top:1px solid var(--guard-edge); }
  nav { display:flex; gap:2px 14px; flex-wrap:wrap; justify-content:space-between; }
  nav a {
    display:inline-flex;
    align-items:center;
    gap:7px;
    min-height:38px;
    font:600 13px/1.3 "Segoe UI",sans-serif;
    color:var(--guard-accent);
    text-decoration:none;
  }
  nav svg { width:16px; height:16px; }
  nav a:hover { text-decoration:underline; }
  .note { color:var(--guard-muted); font:400 11px/1.4 "Segoe UI",sans-serif; }
  .note a { text-decoration:underline; color:inherit; }
`
