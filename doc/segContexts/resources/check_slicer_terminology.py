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


def _dump_json(value):
    return json.dumps(value, sort_keys=True, separators=(",", ":"))


def canonical_json(value):
    if isinstance(value, dict):
        return {key: canonical_json(item) for key, item in value.items()}
    if isinstance(value, list):
        entries = [canonical_json(item) for item in value]
        if all(isinstance(item, dict) and "CodeValue" in item and "CodingSchemeDesignator" in item for item in entries):
            entries.sort(key=_dump_json)
        return entries
    return value


def fingerprint(content):
    normalized = _dump_json(canonical_json(json.loads(content)))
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


def check_equivalence(slicer_resources, context_dir):
    errors = []
    for name in CONTEXTS:
        source = slicer_resources / name
        if not source.is_file():
            errors.append(f"{name} is missing from the Slicer terminology directory")
        elif fingerprint(source.read_bytes()) != fingerprint((context_dir / name).read_bytes()):
            errors.append(f"{name} differs between Slicer and dcmqi")
    return errors



def validate_slicer(slicer_resources):
    # The ordinary CTest lock check requires only the Python standard library.
    from jsonschema import Draft4Validator
    from referencing import Registry, Resource

    schema_dir = CONTEXT_DIR.parent / "schemas"
    schemas = {path.stem: json.loads(path.read_bytes()) for path in schema_dir.glob("*.json")}
    registry = Registry().with_resources(
        (schema["id"].rstrip("#"), Resource.from_contents(schema)) for schema in schemas.values()
    )
    errors = []
    for path in sorted(slicer_resources.glob("*.json")):
        context = json.loads(path.read_bytes())
        if "AnatomicCodes" in context:
            schema = schemas["anatomic-context-schema"]
        elif "SegmentationCodes" in context:
            schema = schemas["segment-context-schema"]
        else:
            errors.append(f"{path.name}: unrecognized terminology context")
            continue
        validator = Draft4Validator(schema, registry=registry)
        errors.extend(f"{path.name} {error.json_path}: {error.message}" for error in validator.iter_errors(context))
    return errors


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    source = parser.add_mutually_exclusive_group()
    source.add_argument("--refresh-from", type=Path, metavar="SLICER_RESOURCES")
    source.add_argument("--check-slicer", type=Path, metavar="SLICER_RESOURCES")
    args = parser.parse_args()
    if args.check_slicer:
        errors = validate_slicer(args.check_slicer) + check_equivalence(args.check_slicer, CONTEXT_DIR)
    elif args.refresh_from:
        errors = check_equivalence(args.refresh_from, CONTEXT_DIR)
        if not errors:
            write_lock(args.refresh_from)
    else:
        errors = check_lock(CONTEXT_DIR)
    if errors:
        parser.exit(1, "\n".join(errors) + "\n")
    print("All three terminology contexts match Slicer.")


if __name__ == "__main__":
    main()
