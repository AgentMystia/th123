# Python 3.12.16, Debian bookworm, linux/amd64 (Wine32 needs i386).
FROM docker.io/library/python:3.12-slim-bookworm@sha256:139b4d7d7a59d354cc889099e972f4b3e1652b71ee03209024e74c76660d8ac7

RUN dpkg --add-architecture i386 \
    && apt-get -o Acquire::Retries=3 update \
    && DEBIAN_FRONTEND=noninteractive apt-get -o Acquire::Retries=3 install -y --no-install-recommends \
        ca-certificates curl make procps locales cabextract p7zip-full msitools \
        libarchive-tools wine wine32:i386 \
    && echo 'ja_JP.UTF-8 UTF-8' > /etc/locale.gen && locale-gen \
    && rm -rf /var/lib/apt/lists/*

RUN python3 -m pip install --disable-pip-version-check --no-cache-dir \
        pefile==2024.8.26 capstone==5.0.9 pytest==9.2.0 \
        iniconfig==2.3.1 packaging==26.4 pluggy==1.7.0 pygments==2.21.1

ENV TH123_DEV=/workspace/th123-dev TH123_ORIGINAL=/workspace/th123-original \
    WINEPREFIX=/workspace/th123-dev/wineprefix WINEARCH=win32 WINEDEBUG=-all \
    WINEDLLOVERRIDES="mscoree,mshtml=" PYTHONDONTWRITEBYTECODE=1 PYTHONUNBUFFERED=1
WORKDIR /workspace/th123
COPY project.toml ./
COPY tools/project.py tools/setup_runtime.py tools/
RUN python3 tools/setup_runtime.py
COPY config/inputs.json config/
COPY tools/check_inputs.py tools/codec_build.py tools/
COPY tools/ci/setup_toolchain.sh tools/ci/
ENV PYTEST_ADDOPTS="-p no:cacheprovider" TH123_TOOLCHAIN=ci
# mspdb80.dll (needed by LINK /DEBUG) authenticates its mspdbsrv RPC channel
# with NTLM; Wine's secur32 delegates the NTLM exchange to Samba's ntlm_auth.
RUN apt-get -o Acquire::Retries=3 update \
    && DEBIAN_FRONTEND=noninteractive apt-get -o Acquire::Retries=3 install -y --no-install-recommends winbind \
    && rm -rf /var/lib/apt/lists/*

# As in Actions, a read-only cache of th123-dev/tools is optional. Check the
# complete tool directory digests for both fresh downloads and cache hits.
RUN if [ -d /cache/th123-tools ]; then cp -a /cache/th123-tools/. "$TH123_DEV/tools/"; fi \
    && bash -n tools/ci/setup_toolchain.sh && bash tools/ci/setup_toolchain.sh \
    && python3 tools/check_inputs.py --tools-only

# LINK reads the wall clock through Wine's ntdll, which asks glibc for it.
# fake_time.c presents the declared release TimeDateStamp to the link instead.
# One copy per ELF class in the multiarch directories lets the bare soname in
# LD_PRELOAD resolve without loader warnings in the 32-bit and 64-bit helpers.
# Kept after the toolchain so that editing it never downloads the toolchain again.
COPY tools/ci/fake_time.c /tmp/fake_time.c
RUN apt-get -o Acquire::Retries=3 update \
    && DEBIAN_FRONTEND=noninteractive apt-get -o Acquire::Retries=3 install -y --no-install-recommends \
        gcc-multilib libc6-dev-i386 \
    && gcc -m32 -O2 -shared -fPIC -Wall -o /usr/lib/i386-linux-gnu/libth123faketime.so /tmp/fake_time.c -ldl \
    && gcc -O2 -shared -fPIC -Wall -o /usr/lib/x86_64-linux-gnu/libth123faketime.so /tmp/fake_time.c -ldl \
    && ldconfig && rm -f /tmp/fake_time.c \
    && rm -rf /var/lib/apt/lists/*
CMD ["bash", "tools/ci/verify.sh"]
