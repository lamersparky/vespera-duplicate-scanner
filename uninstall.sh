#!/usr/bin/env bash
set -Eeuo pipefail

APP="vespera-duplicate-scanner"
INSTALL_BIN="${HOME}/.local/bin"
INSTALL_DATA="${HOME}/.local/share/${APP}"
INSTALL_DOC="${HOME}/.local/share/doc/${APP}"

printf 'This removes the installed Vespera Duplicate Scanner executable, source, build files, and documentation.\n'
printf 'It will NOT delete duplicates_found.txt reports, scanned files, or any other user data.\n'
printf 'Continue? [y/N] '
read -r answer || answer="n"
case "${answer}" in
    y|Y|yes|YES) ;;
    *) printf 'Uninstall cancelled.\n'; exit 0 ;;
esac

rm -f -- "${INSTALL_BIN}/${APP}"
rm -rf -- "${INSTALL_DATA}" "${INSTALL_DOC}"

printf '\033[1;36mUninstalled %s.\033[0m\n' "${APP}"
printf 'No scan reports or scanned files were touched.\n'
