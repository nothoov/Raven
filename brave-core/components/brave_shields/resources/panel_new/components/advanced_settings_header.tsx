/* Copyright (c) 2026 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

import * as React from 'react'
import { english, GuardGlyph } from './main_card'

import { useShieldsApi } from '../api/shields_api_context'
import { getString } from './strings'

import { style } from './advanced_settings_header.style'

export function AdvancedSettingsHeader() {
  const api = useShieldsApi()
  const { data: siteBlockInfo } = api.useGetSiteBlockInfo()
  const showAdvancedView = api.useGetAdvancedViewEnabledData()

  if (!siteBlockInfo) {
    return null
  }

  const shieldsEnabled = siteBlockInfo.isBraveShieldsEnabled
  const adblockOnlyEnabled = siteBlockInfo.isBraveShieldsAdBlockOnlyModeEnabled

  if (!shieldsEnabled || adblockOnlyEnabled) {
    return null
  }

  return (
    <div
      data-css-scope={style.scope}
      data-expanded={showAdvancedView}
    >
      <button
        className='view-toggle'
        aria-expanded={!!showAdvancedView}
        onClick={() => {
          api.setAdvancedViewEnabled([!showAdvancedView])
        }}
      >
        <span>{english ? 'Site controls' : getString('BRAVE_SHIELDS_ADVANCED_OPTIONS')}</span>
        <GuardGlyph name='expand' />
      </button>
    </div>
  )
}
