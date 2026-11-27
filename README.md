# Pixwag Color Date

A full-screen Pixwag-style Pebble watch face. Hours and minutes are drawn as
solid blocks with digit-shaped cuts. With the date on, it is knocked out of a
strip at the bottom of the two minute blocks: the weekday on the left, the day
and month on the right. The strip fills the bottom of the 1, 4 and 7 cut-outs,
and on round watches the curved edge clips it, so you may want it off there.

![Preview of the watch face on Pebble Time, Time 2, Time Round and Round 2, in the default colours and a custom colour set](docs/preview.svg)

*Preview rendered from the face's layout code with `tools/preview.js`, not a
capture from a watch. The date font is a stand-in for Pebble's own.*

Rebuilt from scratch, inspired by "Pixwag Color" by Olibert, itself based on
the original Pixwag by Alexander Kirov.

## Settings

- Hours, minutes and background colours
- Date position: bottom of the minutes, top of the hours, or between the rows
- Date color: custom, or cut out of the strip by default
- Show or hide the date. It is off by default on round watches, where the curved edge clips it, and the settings page warns about that there.

## Platforms

basalt (Time), chalk (Time Round), emery (Time 2), gabbro (Round 2)

## Build

With the Pebble SDK: `pebble build`, then `pebble install --phone <ip>`.
Or zip this folder and import it into CloudPebble.
