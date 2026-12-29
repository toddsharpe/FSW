#!/usr/bin/env python3
#
# Re-signs a built image under the YubiKey's prod key or a key file, its body untouched and its .md5 rewritten; --next names a board's next key, --next-self makes it take only the signer.
#
#   SignImage.py <img> --yubikey [--next <key.pem> | --next-self]
#   SignImage.py <img> --key <private.pem> [--next <key.pem> | --next-self]
import argparse
import getpass
import sys

import Signing


def next_key(args, n):
    if args.next_self:
        return Signing.key_hash(n)
    if args.next:
        return Signing.key_hash(Signing.public_key(args.next))
    return Signing.NO_KEY


def with_key(args, body):
    n, d = Signing.private_key(args.key)
    fields = Signing.signed_fields(body, n, next_key(args, n))
    return n, fields, Signing.sign(n, d, fields)


def with_yubikey(args, body):
    from cryptography.hazmat.primitives import hashes
    from ykman.device import list_all_devices
    from yubikit.core.smartcard import SmartCardConnection
    from yubikit.openpgp import KEY_REF, OpenPgpSession

    devices = list_all_devices()
    if len(devices) != 1:
        sys.exit(f"SignImage: wants one YubiKey plugged in, found {len(devices)}")
    device, _ = devices[0]
    with device.open_connection(SmartCardConnection) as connection:
        session = OpenPgpSession(connection)
        n = session.get_public_key(KEY_REF.SIG).public_numbers().n
        if n != Signing.public_key(Signing.PROD_KEY):
            sys.exit("SignImage: the YubiKey's signing key is not keys/prod.pub.pem")
        fields = Signing.signed_fields(body, n, next_key(args, n))
        session.verify_pin(getpass.getpass("OpenPGP user PIN: "))
        print("touch the YubiKey")
        return n, fields, session.sign(fields, hashes.SHA256())


def main():
    parser = argparse.ArgumentParser(description="Re-sign a built image under the prod key or another.")
    parser.add_argument("image")
    signer = parser.add_mutually_exclusive_group(required=True)
    signer.add_argument("--yubikey", action="store_true", help="the prod key, on the YubiKey")
    signer.add_argument("--key", help="a private key file, such as keys/test.pem")
    name = parser.add_mutually_exclusive_group()
    name.add_argument("--next", help="the key, public or private file, a board takes from then on")
    name.add_argument("--next-self", action="store_true", help="the signer itself: a board takes only it from then on")
    args = parser.parse_args()

    body = Signing.read(args.image)[0]
    n, fields, signature = with_yubikey(args, body) if args.yubikey else with_key(args, body)
    if not Signing.verify(n, fields, signature):
        sys.exit("SignImage: the signature does not verify; the image is left as it was")

    Signing.write(args.image, body, fields + signature)
    named = next_key(args, n)
    print(f"{args.image}: signed by {Signing.key_hash(n).hex()[:16]}, next key {named.hex()[:16] if named != Signing.NO_KEY else 'none'}")


if __name__ == "__main__":
    main()
