# Base is supplied as a registry digest by the CI workflow.
ARG BASE_IMAGE
FROM ${BASE_IMAGE}
RUN apt-get -o Acquire::Retries=3 update && \
    DEBIAN_FRONTEND=noninteractive apt-get -o Acquire::Retries=3 install -y --no-install-recommends \
      ca-certificates git bash make just gcc-14 g++-14 clang-19 libclang-rt-19-dev binutils python3 \
      python3-venv libsqlite3-dev ccache file xz-utils pkg-config && \
    DEBIAN_FRONTEND=noninteractive apt-get -o Acquire::Retries=3 upgrade -y --no-install-recommends --with-new-pkgs && \
    rm -rf /var/lib/apt/lists/*
