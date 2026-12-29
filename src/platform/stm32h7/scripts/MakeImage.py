#!/usr/bin/env python3
#
# Wraps the M7's program, and the M4's when there is one, in the header boot/Image.h describes, signed with the test key and naming no next key, with <out.img>.md5 beside it for the bootloader's download check.
#
#   MakeImage.py --room <bytes> <out.img> <m7.bin> [m4.bin]
import argparse
import hashlib
import sys

import Signing
import TrustedKeys


def main():
    parser = argparse.ArgumentParser(description="Make a signed image of a board's programs.")
    parser.add_argument("--room", type=lambda text: int(text, 0), required=True, help="the flash the image has, header and all")
    parser.add_argument("out")
    parser.add_argument("programs", nargs="+", metavar="program.bin")
    args = parser.parse_args()
    if len(args.programs) > 2:
        parser.error("an image holds a program for each core, and no more")

    TrustedKeys.check()
    n, d = Signing.private_key(Signing.TEST_KEY)
    programs = [open(path, "rb").read() for path in args.programs]
    body = Signing.body_of(programs[0], programs[1] if len(programs) > 1 else b"")
    if Signing.HEADER_SIZE + len(body) > args.room:
        sys.exit(f"{args.out}: {Signing.HEADER_SIZE + len(body)} bytes, and its flash holds {args.room}")
    fields = Signing.signed_fields(body, n, Signing.NO_KEY)
    Signing.write(args.out, body, fields + Signing.sign(n, d, fields))
    print(f"{args.out}: {len(body)} bytes, sha256 {hashlib.sha256(body).hexdigest()[:16]}, signed by test {Signing.key_hash(n).hex()[:16]}")


if __name__ == "__main__":
    main()
