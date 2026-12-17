#!/usr/bin/env bash
set -Eeuo pipefail

APP="vespera-duplicate-scanner"
VERSION="1.0.0"
INSTALL_BIN="${HOME}/.local/bin"
INSTALL_DATA="${HOME}/.local/share/${APP}"
INSTALL_DOC="${HOME}/.local/share/doc/${APP}"

info() { printf '\033[1;36m%s\033[0m\n' "$*"; }
warn() { printf '\033[1;33mWARNING:\033[0m %s\n' "$*" >&2; }
fail() { printf '\033[1;31mERROR:\033[0m %s\n' "$*" >&2; exit 1; }

SOURCE_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd -P)"
[[ -f "${SOURCE_DIR}/CMakeLists.txt" && -d "${SOURCE_DIR}/src" ]] ||
    fail "Run this script from the extracted ${APP} project directory."

need_packages=()
command -v cmake >/dev/null 2>&1 || need_packages+=(cmake)
command -v c++ >/dev/null 2>&1 || need_packages+=(build-essential)
[[ -f /usr/include/openssl/evp.h ]] || need_packages+=(libssl-dev)
if ((${#need_packages[@]})); then
    if command -v apt-get >/dev/null 2>&1; then
        printf 'Missing build dependencies: %s\n' "${need_packages[*]}"
        printf 'Install them now using apt? [Y/n] '
        read -r answer || answer="n"
        case "${answer}" in
            ""|y|Y|yes|YES)
                command -v sudo >/dev/null 2>&1 || fail "sudo is required to install system build dependencies."
                sudo apt-get update
                sudo apt-get install -y "${need_packages[@]}" libssl-dev
                ;;
            *) fail "Install the missing dependencies and rerun ./install.sh." ;;
        esac
    else
        fail "Missing dependencies: ${need_packages[*]}. Install a C++17 compiler, CMake, and OpenSSL development headers."
    fi
fi

command -v less >/dev/null 2>&1 || warn "'less' is not installed. The scanner will fall back to terminal output until you install less."

info "Installing ${APP} ${VERSION} into ${INSTALL_BIN}"
mkdir -p "${INSTALL_BIN}" "${INSTALL_DATA}" "${INSTALL_DOC}"

# Keep all application source/build files under ~/.local/share; only the executable
# itself is installed in ~/.local/bin.
cp -a "${SOURCE_DIR}/CMakeLists.txt" "${SOURCE_DIR}/src" "${INSTALL_DATA}/"
if [[ -d "${SOURCE_DIR}/tests" ]]; then
    rm -rf "${INSTALL_DATA}/tests"
    cp -a "${SOURCE_DIR}/tests" "${INSTALL_DATA}/tests"
fi

for doc in README.md REPORT_READER_CONTRACT.md LICENSE; do
    if [[ -f "${SOURCE_DIR}/${doc}" ]]; then
        install -m 0644 "${SOURCE_DIR}/${doc}" "${INSTALL_DOC}/${doc}"
    fi
done

info "Compiling optimized executable..."
cmake -S "${INSTALL_DATA}" -B "${INSTALL_DATA}/build" -DCMAKE_BUILD_TYPE=Release
cmake --build "${INSTALL_DATA}/build" --parallel

info "Running tests..."
ctest --test-dir "${INSTALL_DATA}/build" --output-on-failure

[[ -x "${INSTALL_DATA}/build/${APP}" ]] || fail "Build did not produce ${APP}."
install -m 0755 "${INSTALL_DATA}/build/${APP}" "${INSTALL_BIN}/${APP}"

printf '\n'
info "Installation complete."
printf 'Executable: %s\n' "${INSTALL_BIN}/${APP}"
printf 'Source/build: %s\n' "${INSTALL_DATA}"
printf 'Documentation: %s\n' "${INSTALL_DOC}"
printf '\n'

case ":${PATH}:" in
    *":${INSTALL_BIN}:"*)
        printf 'Your current PATH already includes ~/.local/bin.\n'
        ;;
    *)
        warn "~/.local/bin is not in your current PATH."
        printf 'For ZSH, add this line to ~/.zshrc:\n\n'
        printf '  export PATH="$HOME/.local/bin:$PATH"\n\n'
        printf 'Then reload ZSH with: source ~/.zshrc\n'
        ;;
esac

printf 'Launch with:\n  %s\n' "${APP}"
printf 'Or use the full path:\n  %s\n\n' "${INSTALL_BIN}/${APP}"
