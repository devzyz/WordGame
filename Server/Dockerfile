# syntax=docker/dockerfile:1

FROM golang:1.26-alpine AS builder

WORKDIR /src

RUN apk add --no-cache ca-certificates tzdata

COPY go.mod go.sum ./
RUN go mod download

COPY . .
RUN CGO_ENABLED=0 GOOS=linux GOARCH=amd64 go build \
    -trimpath \
    -ldflags="-s -w" \
    -o /out/wordgame-server \
    ./cmd/server

FROM alpine:3.22

RUN apk add --no-cache ca-certificates postgresql-client tzdata \
    && addgroup -S wordgame \
    && adduser -S -G wordgame wordgame

WORKDIR /app

RUN mkdir -p /app/configs /app/migrations

COPY --from=builder /out/wordgame-server /app/wordgame-server
COPY configs/config.example.yaml /app/configs/config.yaml
COPY migrations/*.sql /app/migrations/
COPY scripts /app/scripts

RUN mkdir -p /app/storage \
    && chmod +x /app/scripts/*.sh \
    && chown -R wordgame:wordgame /app

USER wordgame

EXPOSE 9060

ENTRYPOINT ["/app/wordgame-server"]
