"""Check that the dcmqi contexts match a pinned copy of Slicer's terminology."""

import argparse
import hashlib
import json
from pathlib import Path

CONTEXTS = (
    "AnatomicRegionAndModifier-DICOM-Master.json",
    "SegmentationCategoryTypeModifier-DICOM-Master.json",
    "SegmentationCategoryTypeModifier-SlicerGeneralAnatomy.json",
)
CONTEXT_DIR = Path(__file__).resolve().parent.parent
LOCK = Path(__file__).with_name("slicer_terminology_lock.json")


def canonical_json(value):
    if isinstance(value, dict):
        return {key: canonical_json(item) for key, item in value.items()}
    if isinstance(value, list):
        entries = [canonical_json(item) for item in value]
        if all(isinstance(item, dict) and "CodeValue" in item and "CodingSchemeDesignator" in item for item in entries):
            entries.sort(key=lambda item: (item["CodingSchemeDesignator"], item["CodeValue"]))
        return entries
    return value


def fingerprint(content):
    normalized = json.dumps(canonical_json(json.loads(content)), sort_keys=True, separators=(",", ":"))
    return hashlib.sha256(normalized.encode("utf-8")).hexdigest()


def write_lock(slicer_resources):
    entries = {}
    for name in CONTEXTS:
        content = (slicer_resources / name).read_bytes()
        blob = hashlib.sha1(f"blob {len(content)}\0".encode("ascii") + content).hexdigest()
        entries[name] = {"slicer_git_blob": blob, "canonical_sha256": fingerprint(content)}
    LOCK.write_text(json.dumps(entries, indent=2) + "\n", encoding="utf-8")


def check_lock(context_dir):
    entries = json.loads(LOCK.read_text(encoding="utf-8"))
    mismatch = []
    for name in CONTEXTS:
        if fingerprint((context_dir / name).read_bytes()) != entries[name]["canonical_sha256"]:
            mismatch.append(f"{name} differs from Slicer blob {entries[name]['slicer_git_blob']}")
    return mismatch


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--refresh-from", type=Path, metavar="SLICER_RESOURCES")
    args = parser.parse_args()
    if args.refresh_from:
        write_lock(args.refresh_from)
    mismatch = check_lock(CONTEXT_DIR)
    if mismatch:
        parser.exit(1, "\n".join(mismatch) + "\n")
    print("All three terminology contexts match their pinned Slicer files.")


if __name__ == "__main__":
    main()
