#!/usr/bin/env python3
"""Sign a firmware image and create the files that clocks need to update over the network.

Writes to --out:
    ESPHamClock-<version>.ino.bin   signed image
    version.txt                     newest version, then its changes (final releases only)
    version-rc.txt                  same, read by release candidates (all releases)
    notes.md                        change log section, for the GitHub release
"""

import argparse
import re
import subprocess
import sys
import tempfile
import textwrap
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
MAX_IMAGE = 1044464     # program space with eesz=4M2M
WRAP = 60               # characters that fit across the clock's screen


def firmware_version():
    text = (ROOT / "ESPHamClock/version.h").read_text()
    version = re.search(r'HC_VERSION\s+"([^"]+)"', text).group(1)
    if not re.fullmatch(r"\d{1,4}\.\d{1,4}(\.\d{1,4})?(rc\d{1,4})?", version):
        sys.exit(f"version.h: the clock can not parse version {version!r}")
    return version


def changelog_section(version):
    """Return the change log text for version. Candidates use the section of the final release."""
    base = version.split("rc")[0]
    text = (ROOT / "CHANGELOG.md").read_text()
    match = re.search(rf"^## v{re.escape(base)}\s*\n(.*?)(?=^## |\Z)", text, re.M | re.S)
    if not match or not match.group(1).strip():
        sys.exit(f"CHANGELOG.md has no section for v{base}")
    return match.group(1).strip() + "\n"


def screen_lines(section):
    """Convert the bullets of a change log section to plain ASCII lines for the clock."""
    lines = []
    for bullet in re.findall(r"^\* (.+)$", section, re.M):
        bullet = re.sub(r"\[([^]]*)\]\([^)]*\)", r"\1", bullet).replace("`", "").replace("*", "")
        bullet = bullet.encode("ascii", "ignore").decode()
        lines += textwrap.wrap(bullet, WRAP, initial_indent="- ", subsequent_indent="  ")
    return lines


def sign(image, key):
    """Return image in the format checked by the ESP8266 core: image, signature, signature length."""
    signature = subprocess.run(["openssl", "dgst", "-sha256", "-sign", key],
                               input=image, stdout=subprocess.PIPE, check=True).stdout
    return image + signature + len(signature).to_bytes(4, "little"), signature


def check_signature(image, signature):
    """Exit unless signature matches the public key built into the firmware."""
    header = (ROOT / "ESPHamClock/ota_pubkey.h").read_text()
    pem = re.search(r"-----BEGIN PUBLIC KEY-----.*?-----END PUBLIC KEY-----\n", header, re.S).group(0)
    with tempfile.TemporaryDirectory() as tmp:
        pub, sig = Path(tmp, "pub"), Path(tmp, "sig")
        pub.write_text(pem)
        sig.write_bytes(signature)
        result = subprocess.run(["openssl", "dgst", "-sha256", "-verify", pub, "-signature", sig],
                                input=image, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    if result.returncode:
        sys.exit("the signing key does not match ESPHamClock/ota_pubkey.h, clocks would reject this image")


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--bin", required=True, type=Path, help="unsigned ESPHamClock.ino.bin")
    parser.add_argument("--key", required=True, type=Path, help="private signing key, PEM")
    parser.add_argument("--out", required=True, type=Path, help="output directory")
    parser.add_argument("--tag", help="fail unless this git tag matches version.h")
    args = parser.parse_args()

    version = firmware_version()
    if args.tag and args.tag != f"v{version}":
        sys.exit(f"tag {args.tag} does not match version.h, which is {version}")
    section = changelog_section(version)

    image = args.bin.read_bytes()
    if image[:1] != b"\xe9":
        sys.exit(f"{args.bin} is not an ESP8266 image")
    if version.encode() + b"\0" not in image:
        sys.exit(f"{args.bin} was not built as version {version}")
    signed, signature = sign(image, args.key)
    check_signature(image, signature)
    if len(signed) > MAX_IMAGE:
        sys.exit(f"signed image is {len(signed)} bytes, the most that fits is {MAX_IMAGE}")

    args.out.mkdir(parents=True, exist_ok=True)
    (args.out / f"ESPHamClock-{version}.ino.bin").write_bytes(signed)
    page = "\n".join([version] + screen_lines(section)) + "\n"
    (args.out / "version-rc.txt").write_text(page)
    if "rc" not in version:
        (args.out / "version.txt").write_text(page)
    (args.out / "notes.md").write_text(section)
    print(f"{version}: signed {len(signed)} bytes")


if __name__ == "__main__":
    main()
