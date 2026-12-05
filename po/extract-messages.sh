#!/bin/sh
set -e

BASEDIR="../src/" # root of translatable sources
PROJECT="bcachefs_ksystemstats_plugin"
BUGADDR="https://github.com/neila-a/Bcachefs_KSystemStats_Plugin/issues"
WDIR=$(pwd)

echo "Preparing rc files"
cd "$BASEDIR"
# we use simple sorting to make sure the lines do not jump around too much from system to system
find . \( -name '*.rc' -o -name '*.ui' -o -name '*.kcfg' \) | sort > "$WDIR/rcfiles.list"
xargs -r --arg-file="$WDIR/rcfiles.list" extractrc > "$WDIR/rc.cpp"
cd "$WDIR"
echo "Done preparing rc files"

echo "Extracting messages"
cd "$BASEDIR"
# see above on sorting
find . \( -name '*.cpp' -o -name '*.h' -o -name '*.c' \) | sort > "$WDIR/infiles.list"
echo "rc.cpp" >> "$WDIR/infiles.list"
cd "$WDIR"
xgettext --from-code=UTF-8 -C -kde -ci18n \
    -ki18n:1 -ki18nc:1c,2 -ki18np:1,2 -ki18ncp:1c,2,3 \
    -ki18nd:2 -ki18ndc:2c,3 -ki18ndp:2,3 -ki18ndcp:2c,3,4 \
    -ktr2i18n:1 -kI18N_NOOP:1 -kI18N_NOOP2:1c,2 -kaliasLocale \
    -kki18n:1 -kki18nc:1c,2 -kki18np:1,2 -kki18ncp:1c,2,3 \
    --package-name="$PROJECT" --package-version=0.1.0 \
    --msgid-bugs-address="$BUGADDR" \
    --files-from=infiles.list -D "$BASEDIR" -D "$WDIR" -o "$PROJECT.pot"
echo "Done extracting messages"

echo "Merging translations"
for cat in $(find . -name '*.po'); do
    echo "$cat"
    msgmerge --update --backup=none "$cat" "$PROJECT.pot"
done
echo "Done merging translations"

echo "Cleaning up"
rm -f rcfiles.list infiles.list rc.cpp
echo "Done"
