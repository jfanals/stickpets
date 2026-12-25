# The Studio: a child's own Ultimate, in Docker on the family's computer. Everything the child and their agents make
# lives in the /home/node volume; nothing of the host is mounted, and never the Docker socket.
FROM node:26-trixie-slim

# git, socat (the LAN port), and what the pet's simulator builds with (SDL2, PlatformIO)
RUN apt-get update && apt-get install -y --no-install-recommends \
      git socat ca-certificates curl build-essential pkg-config libsdl2-dev python3 python3-venv ripgrep procps less \
      sudo jq file unzip \
  && rm -rf /var/lib/apt/lists/* \
  && python3 -m venv /opt/pio && /opt/pio/bin/pip install --no-cache-dir platformio uv esptool \
  && ln -s /opt/pio/bin/pio /opt/pio/bin/uv /opt/pio/bin/uvx /opt/pio/bin/esptool /usr/local/bin/ \
  && echo 'node ALL=(ALL) NOPASSWD:ALL' >/etc/sudoers.d/node \
  && npm install -g pnpm@11.8.0

# The stick's toolchain and the simulator's, in the image: the first build works offline and fast. Builds keep their
# caches here too, so the folder belongs to node. PIO_PREFETCH=0 leaves it empty, for a Studio whose volume already
# has its toolchain (set STUDIO_PIO_DIR in the deploy settings).
ARG PIO_PREFETCH=1
ENV PLATFORMIO_CORE_DIR=/opt/platformio
COPY --chown=node:node sticks3 /tmp/sticks3
RUN mkdir -p /opt/platformio && chown node:node /opt/platformio
USER node
# Up to three tries: the downloads are large, and a next try keeps what is already installed.
RUN cd /tmp/sticks3 && export STICK=starter && get() { pio pkg install -s -e sticks3 -e sim; } \
  && { [ "$PIO_PREFETCH" = 0 ] || get || get || get; } && rm -rf /tmp/sticks3

# Ultimate at the pinned upstream commit (studio/ULTIMATE_PIN): a tested default, bumped about monthly.
ARG ULTIMATE_REPO=https://github.com/HazAT/ultimate
ARG ULTIMATE_PIN
USER root
RUN mkdir /opt/ultimate && chown node:node /opt/ultimate
USER node
RUN cd /opt/ultimate && git init -q && git remote add origin "$ULTIMATE_REPO" \
  && git fetch -q --depth 1 origin "${ULTIMATE_PIN:?set ULTIMATE_PIN}" && git checkout -q FETCH_HEAD \
  && pnpm install --frozen-lockfile
# The Studio (screen, server, Bun-Bun and the builders) is one of this Ultimate's built-in extensions; git leaves it out
# of the clone's status. /opt/studio keeps the start, the seeds for a family's first ~/.ultimate, and the release.
COPY --chown=node:node extension /opt/ultimate/extensions/studio
RUN echo /extensions/studio >>/opt/ultimate/.git/info/exclude
COPY --chown=node:node studio /opt/studio

# The pet's builds read secrets with ultimate-secret (sticks3/wifi_secrets.py); here it answers from ~/.studio/secrets. The
# Wi-Fi password is not here: the stick keeps its own (WIFI_FROM_NVS).
USER root
RUN printf '#!/bin/sh\ncat "$HOME/.studio/secrets/$1" 2>/dev/null || { echo "$1 is not set in the Studio" >&2; exit 1; }\n' \
      >/usr/local/bin/ultimate-secret && chmod 755 /usr/local/bin/ultimate-secret
USER node

ENV WIFI_FROM_NVS=1
WORKDIR /home/node
EXPOSE 4800
CMD ["/opt/studio/start"]
