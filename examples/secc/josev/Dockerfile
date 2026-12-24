# JosEV's car simulator with the versions its code needs. Build context: the iso15118 checkout.
FROM python:3.10-slim-bookworm
RUN apt-get update && apt-get install -y --no-install-recommends default-jre-headless iproute2 \
    && rm -rf /var/lib/apt/lists/*
RUN pip install --no-cache-dir "environs>=14.1,<15" cryptography==44.0.0 pydantic==2.10.6 \
    "psutil>=6.1.1,<7" py4j aiofile==3.7.4
COPY iso15118 /josev/iso15118
WORKDIR /josev
