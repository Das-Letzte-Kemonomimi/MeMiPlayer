# MeMiPlayer — Agent & Contributor Instructions

## Branches & Workflow

- **Integrate on `dev`**: All feature and bugfix work targets `dev` (`VERSION` ends with `-dev`, e.g. `1.0.1-dev`).
- **`main` is release-only**: Only merge prepared releases (`X.Y.Z`) from `dev` into `main`, then merge `main` back into `dev` and bump to `(next)-dev` via `packaging/bump-version.sh`.
- **Single-source-of-truth changelog**: User-facing changes go into `data/changelog.json` (both `en` and `pl`), validated by `python3 scripts/changelog.py validate`.
- **Local verification**: Run `bash scripts/run_all_tests.sh` before pushing.
