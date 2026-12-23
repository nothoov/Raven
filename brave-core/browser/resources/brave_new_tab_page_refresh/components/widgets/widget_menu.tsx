/* Copyright (c) 2025 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

import * as React from 'react'
import ButtonMenu from '@brave/nala/react/buttonMenu'
import Icon from '@brave/nala/react/icon'

import { style } from './widget_menu.style'

export function WidgetMenu(props: React.PropsWithChildren<{ label?: string }>) {
  return (
    <div data-css-scope={style.scope}>
      <ButtonMenu placement='bottom-end'>
        <span slot='anchor-content' className='raven-widget-trigger'>
          <span className='raven-menu-label'>{props.label || 'Options'}</span>
          <Icon name='more-vertical' aria-hidden='true' />
        </span>
        {props.children}
      </ButtonMenu>
    </div>
  )
}

// Raven dashboard · native controls
