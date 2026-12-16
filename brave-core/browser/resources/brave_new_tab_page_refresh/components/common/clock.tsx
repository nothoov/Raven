/* Copyright (c) 2025 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

import * as React from 'react'

import { ClockFormat } from '../../state/new_tab_store'
import { useNewTabState } from '../../context/new_tab_context'

export function Clock({ showDate = false }: { showDate?: boolean } = {}) {
  const showClock = useNewTabState((s) => s.showClock)
  const clockFormat = useNewTabState((s) => s.clockFormat)
  const [time, setTime] = React.useState(Date.now())
  const calendar = React.useMemo(() => new Intl.DateTimeFormat(undefined, {
    weekday: 'long', month: 'long', day: 'numeric',
  }), [])

  const formatter = React.useMemo(() => {
    return new Intl.DateTimeFormat(undefined, {
      hour: 'numeric',
      minute: 'numeric',
      hourCycle:
        clockFormat === ClockFormat.k12
          ? 'h12'
          : // For 24-hour mode, use h23, which starts at 0:00 instead of 24:00.
            clockFormat === ClockFormat.k24
            ? 'h23'
            : undefined,
    })
  }, [clockFormat])

  React.useEffect(() => {
    if (!showClock) {
      return
    }
    // Only the minute is visible. Sleeping tabs need no clock timer.
    let timer: number | undefined
    function update() {
      window.clearTimeout(timer)
      if (document.hidden) return
      const now = Date.now()
      setTime(now)
      timer = window.setTimeout(update, 60000 - (now % 60000))
    }
    document.addEventListener('visibilitychange', update)
    update()
    return () => {
      document.removeEventListener('visibilitychange', update)
      window.clearTimeout(timer)
    }
  }, [showClock])

  if (!showClock) {
    return null
  }

  return (
    <>
      {formatter.formatToParts(time).map((item) => {
        if (showDate && item.type === 'literal' && !item.value.trim()) return null
        if (item.type === 'dayPeriod') {
          return (
            <span
              className='day-period'
              key='day-period'
            >
              {item.value}
            </span>
          )
        }
        return item.value
      })}
      {showDate && <span className='raven-date'>{calendar.format(time)}</span>}
    </>
  )
}
