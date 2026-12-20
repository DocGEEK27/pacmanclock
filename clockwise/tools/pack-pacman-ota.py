#!/usr/bin/env python3
"""Build a Clockwise ESP32 OTA package with a trusted P-256 release key.

The signing key stays external to this repository. OpenSSL signs the fixed
target ID, monotonic release number, firmware length and SHA-256 digest.
"""
import argparse
import hashlib
import re
from pathlib import Path
import struct
import subprocess

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("firmware", type=Path)
parser.add_argument("output", type=Path)
parser.add_argument("--version", type=int, required=True)
parser.add_argument("--key", type=Path, required=True)
args = parser.parse_args()
binary = args.firmware.read_bytes()
if not 0 < args.version <= 0xFFFFFFFF or not binary or len(binary) > 0x140000:
    parser.error("release number or image size out of range")
if binary[0] != 0xE9:
    parser.error("not an Espressif app image")
markers=set(re.findall(rb"PCW1-RELEASE=([0-9]{1,10})\x00",binary))
if markers != {str(args.version).encode("ascii")}:
    parser.error("release marker absent, ambiguous or different from --version")
manifest = struct.pack("<4sII32s", b"PCW1", args.version, len(binary), hashlib.sha256(binary).digest())
signature = subprocess.check_output(["openssl", "dgst", "-sha256", "-sign", str(args.key)], input=manifest)
if not 1 <= len(signature) <= 80:
    parser.error("the signing key must be an ECDSA P-256 release key")
with args.output.open("xb") as f:
    f.write(manifest + struct.pack("<H", len(signature)) + signature + binary)
