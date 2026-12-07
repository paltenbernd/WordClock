#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2019-2026 Peter Altenbernd <peter.altenbernd@h-da.de>
# SPDX-License-Identifier: GPL-3.0-or-later
#
# Baut Word Clock mit qmake6 und erzeugt die DEB-Pakete in build/:
#
#   wordclock_<Version>_<Arch>.deb         Programm
#   wordclock-plasma_<Version>_<Arch>.deb  Plasma-Hintergrund (Arbeitsflaeche/Sperrbildschirm)
#
#   packaging/build-deb.sh
#
# Benoetigt: qmake6, qt6-base-dev, qt6-l10n-tools, build-essential, dpkg-dev,
#            fuer wordclock-plasma zusaetzlich qt6-declarative-dev.
# Die Unit-Tests laufen beim Bauen mit; ein Fehlschlag verhindert die Pakete.
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD="$ROOT/build"
OBJ="$BUILD/obj"
INSTALL_ALL="$BUILD/install"          # alles, was "make install" liefert
STAGE_ROOT="$BUILD/pkgroot"           # je Paket ein Unterverzeichnis

APP_ID=de.h_da.WordClock
VERSION="$(sed -n 's/^WC_VERSION *= *//p' "$ROOT/.qmake.conf" | tr -d '[:space:]')"
[ -n "$VERSION" ] || { echo "WC_VERSION nicht in .qmake.conf gefunden" >&2; exit 1; }
ARCH="$(dpkg --print-architecture)"
MAINTAINER="Peter Altenbernd <peter.altenbernd@h-da.de>"

QMAKE="$(command -v qmake6 || true)"
[ -n "$QMAKE" ] || QMAKE=/usr/lib/qt6/bin/qmake
[ -x "$QMAKE" ] || { echo "qmake6 nicht gefunden (Paket qmake6 / qt6-base-dev installieren)" >&2; exit 1; }
QT_QML_DIR="$("$QMAKE" -query QT_INSTALL_QML)"

# Version in der MetaInfo-Datei muss zur Projektversion passen
grep -q "release version=\"$VERSION\"" "$ROOT/packaging/$APP_ID.metainfo.xml" || {
    echo "Version $VERSION fehlt in packaging/$APP_ID.metainfo.xml (<releases>)" >&2; exit 1; }

echo "==> Baue Word Clock $VERSION ($ARCH)"
rm -rf "$OBJ" "$INSTALL_ALL" "$STAGE_ROOT"
mkdir -p "$OBJ" "$INSTALL_ALL" "$STAGE_ROOT"

# "make" fuehrt auch die Unit-Tests aus; schlaegt einer fehl, bricht das Skript hier ab.
( cd "$OBJ" && "$QMAKE" "$ROOT/WordClock.pro" CONFIG+=release PREFIX=/usr && make -j"$(nproc)" )
( cd "$OBJ" && make install INSTALL_ROOT="$INSTALL_ALL" )

SHLIBS_TMP="$(mktemp -d)"
trap 'rm -rf "$SHLIBS_TMP"' EXIT

# Verschiebt einen Pfad (relativ zu /) aus der Gesamtinstallation in ein Paket
take() {
    local stage="$1" path="$2"
    [ -e "$INSTALL_ALL$path" ] || { echo "fehlt in der Installation: $path" >&2; exit 1; }
    mkdir -p "$stage$(dirname "$path")"
    mv "$INSTALL_ALL$path" "$stage$path"
}

# Ermittelt Abhaengigkeiten der ELF-Dateien eines Pakets
shlibdeps() {
    local package="$1"; shift
    mkdir -p "$SHLIBS_TMP/debian"
    printf 'Source: wordclock\n\nPackage: %s\nArchitecture: any\n' "$package" > "$SHLIBS_TMP/debian/control"
    (cd "$SHLIBS_TMP" && dpkg-shlibdeps -O "$@" 2>/dev/null | sed -n 's/^shlibs:Depends=//p')
}

# Baut ein DEB aus einem Staging-Verzeichnis
# build_deb <Paket> <Staging> <Depends> <Recommends> <Kurzbeschreibung> <Langbeschreibung>
build_deb() {
    local package="$1" stage="$2" depends="$3" recommends="$4" summary="$5" description="$6"
    local doc="$stage/usr/share/doc/$package"

    install -d "$doc"
    install -m 644 "$ROOT/packaging/copyright" "$doc/copyright"
    gzip -9n -c "$ROOT/packaging/changelog" > "$doc/changelog.gz"

    find "$stage" -type d -exec chmod 755 {} +
    find "$stage/usr/share" -type f -exec chmod 644 {} +

    install -d "$stage/DEBIAN"
    {
        echo "Package: $package"
        echo "Version: $VERSION"
        echo "Architecture: $ARCH"
        echo "Maintainer: $MAINTAINER"
        echo "Installed-Size: $(du -sk --exclude=DEBIAN "$stage" | cut -f1)"
        echo "Depends: $depends"
        [ -n "$recommends" ] && echo "Recommends: $recommends"
        echo "Section: utils"
        echo "Priority: optional"
        echo "Description: $summary"
        printf '%s\n' "$description"
    } > "$stage/DEBIAN/control"

    local deb="$BUILD/${package}_${VERSION}_${ARCH}.deb"
    dpkg-deb --root-owner-group -Zxz --build "$stage" "$deb"
    echo "==> Fertig: $deb"
}

# ---------------------------------------------------------------------------
# wordclock-plasma: QML-Modul + Plasma-Hintergrund (nur wenn mitgebaut)
# ---------------------------------------------------------------------------
PLASMA_QML="$QT_QML_DIR/de/h_da/wordclock"
PLASMA_PKG=/usr/share/plasma/wallpapers/de.h_da.wordclock

if [ -d "$INSTALL_ALL$PLASMA_QML" ]; then
    STAGE="$STAGE_ROOT/wordclock-plasma"
    take "$STAGE" "$PLASMA_QML"
    take "$STAGE" "$PLASMA_PKG"

    # Ungueltiges JSON verwirft Plasma stillschweigend - die gepackte Datei pruefen
    if command -v python3 >/dev/null; then
        python3 -c 'import json,sys; json.load(open(sys.argv[1], encoding="utf-8"))' \
            "$STAGE$PLASMA_PKG/metadata.json" \
            || { echo "FEHLER: $PLASMA_PKG/metadata.json ist kein gueltiges JSON" >&2; exit 1; }
    fi

    strip --strip-unneeded --remove-section=.comment --remove-section=.note \
        "$STAGE$PLASMA_QML/libwordclockqmlplugin.so"
    chmod 644 "$STAGE$PLASMA_QML/libwordclockqmlplugin.so"

    DEPENDS="$(shlibdeps wordclock-plasma "$STAGE$PLASMA_QML/libwordclockqmlplugin.so")"
    # QML-Laufzeit fuer "import QtQuick" (wird geladen, nicht gelinkt)
    DEPENDS="$DEPENDS, qml6-module-qtquick"

    build_deb wordclock-plasma "$STAGE" "$DEPENDS" "plasma-workspace" \
        "Word clock wallpaper for KDE Plasma" \
" Shows the current time as a German sentence on a grid of letters
 (e.g. \"ES IST FUENF VOR HALB ACHT\") as wallpaper for the Plasma
 desktop and the lock screen.
 .
 Select it in System Settings under Screen Locking > Appearance, or as
 desktop wallpaper. Together with unlocking without a password, the
 lock screen works as a screen saver."
else
    echo "==> Plasma-Hintergrund nicht gebaut (qt6-declarative-dev fehlt) - nur wordclock"
fi

# ---------------------------------------------------------------------------
# wordclock: Programm (alles Uebrige)
# ---------------------------------------------------------------------------
STAGE="$STAGE_ROOT/wordclock"
mkdir -p "$STAGE"
cp -a "$INSTALL_ALL/." "$STAGE/"
strip --strip-unneeded --remove-section=.comment --remove-section=.note "$STAGE/usr/bin/wordclock"
gzip -9n "$STAGE/usr/share/man/man1/wordclock.1"      # Manpage komprimieren (Debian-Policy)

DEPENDS="$(shlibdeps wordclock "$STAGE/usr/bin/wordclock")"
# Das SVG-Icon braucht das Qt-SVG-Plugin (wird nicht gelinkt, nur geladen)
DEPENDS="$DEPENDS, libqt6svg6"

# Icon-Cache und Desktop-Datenbank werden ueber dpkg-Trigger von
# hicolor-icon-theme bzw. desktop-file-utils aktualisiert.
build_deb wordclock "$STAGE" "$DEPENDS" "" \
    "Word clock showing the time in German words" \
" Word Clock displays the current time as a German sentence on a grid
 of letters, like the well-known word clocks for the wall
 (e.g. \"ES IST FUENF VOR HALB ACHT\")."
