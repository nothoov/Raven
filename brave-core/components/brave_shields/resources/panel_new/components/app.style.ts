/* Copyright (c) 2026 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

import { scoped } from '$web-common/scoped_css'
import { font } from '@brave/nala/tokens/css/variables'

export const style = scoped.css`
  & {
    --guard-paper: light-dark(#fbfbff,#12121e);
    --guard-ink: light-dark(#212135,#f4f2ff);
    --guard-muted: light-dark(#54556f,#c0bdd4);
    --guard-edge: light-dark(#e0dfed,#323144);
    --guard-accent: light-dark(#5939ad,#c0a8ff);
    --guard-hover: light-dark(#efedfa,#222236);
    --leo-color-text-interactive:var(--guard-accent);
    --leo-toggle-checked-color:light-dark(#664cc3,#b59bff);
    --leo-toggle-unchecked-color:light-dark(#c1bfd2,#484861);
    --leo-toggle-thumb-color:light-dark(#fff,#1b1735);
    background:var(--guard-paper);
  }
`

style.passthrough.css`
  /* Disable toggle animations (unless the user is hovering over the toggle) to
   * avoid toggle thumb jumping on first render. */
  --leo-toggle-transition-duration: 0;

  leo-toggle:hover {
    --leo-toggle-transition-duration: .12s;
  }

  & {
    font: ${font.default.regular};
    color: var(--guard-ink);
    color-scheme: light dark;
  }

  p {
    margin: 0;
  }

  h1 {
    font: ${font.heading.h1};
    margin: 0;
  }

  h2 {
    font: ${font.heading.h2};
    margin: 0;
  }

  h3 {
    font: ${font.heading.h3};
    margin: 0;
  }

  h4 {
    font: ${font.heading.h4};
    margin: 0;
  }

  button {
    margin: 0;
    padding: 0;
    background: none;
    border: none;
    text-align: unset;
    width: unset;
    font: inherit;
    cursor: pointer;

    &:disabled {
      cursor: default;
    }
  }

  main {
    display: flex;
    flex-direction: column;
    gap: 8px;
    max-height: calc(var(--browser-window-height, 9999px) - 112px);

    /* Drop shadow on previous sibling when scrollable area is scrolled */
    > :has(+ [data-scrolled]) {
      position: relative;

      &::after {
        content: '';
        position: absolute;
        display: block;
        top: 100%;
        width: 100%;
        height: 8px;
        background: linear-gradient(rgba(0, 0, 0, 0.06), transparent);
        pointer-events: none;
        z-index: 1;
      }
    }

    > .scrollable {
      overflow-y: auto;
      flex: 1 1 auto;

      /* Remove the gap between the scrollable area and siblings */
      margin-top: -8px;

      + * {
        margin-top: -8px;
      }
    }
  }

  .overflow-ellipsis-start {
    white-space: nowrap;
    overflow: hidden;
    text-overflow: ellipsis;
    unicode-bidi: isolate;

    &:dir(ltr) {
      direction: rtl;
      text-align: end;
    }
  }
`
