#!/usr/bin/env bash
# WSL2 (Ubuntu) en Windows: instala Theos y dependencias. Correr como USUARIO normal (no root).
set -euo pipefail

sudo apt-get update
sudo apt-get install -y bash curl sudo git make unzip zip python3

# Instalador oficial de Theos (toolchain Linux + ldid + SDKs) -> ~/theos
bash -c "$(curl -fsSL https://raw.githubusercontent.com/theos/theos/master/bin/install-theos)"

grep -q 'export THEOS=' ~/.bashrc 2>/dev/null || echo 'export THEOS=$HOME/theos' >> ~/.bashrc
echo "Listo. Abrí una terminal nueva y corré:  cd bsdodge && make"
