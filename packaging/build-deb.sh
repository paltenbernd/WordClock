#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2019-2026 Peter Altenbernd <peter.altenbernd@h-da.de>
# SPDX-License-Identifier: GPL-3.0-or-later
#
# Baut Word Clock mit qmake6 und erzeugt das DEB in build/.
#
#   packaging/build-deb.sh
#
# Benoetigt: qmake6, qt6-base-dev, qt6-l10n-tools, build-essential, dpkg-dev
# Die Unit-Tests laufen beim Bauen mit; ein Fehlschlag verhindert das DEB.
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD="$ROOT/build"
OBJ="$BUILD/obj"
STAGE="$BUILD/pkgroot"

PACKAGE=wordclock
APP_ID=de.h_da.WordClock
VERSION="$(sed -n 's/^WC_VERSION *= *//p' "$ROOT/.qmake.conf" | tr -d '[:space:]')"
[ -n "$VERSION" ] || { echo "WC_VERSION nicht in .qmake.conf gefunden" >&2; exit 1; }
ARCH="$(dpkg --print-architecture)"
MAINTAINER="Peter Altenbernd <peter.altenbernd@h-da.de>"
DEB="$BUILD/${PACKAGE}_${VERSION}_${ARCH}.deb"

QMAKE="$(command -v qmake6 || true)"
[ -n "$QMAKE" ] || QMAKE=/usr/lib/qt6/bin/qmake
[ -x "$QMAKE" ] || { echo "qmake6 nicht gefunden (Paket qmake6 / qt6-base-dev installieren)" >&2; exit 1; }

# Version in der MetaInfo-Datei muss zur Projektversion passen
grep -q "release version=\"$VERSION\"" "$ROOT/packaging/$APP_ID.metainfo.xml" || {
    echo "Version $VERSION fehlt in packaging/$APP_ID.metainfo.xml (<releases>)" >&2; exit 1; }

echo "==> Baue $PACKAGE $VERSION ($ARCH)"
rm -rf "$OBJ" "$STAGE"
mkdir -p "$OBJ" "$STAGE"

# "make" fuehrt auch die Unit-Tests aus; schlaegt einer fehl, bricht das Skript hier ab.
( cd "$OBJ" && "$QMAKE" "$ROOT/WordClock.pro" CONFIG+=release PREFIX=/usr && make -j"$(nproc)" )
( cd "$OBJ" && make install INSTALL_ROOT="$STAGE" )
strip --strip-unneeded --remove-section=.comment --remove-section=.note "$STAGE/usr/bin/$PACKAGE"

# Manpage komprimieren (Debian-Policy)
gzip -9n "$STAGE/usr/share/man/man1/$PACKAGE.1"

# Dokumentation nach Debian-Konvention
DOC="$STAGE/usr/share/doc/$PACKAGE"
install -d "$DOC"
install -m 644 "$ROOT/packaging/copyright" "$DOC/copyright"
gzip -9n -c "$ROOT/packaging/changelog" > "$DOC/changelog.gz"
chmod 644 "$DOC/changelog.gz"

# Abhaengigkeiten aus den gelinkten Bibliotheken ermitteln
SHLIBS_TMP="$(mktemp -d)"
trap 'rm -rf "$SHLIBS_TMP"' EXIT
mkdir -p "$SHLIBS_TMP/debian"
printf 'Source: %s\n\nPackage: %s\nArchitecture: any\n' "$PACKAGE" "$PACKAGE" > "$SHLIBS_TMP/debian/control"
DEPENDS="$(cd "$SHLIBS_TMP" && dpkg-shlibdeps -O "$STAGE/usr/bin/$PACKAGE" 2>/dev/null | sed -n 's/^shlibs:Depends=//p')"
# Das SVG-Icon braucht das Qt-SVG-Plugin (wird nicht gelinkt, nur geladen)
DEPENDS="$DEPENDS, libqt6svg6"

INSTALLED_SIZE="$(du -sk --exclude=DEBIAN "$STAGE" | cut -f1)"

install -d "$STAGE/DEBIAN"
cat > "$STAGE/DEBIAN/control" <<EOF
Package: $PACKAGE
Version: $VERSION
Architecture: $ARCH
Maintainer: $MAINTAINER
Installed-Size: $INSTALLED_SIZE
Depends: $DEPENDS
Section: utils
Priority: optional
Description: Word clock showing the time in German words
 Word Clock displays the current time as a German sentence on a grid
 of letters, like the well-known word clocks for the wall
 (e.g. "ES IST FUENF VOR HALB ACHT").
EOF

# Icon-Cache und Desktop-Datenbank werden ueber dpkg-Trigger von
# hicolor-icon-theme bzw. desktop-file-utils aktualisiert.

find "$STAGE" -type d -exec chmod 755 {} +
find "$STAGE/usr/share" -type f -exec chmod 644 {} +

dpkg-deb --root-owner-group -Zxz --build "$STAGE" "$DEB"

echo "==> Fertig: $DEB"
