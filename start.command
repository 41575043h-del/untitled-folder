#!/bin/zsh
set -eu
cd "$(dirname "$0")"
root="$PWD"
umask 077
mkdir -p data api
cc -std=c11 -Wall -Wextra -O2 backend.c src/*.c -lsqlite3 -lcurl -o api/daily.new
mv api/daily.new api/daily
cc -std=c11 -Wall -Wextra -O2 server.c -o api/server.new
mv api/server.new api/server
exec ./api/server
