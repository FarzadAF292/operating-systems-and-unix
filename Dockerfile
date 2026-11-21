
FROM alpine:3.22

RUN apk add --no-cache flock

WORKDIR /app

COPY script.sh /app/script.sh

ENTRYPOINT ["/bin/sh", "/app/script.sh"]
