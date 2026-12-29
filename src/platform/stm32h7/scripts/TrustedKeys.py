#!/usr/bin/env python3
#
# Writes boot/TrustedKeys.h: the SHA-256 of the test key's modulus and of the prod key's (keys/prod.pub.pem), the two a bootrom takes until its trust log moves.
#
#   TrustedKeys.py            rewrites the header from the keys
#   TrustedKeys.py --check    fails if the header and the keys disagree, as MakeImage.py does before it signs
import os
import sys

import Signing

HEADER = os.path.join(Signing.HERE, "..", "boot", "TrustedKeys.h")


def _array(digest):
    hexes = [f"0x{b:02X}" for b in digest]
    rows = [", ".join(hexes[i:i + 16]) for i in range(0, len(hexes), 16)]
    return "{ {\n" + ",\n".join("\t\t" + row for row in rows) + "\n\t} }"


def render():
    test = Signing.key_hash(Signing.public_key(Signing.TEST_KEY))
    prod = Signing.key_hash(Signing.public_key(Signing.PROD_KEY))
    return "\n".join([
        "#pragma once",
        "",
        "#include \"platform/stm32h7/boot/Trust.h\"",
        "",
        "namespace Boot::Trust",
        "{",
        "\t/**",
        "\t * keys/test.pem, committed, which every build signs with: written by TrustedKeys.py, never by hand.",
        "\t */",
        f"\tstatic constexpr key_hash_t TEST_KEY_HASH = {_array(test)};",
        "",
        "\t/**",
        "\t * keys/prod.pub.pem, the YubiKey's OpenPGP signing key: written by TrustedKeys.py, never by hand.",
        "\t */",
        f"\tstatic constexpr key_hash_t PROD_KEY_HASH = {_array(prod)};",
        "}",
        "",
    ])


def check():
    with open(HEADER) as f:
        if f.read() != render():
            sys.exit(f"{HEADER} disagrees with keys/; run src/platform/stm32h7/scripts/TrustedKeys.py")


def main():
    if sys.argv[1:] == ["--check"]:
        check()
        return
    with open(HEADER, "w") as f:
        f.write(render())
    print(f"wrote {os.path.normpath(HEADER)}")


if __name__ == "__main__":
    main()
