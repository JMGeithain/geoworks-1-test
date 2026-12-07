#!/bin/sh
# Baut GeoWorks 1.x Test mit dem SDK pcgeos-1-sdk-v2
# (https://github.com/dnesbitt142/pcgeos-1-sdk-v2). Aufruf:
#   SDK=/pfad/zu/pcgeos-1-sdk-v2 ./build.sh [test]          deutsch  -> out/GWTEST.GEO
#   SDK=... GWLANG=en ./build.sh [test]                      englisch -> out/GWTESTEN.GEO
#   SDK=... ./build.sh all                                   beide, mit Tests
# (-> GEOWORKS\WORLD)
set -e
cd "$(dirname "$0")"
HERE=$(pwd)
SDK=${SDK:-$HERE/../pcgeos-1-sdk-v2}
export SDK
if [ "$1" = "all" ]; then
  GWLANG=en "$0" test
  GWLANG=de "$0" test
  exit 0
fi
L=${GWLANG:-de}
export GWLANG=$L
if [ "$L" = "en" ]; then OUTNAME=GWTESTEN.GEO; echo '%define LANG_EN' > app/lang.inc
else OUTNAME=GWTEST.GEO; echo '; German version (GWLANG=en: English)' > app/lang.inc; fi
(cd icon && python3 make_icon.py >/dev/null && python3 build_monikers.py >/dev/null)
python3 tools/gen_icon_inc.py
python3 tools/gen_texts.py $L >/dev/null
(cd "$SDK" && perl sdk.pl build --project "$HERE/app" >/dev/null)
mkdir -p out
perl tools/postbuild.pl "$SDK/build/gwtest/gwtest.geo" out/$OUTNAME icon 640 460
# Emulator-Test (braucht python3 mit unicorn und pillow)
if [ "$1" = "test" ]; then
  T=test_gwtest.py; [ "$L" = "en" ] && T=test_en.py
  (cd test && nasm -f bin -I "$SDK/tools/ensemble12/" -I ../app/ -o g.bin wrap.nasm && python3 $T)
fi
