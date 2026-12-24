# JosEV's charger and car simulators with mexido as their EXI codec.
# Build contexts: the iso15118 checkout, and "source", this repository.
FROM python:3.10-slim-trixie AS build
RUN apt-get update && apt-get install -y --no-install-recommends cmake g++ ninja-build && rm -rf /var/lib/apt/lists/*
COPY --from=source CMakeLists.txt /mexido/
COPY --from=source include /mexido/include
COPY --from=source examples/v2g/CMakeLists.txt /mexido/examples/v2g/
COPY --from=source examples/v2g/include /mexido/examples/v2g/include
COPY --from=source examples/v2g/src /mexido/examples/v2g/src
COPY --from=source examples/v2g/secc /mexido/examples/v2g/secc
COPY --from=source examples/v2g/python /mexido/examples/v2g/python
RUN cmake -S /mexido -B /build -G Ninja -DCMAKE_BUILD_TYPE=Release -DMEXIDO_TESTS=OFF -DMEXIDO_TOOL=OFF \
    && cmake --build /build --target mexido_v2g_python -j4

# No Java here, so nothing can fall back to the old codec.
FROM python:3.10-slim-trixie AS mexido
RUN apt-get update && apt-get install -y --no-install-recommends iproute2 openssl && rm -rf /var/lib/apt/lists/*
RUN pip install --no-cache-dir "environs>=14.1,<15" cryptography==44.0.0 pydantic==2.10.6 \
    "psutil>=6.1.1,<7" py4j aiofile==3.7.4
COPY iso15118 /josev/iso15118
RUN cd /josev/iso15118/shared/pki && bash create_certs.sh -v iso-2 >/dev/null 2>&1 \
    && test -s iso15118_2/certs/contractLeafCert.der
COPY --from=build /build/examples/v2g/python/mexido_v2g /packages/mexido_v2g
COPY --from=source examples/v2g/python/josev/start.py examples/v2g/python/josev/inside.sh examples/v2g/python/josev/signatures.py /
ENV PYTHONPATH=/josev:/packages
WORKDIR /josev

# With the Java codec as well, to let the two codecs talk to each other.
FROM mexido AS java
RUN apt-get update && apt-get install -y --no-install-recommends default-jre-headless && rm -rf /var/lib/apt/lists/*
