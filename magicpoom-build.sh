#!/bin/bash
# MAGIC POOM BALL build script (v0.7)
# Puts MAGIC POOM BALL into the POOM firmware at ~/esp/the_poom and builds it.
# Run it with:  bash ~/Downloads/magicpoom-build.sh

POOM="$HOME/esp/the_poom"
APP="$POOM/applications/poom_app_pack"

fail() { echo; echo "BUILD FAILED: $1"; exit 1; }

# 1. Find the MAGIC POOM BALL files: the newest MagicPoom zip in Downloads or on the Desktop
#    (or the folder Safari makes when it unzips by itself)
ZIP="$(ls -t "$HOME"/Downloads/MagicPoom-v0.7*.zip "$HOME"/Desktop/MagicPoom-v0.7*.zip 2>/dev/null | head -1)"

TMP="$(mktemp -d)"
if [ -n "$ZIP" ]; then
  echo "Using $ZIP"
  unzip -q -o "$ZIP" -d "$TMP" || fail "couldn't unzip $ZIP"
else
  DIR="$(ls -td "$HOME"/Downloads/MagicPoom-v0.7*/ "$HOME"/Desktop/MagicPoom-v0.7*/ 2>/dev/null | head -1)"
  [ -n "$DIR" ] || fail "there's no MagicPoom-v0.7 zip or folder in Downloads or on the Desktop"
  echo "Using the folder $DIR"
  cp -R "$DIR/." "$TMP/"
fi

C_FILE="$(find "$TMP" -path '*applications/poom_app_pack/src/menu_magic.c' | head -1)"
[ -n "$C_FILE" ] || fail "menu_magic.c isn't in the MAGIC POOM BALL files"
SRC="${C_FILE%/applications/poom_app_pack/src/menu_magic.c}"

# 2. Check the POOM firmware is there
[ -d "$POOM/.git" ] || fail "the POOM firmware isn't at $POOM"

# 3. Copy MAGIC POOM BALL in
for f in menu_magic.c magic_core.c magic_core.h mg_text.inc mg_draw.inc mg_float.inc mg_show.inc; do
  cp "$SRC/applications/poom_app_pack/src/$f" "$APP/src/" || fail "couldn't copy $f"
done
cp "$SRC/applications/poom_app_pack/include/menu_magic.h" "$APP/include/" || fail "couldn't copy menu_magic.h"
cp "$SRC/tools/add_to_menu.py" "$TMP/add_to_menu.py" || fail "couldn't find add_to_menu.py"

# 4. Turn on ESP-IDF
if ! command -v idf.py >/dev/null 2>&1; then
  for f in "${IDF_PATH:-/no/such/path}/export.sh" \
           "$HOME/esp/esp-idf/export.sh" \
           "$HOME"/esp/v6.1*/esp-idf/export.sh \
           "$HOME"/.espressif/v6.1*/esp-idf/export.sh \
           "$HOME"/esp/*/esp-idf/export.sh \
           "$HOME"/.espressif/*/esp-idf/export.sh \
           "$HOME"/.espressif/tools/activate_idf_v6*.sh; do
    if [ -f "$f" ]; then
      echo "Turning on ESP-IDF from $f"
      . "$f" > /tmp/magicpoom-idf.log 2>&1
      break
    fi
  done
fi
command -v idf.py >/dev/null 2>&1 || fail "couldn't find ESP-IDF on this Mac"

# 5. Add MAGIC POOM BALL to THE GAMER menu (safe to run again, and leaves your other apps alone)
cd "$POOM" || fail "couldn't open $POOM"
python3 "$TMP/add_to_menu.py" "$POOM/applications/poom_menu/src/poom_menu.c" || fail "the menu change didn't fit this POOM firmware"
echo "MAGIC POOM BALL files in place"
rm -rf "$TMP"

# 6. New files need the build to look at the app folder again
touch "$APP/CMakeLists.txt"

# 7. Build in the same folder BEACON Buddies uses, so only what's new gets built, with the POOM's own
#    memory settings.
B="build/beacon"
[ -f sdkconfig.esp32c5.ram_optimization ] || fail "this POOM firmware is missing its memory settings. Update it, then run this again"
mkdir -p "$B"

write_settings() {
  cat > "$B/beacon.defaults" <<'SETTINGS'
CONFIG_COMPILER_OPTIMIZATION_SIZE=y
CONFIG_ESPTOOLPY_FLASHMODE_DIO=y
CONFIG_ESPTOOLPY_FLASHFREQ_80M=y
CONFIG_ESPTOOLPY_FLASHSIZE_8MB=y
CONFIG_ESP_WIFI_STATIC_RX_BUFFER_NUM=10
CONFIG_ESP_WIFI_RX_BA_WIN=6
SETTINGS
  # with several added apps the space runs out. Leaving out the firmware's debug messages (they only
  # ever show on a computer plugged in by USB) makes about 115 KB of room
  if [ -f "$B/make-room" ]; then
    cat >> "$B/beacon.defaults" <<'SETTINGS'
CONFIG_LOG_DEFAULT_LEVEL_WARN=y
CONFIG_LOG_MAXIMUM_EQUALS_DEFAULT=y
CONFIG_COMPILER_OPTIMIZATION_ASSERTIONS_SILENT=y
CONFIG_COMPILER_OPTIMIZATION_CHECKS_SILENT=y
CONFIG_BT_STACK_NO_LOG=y
SETTINGS
  fi
  # still not enough: keep the list of website certificates short (the well-known ones stay). That's
  # about 40 KB more
  if [ -f "$B/make-more-room" ]; then
    echo "CONFIG_MBEDTLS_CERTIFICATE_BUNDLE_DEFAULT_CMN=y" >> "$B/beacon.defaults"
  fi
  # start the settings afresh if the POOM's own, or these, have changed
  SUM="$(cat sdkconfig.defaults sdkconfig.esp32c5.ram_optimization "$B/beacon.defaults" | cksum)"
  [ "$SUM" = "$(cat "$B/settings.sum" 2>/dev/null)" ] || rm -f "$B/sdkconfig"
  echo "$SUM" > "$B/settings.sum"
}

LOG="/tmp/magicpoom-build.log"
set -o pipefail
build() {
  write_settings
  idf.py -B "$B" -D IDF_TARGET=esp32c5 -D SDKCONFIG="$B/sdkconfig" \
    -D "SDKCONFIG_DEFAULTS=sdkconfig.defaults;sdkconfig.esp32c5.ram_optimization;$B/beacon.defaults" build 2>&1 | tee "$LOG"
}
full() { grep -q -i "too small\|partition.*overflow\|overflowed" "$LOG"; }

until build; do
  full || fail "the firmware didn't build (the error is above)"
  if [ ! -f "$B/make-room" ]; then
    touch "$B/make-room"
  elif [ ! -f "$B/make-more-room" ]; then
    touch "$B/make-more-room"
  else
    fail "the POOM's app space is full. Nothing on your POOM changed. Copy what Terminal shows and post it at github.com/jaychugstein/MAGIC-POOM-BALL/issues"
  fi
  echo
  echo "Almost there: your apps need a bit more room. Building again to make some. This one takes a while."
  echo
done

grep -q '^CONFIG_SPIRAM=y' "$B/sdkconfig" || fail "the POOM's extra memory didn't switch on. Copy what Terminal shows and post it at github.com/jaychugstein/MAGIC-POOM-BALL/issues"

echo
grep -i "bytes.*free" "$LOG" | tail -1
echo "BUILD OK"
