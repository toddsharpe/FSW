#!/usr/bin/env python3
#
# The signature both ends of the boot chain agree on: RSASSA-PKCS1-v1_5 (RFC 8017 8.2), SHA-256 and RSA-4096, all approved by FIPS 186-5 and 180-4; standard library only.
import base64
import hashlib
import os
import struct

HERE = os.path.dirname(os.path.abspath(__file__))
KEYS = os.path.join(HERE, "..", "..", "..", "..", "keys")
TEST_KEY = os.path.join(KEYS, "test.pem")
PROD_KEY = os.path.join(KEYS, "prod.pub.pem")

# "FSWB", as boot/Image.h has it.
MAGIC = 0x42575346
HEADER_SIZE = 2048
KEY_SIZE = 512
EXPONENT = 65537
NO_KEY = bytes(32)

# What a body starts with: the lengths of the M7's program and of the M4's, which follow it, each padded to this many bytes.
PROGRAMS = "<II24x"
PROGRAM_ALIGN = 32

# magic, length, the body's SHA-256, the signer's modulus, the hash of the key it hands trust to; the signature over these follows them.
SIGNED = "<II32s512s32s"
SIGNED_SIZE = struct.calcsize(SIGNED)
FIELDS_SIZE = SIGNED_SIZE + KEY_SIZE

# RFC 8017 9.2 note 1: what leads a SHA-256 digest in the encoded message.
SHA256_DIGEST_INFO = bytes.fromhex("3031300d060960864801650304020105000420")
RSA_ENCRYPTION = bytes.fromhex("06092a864886f70d010101")


def _element(data, at):
    # One DER element at `at`: its tag, its contents, and where the next one starts.
    tag, length = data[at], data[at + 1]
    at += 2
    if length & 0x80:
        count = length & 0x7F
        length = int.from_bytes(data[at:at + count], "big")
        at += count
    return tag, data[at:at + length], at + length


def _integers(sequence):
    values = []
    at = 0
    while at < len(sequence):
        tag, body, at = _element(sequence, at)
        if tag == 0x02:
            values.append(int.from_bytes(body, "big"))
    return values


def _pem(path, label):
    with open(path) as f:
        text = f.read()
    begin, end = f"-----BEGIN {label}-----", f"-----END {label}-----"
    if begin not in text or end not in text:
        raise ValueError(f"{path}: no {label}")
    return base64.b64decode("".join(text.split(begin)[1].split(end)[0].split()))


def _checked(path, n, e):
    if n.bit_length() != KEY_SIZE * 8 or e != EXPONENT:
        raise ValueError(f"{path}: wants a {KEY_SIZE * 8}-bit modulus and exponent {EXPONENT}, has {n.bit_length()} bits and {e}")
    return n


def private_key(path):
    # PKCS#1, as `openssl genrsa -traditional` writes it: the version, then n, e and d ahead of the CRT parts.
    _, body, _ = _element(_pem(path, "RSA PRIVATE KEY"), 0)
    _, n, e, d = _integers(body)[:4]
    return _checked(path, n, e), d


def public_key(path):
    # A private key's own modulus, or a SubjectPublicKeyInfo as the YubiKey and `openssl rsa -pubout` write it: the algorithm, then a bit string holding n and e.
    with open(path) as f:
        if "RSA PRIVATE KEY" in f.read():
            return private_key(path)[0]
    _, info, _ = _element(_pem(path, "PUBLIC KEY"), 0)
    _, algorithm, at = _element(info, 0)
    tag, bits, _ = _element(info, at)
    if tag != 0x03 or not algorithm.startswith(RSA_ENCRYPTION):
        raise ValueError(f"{path}: not an RSA public key")
    _, key, _ = _element(bits[1:], 0)
    n, e = _integers(key)
    return _checked(path, n, e)


def modulus(n):
    return n.to_bytes(KEY_SIZE, "big")


def key_hash(n):
    return hashlib.sha256(modulus(n)).digest()


def encoded(message):
    # EMSA-PKCS1-v1_5 (RFC 8017 9.2): 00 01, FF to fill, 00, then the DigestInfo and the digest, the modulus long.
    t = SHA256_DIGEST_INFO + hashlib.sha256(message).digest()
    return b"\x00\x01" + b"\xff" * (KEY_SIZE - len(t) - 3) + b"\x00" + t


def sign(n, d, message):
    return pow(int.from_bytes(encoded(message), "big"), d, n).to_bytes(KEY_SIZE, "big")


def verify(n, message, signature):
    return len(signature) == KEY_SIZE and pow(int.from_bytes(signature, "big"), EXPONENT, n).to_bytes(KEY_SIZE, "big") == encoded(message)


def signed_fields(body, n, next_key):
    return struct.pack(SIGNED, MAGIC, len(body), hashlib.sha256(body).digest(), modulus(n), next_key)


def body_of(m7, m4):
    programs = [program + bytes(-len(program) % PROGRAM_ALIGN) for program in (m7, m4)]
    return struct.pack(PROGRAMS, *map(len, programs)) + b"".join(programs)


def read(path):
    # A built image: its body, and the fields of its header, the signature last.
    with open(path, "rb") as f:
        data = f.read()
    magic, length, digest, signer, next_key = struct.unpack_from(SIGNED, data)
    if magic != MAGIC or len(data) != HEADER_SIZE + length:
        raise ValueError(f"{path}: not a signed image")
    body = data[HEADER_SIZE:]
    if hashlib.sha256(body).digest() != digest:
        raise ValueError(f"{path}: body does not match its header")
    return body, int.from_bytes(signer, "big"), next_key, data[SIGNED_SIZE:FIELDS_SIZE]


def write(out, body, header):
    # The image, its header padded to HEADER_SIZE with the erased value, and <out>.md5 beside it: the whole file's md5 and length, for the bootloader's download check.
    assert len(header) == FIELDS_SIZE
    image = header + b"\xff" * (HEADER_SIZE - len(header)) + body
    with open(out, "wb") as f:
        f.write(image)
    with open(out + ".md5", "w") as f:
        f.write(f"{hashlib.md5(image).hexdigest().upper()} 0x{len(image):08X}\n")
