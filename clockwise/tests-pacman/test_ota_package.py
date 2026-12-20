"""Host smoke test for the format and the established OpenSSL signing tool."""
import hashlib
from pathlib import Path
import struct
import subprocess as sp
import sys
import tempfile

def run(*a, **kwargs):
    return sp.run(a, capture_output=True, check=True, **kwargs)

with tempfile.TemporaryDirectory() as t:
    root = Path(t)
    key, public = root / "test.pem", root / "test.pub"
    run("openssl", "ecparam", "-name", "prime256v1", "-genkey", "-noout", "-out", str(key))
    public.write_bytes(run("openssl", "pkey", "-in", str(key), "-pubout").stdout)
    binary = bytes([0xE9]) + bytes(range(256)) * 20 + b"PCW1-RELEASE=10\x00"
    (root / "firmware.bin").write_bytes(binary)
    package = root / "update.cwota"
    run(sys.executable, "tools/pack-pacman-ota.py", str(root / "firmware.bin"), str(package),
        "--version", "10", "--key", str(key))
    wrong=sp.run([sys.executable,"tools/pack-pacman-ota.py",str(root/"firmware.bin"),
                  str(root/"wrong.cwota"),"--version","11","--key",str(key)],capture_output=True)
    assert wrong.returncode and not (root/"wrong.cwota").exists()
    raw = package.read_bytes()
    marker, number, length, digest = struct.unpack_from("<4sII32s", raw)
    sigsize, = struct.unpack_from("<H", raw, 44)
    assert marker == b"PCW1" and number == 10 and length == len(binary)
    assert 1 <= sigsize <= 80 and len(raw) == 46 + sigsize + length
    assert raw[46 + sigsize:] == binary and digest == hashlib.sha256(binary).digest()
    signature = root / "manifest.sig"
    signature.write_bytes(raw[46:46 + sigsize])
    verify = ["openssl", "dgst", "-sha256", "-verify", str(public), "-signature", str(signature)]
    assert run(*verify, input=raw[:44]).returncode == 0
    tampered = bytearray(raw[:44])
    tampered[4] ^= 1
    assert sp.run(verify, input=tampered, capture_output=True).returncode != 0
    assert hashlib.sha256(binary[:-1] + bytes([binary[-1] ^ 1])).digest() != digest
    print("Paquet OTA : signature valide ; modification de version et image altérée détectées.")
