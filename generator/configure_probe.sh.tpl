#!/bin/sh
# Configure only extracts build metadata; it must not inspect the host compiler.
case " $* " in
    *" -dM "*) printf '#define __GNUC__ 12\n#define __GNUC_MINOR__ 2\n' ;;
    *" -Wa,--help "*) printf '%s\n' '--noexecstack' ;;
    *" --version "*|*" -v "*) printf '%s\n' 'gcc version 12.2.0 (pinned metadata probe)' ;;
    *) printf 'Unexpected Configure compiler probe: %s\n' "$*" >&2; exit 1 ;;
esac
