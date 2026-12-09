FROM ubuntu:24.04

ENV DEBIAN_FRONTEND=noninteractive

# 既存の apt-get install ブロックに nodejs と npm を追加
RUN apt-get update && apt-get install -y --no-install-recommends \
    build-essential \
    make \
    python3 \
    curl \
    ca-certificates \
    xz-utils \
    git \
    jq \
    nodejs \
    npm \
    texinfo \
    bison \
    flex \
    libgmp-dev \
    libmpfr-dev \
    && rm -rf /var/lib/apt/lists/*

RUN mkdir -p /opt/llvm-mc6809 && \
    API_URL=$(printf "https://api.%s/repos/markrvmurray/llvm-mc6809/releases/latest" "github.com") && \
    RELEASE_URL=$(curl -sL -H "Accept: application/vnd.github+json" "${API_URL}" \

      | jq -r '.assets[] | select(.name | test("linux.*x86_64|x86_64.*linux"; "i")) | .browser_download_url' \
      | head -n 1) && \
    echo "Downloading: ${RELEASE_URL}" && \
    test -n "${RELEASE_URL}" && \
    curl -fL "${RELEASE_URL}" -o /tmp/llvm-mc6809.tar && \
    tar -xf /tmp/llvm-mc6809.tar -C /opt/llvm-mc6809 --strip-components=1 && \
    rm -f /tmp/llvm-mc6809.tar

ENV PATH="/opt/llvm-mc6809/bin:${PATH}"

WORKDIR /workspaces/pnx-fm7-sdk

COPY tools/build_m6809_gdb.sh /tmp/build_m6809_gdb.sh
RUN bash /tmp/build_m6809_gdb.sh && rm -f /tmp/build_m6809_gdb.sh
