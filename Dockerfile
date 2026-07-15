FROM ubuntu:22.04

# --------------------------------------------------
# Build arguments
# --------------------------------------------------
ARG AQT_VERSION="aqtinstall==3.3.0"
ARG QT_VERSION=6.10.2
ARG LINUXDEPLOY_VERSION=continuous
ARG LINUXDEPLOY_PLUGIN_QT_VERSION=continuous
ARG QT_PATH=/opt/Qt

ARG ADDITIONAL_PACKAGES="sudo git openssh-client ca-certificates build-essential curl python3 locales patchelf \
    libgl-dev libvulkan-dev libegl1-mesa-dev \
    libwayland-dev libwayland-client0 libwayland-server0 libwayland-cursor0 libwayland-egl1 libdecor-0-0 \
    libx11-dev libxext-dev libxrandr-dev \
    libxkbcommon-dev libxkbcommon-x11-0 \
    libgtk-3-0 libgtk-3-dev \
    libfontconfig1-dev libfreetype-dev libdbus-1-dev \
    libxcb1 libxcb1-dev \
    libxcb-cursor0 libxcb-icccm4 libxcb-image0 \
    libxcb-keysyms1 libxcb-render0 libxcb-render-util0 \
    libxcb-randr0 libxcb-shape0 libxcb-shm0 \
    libxcb-sync1 libxcb-xfixes0 libxcb-xinerama0 \
    libxcb-xkb1 libxcb-xinput0 \
    rsync file binutils wget libfuse2"

# --------------------------------------------------
# Environment
# --------------------------------------------------
ENV DEBIAN_FRONTEND=noninteractive \
    QT_VERSION=${QT_VERSION} \
    QT_PATH=${QT_PATH} \
    QT_GCC=${QT_PATH}/${QT_VERSION}/gcc_64 \
    PATH=${QT_PATH}/Tools/CMake/bin:${QT_PATH}/Tools/Ninja:${QT_PATH}/${QT_VERSION}/gcc_64/bin:$PATH


# --------------------------------------------------
# Install Qt
# --------------------------------------------------
RUN set -eux; \
    apt-get update; \
    apt-get install -y --no-install-recommends \
        python3-pip \
        libglib2.0-0; \
    \
    pip3 install --no-cache-dir "${AQT_VERSION}"; \
    \
    aqt install-qt \
        -O "${QT_PATH}" \
        linux desktop \
        "${QT_VERSION}" \
        linux_gcc_64; \
    \
    aqt install-tool \
        -O "${QT_PATH}" \
        linux desktop \
        tools_cmake; \
    \
    aqt install-tool \
        -O "${QT_PATH}" \
        linux desktop \
        tools_ninja; \
    \
    pip3 uninstall -y aqtinstall; \
    \
    apt-get clean; \
    rm -rf /var/lib/apt/lists/*


# --------------------------------------------------
# Install linuxdeploy
# --------------------------------------------------
RUN set -eux; \
    apt-get update; \
    apt-get install -y --no-install-recommends ${ADDITIONAL_PACKAGES}; \
    \
    mkdir -p /opt/linuxdeploy; \
    cd /opt/linuxdeploy; \
    \
    wget -q \
      https://github.com/linuxdeploy/linuxdeploy/releases/download/${LINUXDEPLOY_VERSION}/linuxdeploy-x86_64.AppImage \
      -O linuxdeploy.AppImage; \
    chmod +x linuxdeploy.AppImage; \
    ./linuxdeploy.AppImage --appimage-extract; \
    mv squashfs-root linuxdeploy; \
    ln -s /opt/linuxdeploy/linuxdeploy/AppRun /usr/local/bin/linuxdeploy; \
    \
    wget -q \
      https://github.com/linuxdeploy/linuxdeploy-plugin-qt/releases/download/${LINUXDEPLOY_PLUGIN_QT_VERSION}/linuxdeploy-plugin-qt-x86_64.AppImage \
      -O linuxdeploy-plugin-qt.AppImage; \
    chmod +x linuxdeploy-plugin-qt.AppImage; \
    ./linuxdeploy-plugin-qt.AppImage --appimage-extract; \
    mv squashfs-root linuxdeploy-plugin-qt; \
    ln -s /opt/linuxdeploy/linuxdeploy-plugin-qt/AppRun /usr/local/bin/linuxdeploy-plugin-qt; \
    \
    rm -f /opt/linuxdeploy/*.AppImage; \
    apt-get clean; \
    rm -rf /var/lib/apt/lists/*


# --------------------------------------------------
# Locale
# --------------------------------------------------
RUN locale-gen en_US.UTF-8 && \
    update-locale LANG=en_US.UTF-8


# --------------------------------------------------
# Build user
# --------------------------------------------------
RUN groupadd -r builder && \
    useradd --create-home \
            --gid builder \
            builder

USER builder

WORKDIR /home/builder

ENV HOME=/home/builder