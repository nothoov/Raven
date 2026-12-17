/* Copyright (c) 2025 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

import * as React from 'react'

import useMediaQuery from '$web-common/useMediaQuery'
import { loadImage } from '../../lib/image_loader'
import { RichMediaBackground } from './rich_media_background'

import {
  useBackgroundState,
  useCurrentBackground,
  useBackgroundActions,
} from '../../context/background_context'

import { style } from './background.style'

export function Background() {
  const actions = useBackgroundActions()
  const currentBackground = useCurrentBackground()
  const oled = useBackgroundState((s) => s.ravenOled)
  const dark = useMediaQuery('(prefers-color-scheme: dark)')

  function renderBackground() {
    if (oled && dark) {
      return <div className='raven-oled-background' />
    }
    if (!currentBackground) {
      return <ColorBackground colorValue='transparent' />
    }

    switch (currentBackground.type) {
      case 'brave':
        return (
          <ImageBackground
            url={currentBackground.imageUrl}
            className={currentBackground.imageUrl === '/raven/dusk.png'
              ? 'raven-wallpaper raven-dusk' : 'raven-wallpaper'}
          />
        )
      case 'custom':
        return <ImageBackground url={currentBackground.imageUrl} />
      case 'sponsored-image':
        return (
          <ImageBackground
            url={currentBackground.imageUrl}
            className='sponsored'
            onLoadError={actions.notifyNewTabTakeoverLoadError}
            onContextMenu={(e) => e.preventDefault()}
          />
        )
      case 'sponsored-rich-media':
        return <RichMediaBackground background={currentBackground} />
      case 'color':
        return <ColorBackground colorValue={currentBackground.cssValue} />
    }
  }

  return <div data-css-scope={style.scope}>{renderBackground()}</div>
}

function ColorBackground(props: { colorValue: string }) {
  React.useEffect(() => {
    setBackgroundVariable(props.colorValue)
  }, [props.colorValue])

  return <div className='color-background' />
}

function setBackgroundVariable(value: string) {
  if (value) {
    document.body.style.setProperty('--ntp-background', value)
  } else {
    document.body.style.removeProperty('--ntp-background')
  }
}

interface ImageBackgroundProps {
  url: string
  className?: string
  onLoadError?: () => void
  onContextMenu?: React.MouseEventHandler<HTMLDivElement>
}

function ImageBackground(props: ImageBackgroundProps) {
  // In order to avoid a "flash-of-unloaded-image", load the image in the
  // background and only update the background CSS variable when the image has
  // finished loading.
  React.useEffect(() => {
    let active = true
    loadImage(props.url).then((loaded) => {
      if (!active) return
      if (loaded) {
        setBackgroundVariable(`url(${CSS.escape(props.url)})`)
      } else if (props.onLoadError) {
        props.onLoadError()
      }
    })
    return () => { active = false }
  }, [props.url])

  const classNames = ['image-background']
  if (props.className) {
    classNames.push(props.className)
  }

  return (
    <div
      className={classNames.join(' ')}
      onContextMenu={props.onContextMenu}
    />
  )
}
