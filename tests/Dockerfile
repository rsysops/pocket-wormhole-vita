# The PC tests' image: g++, libpng, and OpenGL ES 3 on EGL with Mesa's
# software renderer (llvmpipe), so the rendering test can draw offscreen with
# no GPU. tests/docker.sh builds it and runs the tests in it.
FROM ubuntu:24.04

RUN apt-get update \
    && apt-get install -y --no-install-recommends \
        g++ libpng-dev zlib1g-dev libgles-dev libegl-dev libegl-mesa0 libgl1-mesa-dri \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /workspace
