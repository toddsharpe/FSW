#!/usr/bin/env python3
#
# Makes the prod key once, RSA-4096 born in the YubiKey's OpenPGP signing slot (PIV takes that size only from firmware 5.7), and writes keys/prod.pub.pem and its attestation prod.attest.pem.
#
#   ProdKey.py generate       refuses if the slot holds a key already, which may be someone's GnuPG signing key
#   ProdKey.py attest         writes the attestation, which takes the user PIN and a touch
#   ProdKey.py show           the key's hash as boot/TrustedKeys.h holds it, its touch policy and its OpenPGP fingerprint
import getpass
import hashlib
import os
import struct
import sys
import time

from cryptography.hazmat.primitives.serialization import Encoding, PublicFormat
from ykman.device import list_all_devices
from yubikit.core.smartcard import SmartCardConnection
from yubikit.openpgp import KEY_REF, KEY_STATUS, PIN_POLICY, RSA_SIZE, UIF, OpenPgpSession

import Signing

ATTESTATION = os.path.join(Signing.KEYS, "prod.attest.pem")


def openpgp_fingerprint(numbers, created):
    # RFC 4880 12.2: SHA-1 over a version 4 public-key packet for RSA (algorithm 1), its numbers as MPIs
    def mpi(value):
        return struct.pack(">H", value.bit_length()) + value.to_bytes((value.bit_length() + 7) // 8, "big")

    body = struct.pack(">BIB", 4, created, 1) + mpi(numbers.n) + mpi(numbers.e)
    return hashlib.sha1(b"\x99" + struct.pack(">H", len(body)) + body).digest()


def write_fingerprint(session, numbers):
    # GnuPG writes both when it makes a key and yubikit does not, and OpenSC lists no key in a slot whose fingerprint is zeros
    created = int(time.time())
    fingerprint = openpgp_fingerprint(numbers, created)
    session.set_generation_time(KEY_REF.SIG, created)
    session.set_fingerprint(KEY_REF.SIG, fingerprint)
    print(f"OpenPGP fingerprint {fingerprint.hex().upper()}, created {created}")


def generate(session):
    status = session.get_key_information().get(KEY_REF.SIG, KEY_STATUS.NONE)
    if status != KEY_STATUS.NONE:
        sys.exit("ProdKey: the OpenPGP signing slot holds a key already; `ykman openpgp keys delete sig` clears it, if nothing else uses it")

    session.verify_admin(getpass.getpass("OpenPGP admin PIN: "))
    print("generating RSA-4096 on the YubiKey, which takes a minute or more")
    public = session.generate_rsa_key(KEY_REF.SIG, RSA_SIZE.RSA4096)
    session.set_signature_pin_policy(PIN_POLICY.ALWAYS)
    session.set_uif(KEY_REF.SIG, UIF.FIXED)
    write_fingerprint(session, public.public_numbers())
    with open(Signing.PROD_KEY, "wb") as f:
        f.write(public.public_bytes(Encoding.PEM, PublicFormat.SubjectPublicKeyInfo))
    print(f"wrote {os.path.normpath(Signing.PROD_KEY)}; now run TrustedKeys.py, and ProdKey.py attest")


def attest(session):
    n = session.get_public_key(KEY_REF.SIG).public_numbers().n
    if n != Signing.public_key(Signing.PROD_KEY):
        sys.exit("ProdKey: this is not the key in keys/prod.pub.pem")
    session.verify_pin(getpass.getpass("OpenPGP user PIN: "))
    print("touch the YubiKey to attest the key")
    certificate = session.attest_key(KEY_REF.SIG)
    if certificate.public_key().public_numbers().n != n:
        sys.exit("ProdKey: the attestation is for another key")
    with open(ATTESTATION, "wb") as f:
        f.write(certificate.public_bytes(Encoding.PEM))
    print(f"wrote {os.path.normpath(ATTESTATION)}")


def show(session):
    n = session.get_public_key(KEY_REF.SIG).public_numbers().n
    print(f"prod key {Signing.key_hash(n).hex()}, {n.bit_length()} bits, touch {session.get_uif(KEY_REF.SIG).name}")
    if os.path.exists(Signing.PROD_KEY) and Signing.public_key(Signing.PROD_KEY) != n:
        print("ProdKey: this is not the key in keys/prod.pub.pem")
    fingerprint = session.get_fingerprints().get(KEY_REF.SIG, bytes(20))
    print(f"OpenPGP fingerprint {fingerprint.hex().upper() if any(fingerprint) else 'unset, so OpenSC lists no key'}")


def main():
    commands = {"generate": generate, "attest": attest, "show": show}
    if len(sys.argv) != 2 or sys.argv[1] not in commands:
        sys.exit("usage: ProdKey.py generate | attest | show")
    devices = list_all_devices()
    if len(devices) != 1:
        sys.exit(f"ProdKey: wants one YubiKey plugged in, found {len(devices)}")
    device, _ = devices[0]
    with device.open_connection(SmartCardConnection) as connection:
        session = OpenPgpSession(connection)
        commands[sys.argv[1]](session)


if __name__ == "__main__":
    main()
