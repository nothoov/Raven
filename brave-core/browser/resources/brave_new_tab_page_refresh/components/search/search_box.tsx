/* Copyright (c) 2025 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

import * as React from 'react'
import Icon from '@brave/nala/react/icon'

import { RavenIcon } from '../raven_stage'

import { useSearchState } from '../../context/search_context'
import { useSearchInputState } from './search_input_state'
import { getString } from '../../lib/strings'
import { Popover } from '../common/popover'
import { SearchResults } from './search_results'
import classNames from '$web-common/classnames'

import { style } from './search_box.style'

interface Props {
  showSearchSettings: () => void
}

export function SearchBox(_props: Props) {
  const inputState = useSearchInputState('search-box')
  const searchFeatureEnabled = useSearchState((s) => s.searchFeatureEnabled)
  const showSearchBox = useSearchState(
    (s) => s.showSearchBox && !s.searchBoxSuppressed,
  )
  const [expanded, setExpanded] = React.useState(false)
  const inputRef = React.useRef<HTMLInputElement>(null)

  // Allow document styles to update based on expand state.
  React.useEffect(() => {
    document.body.classList.toggle('search-box-expanded', expanded)
  }, [expanded])


  function focusInput() {
    inputRef.current?.focus()
  }

  function onInputContainerClick(event: React.MouseEvent) {
    if (event.target === event.currentTarget) {
      focusInput()
      setExpanded(true)
    }
  }

  if (!searchFeatureEnabled || !showSearchBox) {
    return null
  }

  return (
    <div
      className={classNames({ expanded }, 'allow-background-pointer-events')}
      data-css-scope={style.scope}
    >
      <Popover
        isOpen={expanded}
        className='search-container'
        onClose={() => setExpanded(false)}
      >
        <div
          className='input-container'
          onClick={onInputContainerClick}
          onKeyDown={() => {}}
        >
          <input
            ref={inputRef}
            type='text'
            placeholder='Search the web or enter an address'
            aria-label='Search the web or enter an address'
            tabIndex={1}
            value={inputState.query}
            onFocus={() => inputState.setActiveInput()}
            onClick={() => setExpanded(true)}
            onKeyDown={(event) => {
              inputState.handleActionKeyDown(event.nativeEvent)
            }}
            onChange={(event) => {
              setExpanded(true)
              inputState.setQuery(event.target.value)
            }}
          />
          <RavenIcon name='search' />
          <button
            className='search-button'
            aria-label='Go'
            onClick={inputState.query ? inputState.openSearch : focusInput}
          >
            <Icon name='arrow-right' title={getString(S.NEW_TAB_SEARCH_SETTINGS_TITLE)} />
          </button>
        </div>
        <div className='results-container'>
          <SearchResults
            options={inputState.resultOptions}
            selectedOption={inputState.selectedResultOption}
            onOptionClick={inputState.openResultOption}
            onSearchSuggestionsEnabled={focusInput}
          />
        </div>
      </Popover>
    </div>
  )
}

// Raven dashboard · native controls
