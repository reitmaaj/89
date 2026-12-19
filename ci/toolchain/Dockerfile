# Base is supplied as a registry digest by the CI workflow.
ARG BASE_IMAGE
FROM ${BASE_IMAGE}
RUN apt-get -o Acquire::Retries=3 update && \
    DEBIAN_FRONTEND=noninteractive apt-get -o Acquire::Retries=3 install -y --no-install-recommends \
      ca-certificates git bash make gcc-14 g++-14 clang-19 binutils python3 \
      python3-venv ccache file xz-utils && \
    rm -rf /var/lib/apt/lists/*
