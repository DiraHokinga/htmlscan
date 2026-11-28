FROM ubuntu:24.04 AS builder
ENV DEBIAN_FRONTEND=noninteractive
WORKDIR /src

COPY build-deps.txt .
RUN apt-get update && xargs -a build-deps.txt apt-get install -y --no-install-recommends && rm -rf /var/lib/apt/lists/*

COPY VERSION CMakeLists.txt ./
COPY src ./src
COPY packaging ./packaging

RUN cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr -DBUILD_TESTING=OFF && \
    cmake --build build && \
    DESTDIR=/out cmake --install build --strip

FROM ubuntu:24.04
ENV DEBIAN_FRONTEND=noninteractive
RUN apt-get update && \
    apt-get install -y --no-install-recommends libxml2 libmicrohttpd12 curl ca-certificates && \
    rm -rf /var/lib/apt/lists/* && \
    useradd --system --create-home --uid 10001 app

COPY --from=builder /out/usr/bin/htmlscan /usr/bin/htmlscan
COPY --from=builder /out/etc/htmlscan /etc/htmlscan

USER app
EXPOSE 8080
HEALTHCHECK --interval=30s --timeout=3s --start-period=5s --retries=3 \
    CMD curl -fsS http://127.0.0 || exit 1

CMD ["htmlscan", "serve"]
