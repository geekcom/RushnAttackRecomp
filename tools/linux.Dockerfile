# Toolchain for the Linux release: Ubuntu 22.04, so the build runs with glibc 2.35 and newer.
# The engine needs a newer CMake (3.24+) and SDL2 (2.24+) than 22.04 has; both are built here
# from Ubuntu 24.04's source packages.
FROM ubuntu:22.04
ENV DEBIAN_FRONTEND=noninteractive
RUN sed -i 's/^# *deb-src/deb-src/' /etc/apt/sources.list \
 && echo 'deb-src http://archive.ubuntu.com/ubuntu noble main universe' > /etc/apt/sources.list.d/noble-src.list \
 && apt-get update \
 && apt-get install -y --no-install-recommends build-essential cmake python3.11 git file patchelf dpkg-dev xz-utils \
 && apt-get build-dep -y --no-install-recommends libsdl2/jammy \
 && mkdir -p /opt/src && cd /opt/src && apt-get source libsdl2/noble cmake/noble
# SDL2 loads X11, Wayland and audio libraries at run time instead of linking to them.
RUN cd /opt/src/libsdl2-*/ \
 && cmake -S . -B /tmp/sdl -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/opt/sdl2 \
      -DSDL_STATIC=OFF -DSDL_TEST=OFF -DSDL_RPATH=OFF \
 && cmake --build /tmp/sdl --parallel && cmake --install /tmp/sdl && rm -rf /tmp/sdl \
 && install -D LICENSE.txt /opt/sdl2/share/licenses/SDL2/LICENSE.txt
RUN cd /opt/src/cmake-*/ \
 && ./bootstrap --prefix=/opt/cmake --parallel="$(nproc)" -- -DCMAKE_BUILD_TYPE=Release \
      -DCMAKE_USE_OPENSSL=OFF -DBUILD_TESTING=OFF -DBUILD_CursesDialog=OFF \
 && make -j"$(nproc)" && make install && rm -rf /opt/src
ENV PATH=/opt/cmake/bin:$PATH
