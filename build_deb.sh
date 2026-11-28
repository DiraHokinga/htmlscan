#!/bin/sh
set -eu

NAME=htmlscan
VERSION=$(cat VERSION)
ARCH=$(dpkg --print-architecture)
ROOT=build/pkg/${NAME}_${VERSION}_${ARCH}

# Проверка совпадения версии в VERSION и тега при сборке по тегу v*
if [ -n "${GITHUB_REF_NAME:-}" ]; then
    case "$GITHUB_REF_NAME" in
        v*)
            TAG_VER="${GITHUB_REF_NAME#v}"
            if [ "$VERSION" != "$TAG_VER" ]; then
                echo "Error: VERSION ($VERSION) does not match tag ($GITHUB_REF_NAME)" >&2
                exit 1
            fi
            ;;
    esac
fi

# Флаги усиления защиты, принятые в Debian и Ubuntu
export CFLAGS="$(dpkg-buildflags --get CFLAGS)"
export LDFLAGS="$(dpkg-buildflags --get LDFLAGS)"
export CPPFLAGS="$(dpkg-buildflags --get CPPFLAGS)"

cmake -S . -B build/release -DCMAKE_BUILD_TYPE=Release \
      -DCMAKE_INSTALL_PREFIX=/usr -DBUILD_TESTING=OFF
cmake --build build/release

rm -rf "$ROOT"
DESTDIR="$PWD/$ROOT" cmake --install build/release --strip

# Автоматическое определение зависимостей по связанным библиотекам
mkdir -p debian && touch debian/control
DEPENDS=$(dpkg-shlibdeps -O -e"$ROOT/usr/bin/$NAME" | sed 's/^shlibs:Depends=//')
rm -rf debian

mkdir -p "$ROOT/DEBIAN" "$ROOT/usr/share/doc/$NAME" dist
sed -e "s/@VERSION@/$VERSION/" -e "s/@ARCH@/$ARCH/" -e "s/@DEPENDS@/$DEPENDS/" \
    packaging/DEBIAN/control > "$ROOT/DEBIAN/control"

install -m 0644 packaging/DEBIAN/conffiles "$ROOT/DEBIAN/conffiles"
install -m 0644 packaging/copyright "$ROOT/usr/share/doc/$NAME/copyright"
gzip -9n -c packaging/changelog > "$ROOT/usr/share/doc/$NAME/changelog.gz"
chmod 0644 "$ROOT/usr/share/doc/$NAME/changelog.gz"
chmod -R go-w "$ROOT"

dpkg-deb --root-owner-group --build "$ROOT" dist/
