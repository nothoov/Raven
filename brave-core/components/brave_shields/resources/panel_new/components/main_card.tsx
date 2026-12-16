/* Copyright (c) 2026 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

import * as React from 'react'
import Button from '@brave/nala/react/button'
import Toggle from '@brave/nala/react/toggle'
import { formatString } from '$web-common/formatString'
import { useShieldsApi } from '../api/shields_api_context'
import { getString } from './strings'
import { style } from './main_card.style'

export const english = /^en(?:-|$)/i.test(document.documentElement.lang || 'en')

const paths = {
  ads: 'M3 6a2 2 0 0 1 2-2h14a2 2 0 0 1 2 2v12a2 2 0 0 1-2 2H5a2 2 0 0 1-2-2ZM3 9h18M7 6.5h.1M9 16l6-4',
  connection: 'M7 10V8a5 5 0 0 1 10 0v2M6 10h12a2 2 0 0 1 2 2v6a2 2 0 0 1-2 2H6a2 2 0 0 1-2-2v-6a2 2 0 0 1 2-2ZM10 15l1.5 1.5 3-3',
  code: 'm7 7-5 5 5 5m10-10 5 5-5 5M14 4l-4 16',
  identity: 'M3 8V5l2-2h3m8 0h3l2 2v3m0 8v3l-2 2h-3m-8 0H5l-2-2v-3M8 12a4 4 0 1 1 8 0v2m-4-3v5m-4-1v1',
  cookies: 'M12 3 2 8l10 5 10-5ZM3 12l9 4.5 9-4.5M3 16l9 4.5 9-4.5',
  forget: 'M3 15 14 4q1-1 2 0l5 5q1 1 0 2L12 20H8Zm4-4 8 7m-3 2h9',
  elements: 'M4 20 20 4M7 4H4v3m13 13h3v-3M4 12V4h8m0 16h8v-8',
  more: 'm9 6 6 6-6 6',
  filters: 'M3 5h18l-7 8v6l-4 2v-8Z',
  settings: 'M3 7h4m6 0h8M3 17h8m6 0h4M7 7a3 3 0 1 0 6 0 3 3 0 1 0-6 0m4 10a3 3 0 1 0 6 0 3 3 0 1 0-6 0',
  expand: 'm6 9 6 6 6-6',
}

export function GuardGlyph({ name }: { name: keyof typeof paths }) {
  return (
    <svg width='18' height='18' viewBox='0 0 24 24' fill='none' aria-hidden='true'
      stroke='currentColor' strokeWidth='1.75' strokeLinecap='round' strokeLinejoin='round'>
      <path style={{ fill: 'none', stroke: 'currentColor' }} d={paths[name]} />
    </svg>
  )
}

export function MainCard() {
  const api = useShieldsApi()
  const { data: site } = api.useGetSiteBlockInfo()
  if (!site) return null
  const enabled = site.isBraveShieldsEnabled
  const count = site.totalBlockedResources
  const title = english ? 'Protection' : 'Raven Guard'
  return (
    <header data-css-scope={style.scope} data-shields-off={!enabled}>
      <div className='protection'>
        <svg width='25' height='25' viewBox='0 0 100 100' fill='currentColor' aria-hidden='true'>
          <path fillRule='evenodd' d='M2 68 34 25Q50 3 76 21L88 26Q98 30 99 44L77 39 92 46 69 45Q56 49 54 70L47 62 26 92 29 71 7 82 39 42ZM58 26 63 32Q68 33 72 29Z' />
        </svg>
        <h1>{title}</h1>
        {english && <strong>{enabled ? 'On' : 'Off'}</strong>}
        <Toggle aria-label={title} checked={enabled} disabled={site.isBraveShieldsManaged}
          onChange={(event) => api.setBraveShieldsEnabled([event.checked])} />
      </div>
      <div className='summary'>
        <div className='domain'>
          {site.faviconUrl.url && <img width='16' height='16' src={site.faviconUrl.url} alt='' />}
          <bdi className='overflow-ellipsis-start' title={site.host}>{'\u2068'}{site.host}{'\u2069'}</bdi>
        </div>
        {enabled ? (
          <div className='total'>
            {english ? <><b>{count.toLocaleString()}</b><span>Ads, trackers and more blocked</span></>
              : formatString(getString('BRAVE_SHIELDS_TRACKERS_ADS_BLOCKED'), {
                  $1: () => <b>{count.toLocaleString()}</b>,
                })}
          </div>
        ) : (
          <div className='report'>
            {getString('BRAVE_SHIELDS_SITE_NOT_WORKING')}
            <Button onClick={api.openWebCompatWindow}>{getString('BRAVE_SHIELDS_REPORT')}</Button>
          </div>
        )}
      </div>
    </header>
  )
}
