// Copyright (c) 2026 The Brave Authors. All rights reserved.
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this file,
// You can obtain one at https://mozilla.org/MPL/2.0/.

import { mangle } from 'lit_mangler'

// Brave doesn't report settings on reset, so uncheck, disable and hide the
// "report current settings" checkbox along with its footer. It's kept in the
// DOM because upstream's reset_profile_dialog.ts reads it.
mangle((root) => {
  const sendSettings = root.querySelector('#sendSettings')
  if (!sendSettings?.parentElement) {
    throw new Error(`[Settings] Reset profile dialog: couldn't find #sendSettings`)
  }
  sendSettings.removeAttribute('checked')
  sendSettings.setAttribute('disabled', '')
  sendSettings.parentElement.setAttribute('hidden', '')
  const more = root.querySelector("#dialog-body a")
  if (!more) throw new Error("Missing reset help control")
  const info = root.ownerDocument!.createElement("details")
  info.id = "raven-reset-help"
  const summary = root.ownerDocument!.createElement("summary")
  summary.textContent = more.textContent
  const explanation = root.ownerDocument!.createElement("p")
  explanation.textContent = "Clearing cookies can sign you out of websites. Make sure you can sign back in before you reset. To turn an extension back on afterward, open Extensions from the Raven menu."
  info.append(summary, explanation)
  more.replaceWith(info)
})
