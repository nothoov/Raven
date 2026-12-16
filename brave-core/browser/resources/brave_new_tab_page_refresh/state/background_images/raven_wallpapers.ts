/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

export function ravenWallpaperName(imageUrl: string) {
  switch (imageUrl) {
    case '/raven/gaming.webp':
      return 'Gaming'
    case '/raven/space.webp':
      return 'Space'
    case '/raven/carnival.webp':
      return 'Carnival'
    case '/raven/vibes.webp':
      return 'Vibes'
    case '/raven/dusk.png':
      return 'Dusk'
    case '/raven/tide.png':
      return 'Tide'
    case '/raven/ember.png':
      return 'Ember'
    default:
      return 'Raven'
  }
}
