#!/bin/bash
# run.sh host|client [parametry hry]
T=$(cd "$(dirname "$0")" && pwd); w=$1; shift
export STEAM_COMPAT_DATA_PATH=$T/pfx-$w STEAM_COMPAT_CLIENT_INSTALL_PATH=$HOME/.local/share/Steam
export SteamAppId=3061920 SteamGameId=3061920 PROTON_LOG=1 PROTON_LOG_DIR=$T/pfx-$w
cd "$T/$w" && exec "/mnt/nvme0n1p1/SteamLibrary/steamapps/common/Proton 11.0/proton" run ./instinct.exe "$@"
