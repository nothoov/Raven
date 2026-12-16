/* Copyright (c) 2026 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

import { scoped } from '$web-common/scoped_css'

export const style = scoped.css`
  .graphic {
    height: clamp(180px, 56vh, 485px);
    border-radius: 24px;
    background-image: url("/raven/dusk.png");
    background-size: cover;
    background-repeat: no-repeat;
    background-position: 96% center;
    box-shadow: inset 0 0 0 1px #ffffff14;
  }
`
