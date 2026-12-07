# Changelog Rules & Writing Guide

> **Looking for release history?**
> All release notes and unreleased development highlights live in [`data/changelog.json`](data/changelog.json) (Single Source of Truth) and are published on **GitHub Releases** and rolling **`dev-build`** pre-releases.

This file defines the rules contributors and AI agents follow whenever making user-facing changes in MeMiPlayer.

## 1. Where & When to Record Changes

- **File to update**: `data/changelog.json` (prefer using `python3 scripts/changelog.py` rather than editing JSON by hand).
- **Target entry**: During normal work on `dev`, append entries to the single active `"isDev": true` object at index `0` (matching the current `-dev` app version in `VERSION`, e.g. `1.0.1-dev`).
- **Stable releases**: On release preparation, promote the top entry to `X.Y.Z` with `"isLatest": true` and remove `"isDev"`.

## 2. Humanization Rules

1. Describe the user benefit, not internal C++/Qt/CMake plumbing.
2. Provide both English (`en`) and Polish (`pl`) descriptions for every bullet.
3. Keep each bullet crisp and clear (1–2 sentences max).
