# Syncing with OrcaSlicer Upstream

This document explains how to pull in new features and updates from OrcaSlicer.

## Setup (Already Done)

```bash
git remote add upstream https://github.com/SoftFever/OrcaSlicer.git
```

## Syncing Process

### Option 1: Manual Sync (Recommended for Major Updates)

```bash
# 1. Fetch latest changes from OrcaSlicer
git fetch upstream

# 2. Check what's new in upstream
git log HEAD..upstream/main --oneline

# 3. Copy updated libslic3r files
cp -r ~/Projects/OrcaSlicer/src/libslic3r/* src/libslic3r/

# 4. Review changes
git status
git diff

# 5. Commit the sync
git add src/libslic3r
git commit -m "Sync with OrcaSlicer upstream $(git -C ~/Projects/OrcaSlicer rev-parse --short HEAD)"
```

### Option 2: Automated Sync Script

Use the `sync-upstream.sh` script for quick updates:

```bash
./sync-upstream.sh
```

## What Gets Synced

- **src/libslic3r/** - Complete slicing engine
  - All algorithms (Arachne, tree supports, lightning infill)
  - All infill patterns
  - All file format handlers (STL, 3MF, AMF, OBJ, STEP)
  - G-code generation and post-processing
  - SLA support

- **cmake/modules/** - CMake find modules for dependencies

## What Stays Independent

- **src/main.cpp** - Our CLI wrapper
- **CMakeLists.txt** - Our build configuration
- **profiles/** - Our slicing profiles
- **README.md, LICENSE** - Our documentation

## Checking for Upstream Updates

```bash
# Check if OrcaSlicer has new commits
cd ~/Projects/OrcaSlicer
git pull
git log --oneline -10

# If there are relevant libslic3r changes, run sync
```

## Sync Frequency Recommendations

- **Major releases**: Within 1-2 weeks of OrcaSlicer release
- **Bug fixes**: As needed when critical issues are fixed
- **New features**: Monthly review of upstream changes
- **Security patches**: Immediately

## Testing After Sync

After syncing, always:

1. **Build**: `cd build && cmake .. && make`
2. **Test**: Run test suite and manual slice tests
3. **Validate**: Ensure G-code output is correct
4. **Document**: Note any new features or breaking changes

## Tracking Sync History

Each sync commit should include:
- OrcaSlicer commit hash
- Brief description of changes
- Any compatibility notes

Example:
```
Sync with OrcaSlicer upstream abc1234

- Added new infill pattern: adaptive cubic
- Improved tree support generation
- Fixed G-code arc handling

Tested: ✓ Build successful
        ✓ Test suite passing
        ✓ Sample prints validated
```

## Handling Conflicts

If changes conflict with our modifications:

1. **Identify the conflict**: Review diff carefully
2. **Preserve our interface**: Keep CLI compatibility
3. **Merge manually**: Cherry-pick compatible changes
4. **Test thoroughly**: Validate all affected features

## Upstream Contribution

If we make improvements that benefit OrcaSlicer:

1. Create pull request to OrcaSlicer
2. Share improvements with the community
3. Follow AGPL v3 requirements

---

**Last synced**: Not yet (initial extraction)
**OrcaSlicer version**: To be determined on first sync
**Next scheduled sync**: TBD
