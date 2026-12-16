/* Copyright (c) 2026 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

import * as React from 'react'
import { formatString } from '$web-common/formatString'
import { useShieldsApi } from '../api/shields_api_context'
import { getString } from './strings'
import { OpenTabLink } from './open_tab_link'
import { english, GuardGlyph } from './main_card'
import { style } from './footer.style'

export function Footer() {
  const api = useShieldsApi()
  const { data: site } = api.useGetSiteBlockInfo()
  if (!site) return null
  return (
    <footer data-css-scope={style.scope}>
      <nav>
        <OpenTabLink url='chrome://settings/shields/filters'>
          <GuardGlyph name='filters' />
          {getString('BRAVE_SHIELDS_CUSTOMIZE_ADBLOCK_LISTS')}
        </OpenTabLink>
        <OpenTabLink url='chrome://settings/shields'>
          <GuardGlyph name='settings' />
          {english ? 'Guard settings' : getString('BRAVE_SHIELDS_GLOBAL_SETTINGS')}
        </OpenTabLink>
      </nav>
      {site.isBraveShieldsEnabled && (
        <div className='note'>
          {english ? (
            <>Site not working? Turning off protection can reduce your <OpenTabLink url='chrome://settings/privacy'>privacy</OpenTabLink>.</>
          ) : (
            <>
              {getString('BRAVE_SHIELDS_BROKEN')}{' '}
              {formatString(getString('BRAVE_SHIELDS_PRIVACY_NOTE'), {
                $1: (content) => <OpenTabLink url='chrome://settings/privacy'>{content}</OpenTabLink>,
              })}
            </>
          )}
        </div>
      )}
    </footer>
  )
}
