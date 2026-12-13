FROM debian:bookworm-slim AS build
RUN apt-get update && apt-get install -y --no-install-recommends gcc libc6-dev libsqlite3-dev libssl-dev libcurl4-openssl-dev && rm -rf /var/lib/apt/lists/*
COPY backend.c /src/backend.c
COPY src/ /src/src/
RUN cc -std=gnu11 -Wall -Wextra -O2 /src/backend.c /src/src/*.c -lsqlite3 -lcurl -lcrypto -lm -o /tmp/daily

FROM debian:bookworm-slim
RUN apt-get update && apt-get install -y --no-install-recommends apache2 libcurl4 ca-certificates libsqlite3-0 libssl3 && rm -rf /var/lib/apt/lists/* && a2dismod mpm_event && a2enmod mpm_prefork cgi && a2disconf serve-cgi-bin
WORKDIR /app
COPY --from=build /tmp/daily /app/api/daily
COPY web/ /app/web/
COPY deploy/apache.conf /etc/apache2/sites-available/000-default.conf
COPY deploy/start.sh /usr/local/bin/start-daily
RUN chmod 755 /usr/local/bin/start-daily /app/api/daily && chmod -R a+rX /app/web
ENV PORT=10000
EXPOSE 10000
CMD ["/usr/local/bin/start-daily"]
