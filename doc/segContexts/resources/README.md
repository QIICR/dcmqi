# Slicer terminology snapshots

The terminology equivalence test compares the three dcmqi contexts against
fingerprints of the matching [Slicer Terminologies resources][slicer]. The
lock file records the exact Git blob for each reference. JSON object keys
and the order of coded entries can differ. Code meanings, modifiers,
hierarchy, and the order of values such as RGB components must match.

When synchronizing terminology, first inspect the changes in a Slicer
checkout at the intended commit and update the corresponding dcmqi files.
Then regenerate the lock from that checkout and run the terminology and
schema tests together:

```sh
python3 doc/segContexts/resources/check_slicer_terminology.py --refresh-from \
    /path/to/Slicer/Modules/Loadable/Terminologies/Resources
ctest --test-dir /path/to/dcmqi-build -R 'slicer_terminology_equivalence|ajv_.*(segcontext|anatomiccontext)'
```

Install AJV before configuring the build to enable its schema tests. The
equivalence test runs offline, and the schema tests validate the equivalent
local terminology files.

[slicer]: https://github.com/Slicer/Slicer/tree/main/Modules/Loadable/Terminologies/Resources

A separate GitHub Actions check compares with Slicer's current terminology and
validates each upstream context against the local schemas. It runs weekly, on
relevant pull requests, and on manual dispatch. To reproduce that check against
a local Slicer checkout, install `jsonschema` and run:

```sh
python3 doc/segContexts/resources/check_slicer_terminology.py --check-slicer \
    /path/to/Slicer/Modules/Loadable/Terminologies/Resources
```

For a superbuild, run the CTest command in the inner `dcmqi-build` directory.
