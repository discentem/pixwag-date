# Pixwag Color Date

A full-screen Pixwag-style Pebble watch face. Hours and minutes are drawn as
solid blocks with digit-shaped cuts, and the date sits in the band between the
two rows: the weekday on the left, the day and month on the right.

![Preview of the watch face on Pebble Time, Time 2, Time Round and Round 2, in the default colours and a custom colour set](docs/preview.svg)

*Preview rendered from the face's layout code with `tools/preview.js`, not a
capture from a watch. The date font is a stand-in for Pebble's own.*

Rebuilt from scratch, inspired by "Pixwag Color" by Olibert, itself based on
the original Pixwag by Alexander Kirov.

## Settings

- Hours, minutes and background colours
- Show or hide the date

## Platforms

basalt (Time), chalk (Time Round), emery (Time 2), gabbro (Round 2)

## Build

With the Pebble SDK: `pebble build`, then `pebble install --phone <ip>`.
Or zip this folder and import it into CloudPebble.
