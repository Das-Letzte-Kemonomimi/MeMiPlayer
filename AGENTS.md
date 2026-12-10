# MeMiPlayer — Agent & Contributor Instructions

## Branches & Workflow

- **Integrate on `dev`**: All feature and bugfix work targets `dev` (`VERSION` ends with `-dev`, e.g. `1.0.1-dev`).
- **`main` is release-only**: Only merge prepared releases (`X.Y.Z`) from `dev` into `main`, then merge `main` back into `dev` and bump to `(next)-dev` via `packaging/bump-version.sh`.
- **Single-source-of-truth changelog**: User-facing changes go into `data/changelog.json` (both `en` and `pl`), validated by `python3 scripts/changelog.py validate`.
- **Local verification**: Run `bash scripts/run_all_tests.sh` before pushing or preparing a release.
- **No unsolicited publish**: Never push `main`, push release tags, create a stable release, or publish `dev-build` unless the user explicitly approves it.

## Commits

- Use Conventional Commits with a scope: `feat(player): ...`, `fix(updater): ...`, `ci(release): ...`, `docs(agents): ...`.
- Use an imperative, lowercase summary and no AI-generated attribution in commit scope or changelog text.
- Keep feature and bugfix work on topic branches off `dev`; merge integration work into `dev`.

## Semantic Versioning (`X.Y.Z`)

Version changes follow semantic versioning:

| Conventional commit type | Release type | Version bump |
|---|---|---|
| `fix:`, `docs:`, `chore:`, `style:`, `refactor:` | **patch release** | `Z` +1 (`1.0.5` -> `1.0.6`) |
| `feat:` with backward-compatible behavior | **minor release** | `Y` +1 (`1.0.5` -> `1.1.0`) |
| `feat!:`, breaking settings/config/data format, removed behavior, or a public compatibility break | **major release** | `X` +1 (`1.0.5` -> `2.0.0`) |

Use this rule of thumb:

- Fixes, documentation, CI, tooling, and internal refactors: patch.
- New features and views that preserve existing behavior: minor.
- Breaking user data, settings, install paths, public behavior, or removed functionality: major.

## Release Workflow

1. Keep normal development on `dev` with `X.Y.Z-dev` in `VERSION`.
2. Promote user-facing changes to a stable entry in `data/changelog.json` only during release preparation.
3. Prepare a release from `dev` as `X.Y.Z`, run the full test suite and release content checks, merge `dev` into `main`, then start the next development cycle as `(next)-dev`.
4. Use `packaging/bump-version.sh X.Y.Z` for stable versions and `packaging/bump-version.sh X.Y.(Z+1)-dev` for the next development version.
5. Only after explicit approval, push `main` and `dev` together. `main` publishing creates the stable release; `dev` publishes or rebuilds only the documented development channel.

Never `-dev` the `main` version, hand-push tags, force-push release branches, or maintain a second release path.
