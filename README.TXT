GeoWorks 1.x Test 1.2 (English) - system information and SDK showcase
=======================================================================

For GeoWorks Ensemble 1.2 (kernel 1.28). Copy GWTESTEN.GEO to
GEOWORKS\WORLD; it appears as "GeoWorks 1.x Test EN" and can stand
beside the German version GWTEST.GEO (own permanent name and token).

The program finds out which computer or emulator GeoWorks runs on
(DOSBox, Basebox, 86Box, QEMU ...), shows everything on ten pages,
saves, copies and prints the report and shows what the SDK
pcgeos-1-sdk-v2 can do under GeoWorks 1.

PAGES (tabs, keys 1-9 and 0, menu "Page")
  1 Overview     2 System     3 Memory     4 Display    5 GEOS
  6 Speed        7 Graphics   8 Input      9 Fonts      0 Sound

KEYS
  1-9, 0 page  N/space/P browse  arrows or +/- scroll  M measure
  S save  C copy  H/? help  I about  Esc overview

MENUS
  File: Save report (DOCUMENT\GWTEST.TXT), Copy to clipboard, Print...,
        Measure again, About GeoWorks 1.x Test (centred window with the
        JME logo; OK, Enter or Esc closes it)
  Help: a real GeoWorks help window (formatted text, scroll bar,
        Page up / Page down, Close)

Numbers are written 1,234.5, the date as mm/dd/yyyy. On the Sound page
the melody is "Twinkle, Twinkle, Little Star" (German version: "Alle
meine Entchen").

Build:  SDK=~/pcgeos-1-sdk-v2 GWLANG=en ./build.sh test  -> out/GWTESTEN.GEO
        SDK=~/pcgeos-1-sdk-v2 ./build.sh all             -> both, with tests

(c) 2026 by Moellerjaner, Johannes Moeller, Syhra - licence: MIT
