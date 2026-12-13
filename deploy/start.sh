#!/bin/sh
set -eu
case "$PORT" in ''|*[!0-9]*) exit 1 ;; esac
install -d -m 700 -o www-data -g www-data /app/data
printf 'Listen %s\n' "$PORT" > /etc/apache2/ports.conf
# Debian envvars checks optional variables before assigning defaults.
set +u
. /etc/apache2/envvars
set -u
mkdir -p "$APACHE_RUN_DIR" "$APACHE_LOCK_DIR"
exec /usr/sbin/apache2 -D FOREGROUND
