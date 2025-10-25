#!/bin/bash
# Sync factory-slicer with OrcaSlicer upstream

set -e

ORCA_PATH="${ORCA_PATH:-$HOME/Projects/OrcaSlicer}"
FACTORY_PATH="$(cd "$(dirname "$0")" && pwd)"

echo "🔄 Syncing factory-slicer with OrcaSlicer upstream..."
echo ""

# Check if OrcaSlicer exists
if [ ! -d "$ORCA_PATH" ]; then
    echo "❌ OrcaSlicer not found at: $ORCA_PATH"
    echo "   Set ORCA_PATH environment variable or clone OrcaSlicer"
    exit 1
fi

# Update OrcaSlicer
echo "📥 Fetching latest OrcaSlicer..."
cd "$ORCA_PATH"
git fetch origin
ORCA_COMMIT=$(git rev-parse --short HEAD)
ORCA_BRANCH=$(git rev-parse --abbrev-ref HEAD)
echo "   Current: $ORCA_BRANCH @ $ORCA_COMMIT"
echo ""

# Confirm sync
read -p "Pull latest from OrcaSlicer? (y/N) " -n 1 -r
echo
if [[ $REPLY =~ ^[Yy]$ ]]; then
    git pull origin main || git pull origin master
    ORCA_COMMIT=$(git rev-parse --short HEAD)
    echo "   Updated to: $ORCA_COMMIT"
fi
echo ""

# Show what changed in libslic3r
echo "📊 Recent libslic3r changes:"
git log --oneline --max-count=10 -- src/libslic3r/
echo ""

read -p "Sync libslic3r to factory-slicer? (y/N) " -n 1 -r
echo
if [[ ! $REPLY =~ ^[Yy]$ ]]; then
    echo "Sync cancelled."
    exit 0
fi

# Backup current state
cd "$FACTORY_PATH"
echo "💾 Creating backup..."
if [ -d "src/libslic3r.backup" ]; then
    rm -rf src/libslic3r.backup
fi
cp -r src/libslic3r src/libslic3r.backup
echo ""

# Sync libslic3r
echo "🔄 Syncing libslic3r..."
rsync -av --delete \
    --exclude='*.o' \
    --exclude='*.a' \
    --exclude='.DS_Store' \
    "$ORCA_PATH/src/libslic3r/" \
    "$FACTORY_PATH/src/libslic3r/"

# Sync CMake modules
echo "🔄 Syncing CMake modules..."
rsync -av --delete \
    "$ORCA_PATH/cmake/modules/" \
    "$FACTORY_PATH/cmake/modules/"

echo ""
echo "✅ Sync complete!"
echo ""

# Show changes
echo "📝 Changes:"
git status --short
echo ""

# Commit option
read -p "Commit these changes? (y/N) " -n 1 -r
echo
if [[ $REPLY =~ ^[Yy]$ ]]; then
    git add src/libslic3r cmake/modules
    git commit -m "Sync with OrcaSlicer upstream $ORCA_COMMIT

Synced from: $ORCA_BRANCH @ $ORCA_COMMIT
Date: $(date +%Y-%m-%d)

Changes synced:
- Complete libslic3r directory
- CMake modules

TODO: Test build and validate functionality"

    echo ""
    echo "✅ Changes committed!"
else
    echo ""
    echo "💡 Changes staged but not committed."
    echo "   Review with: git diff --staged"
    echo "   Commit with: git commit"
fi

echo ""
echo "⚠️  Next steps:"
echo "   1. Build: cd build && cmake .. && make"
echo "   2. Test: Run test suite"
echo "   3. Validate: Test with sample STL files"
echo ""
echo "💡 Backup available at: src/libslic3r.backup"
