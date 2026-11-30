# Runnable Example Project Standard

An example is considered **runnable** only when its complete project files exist in the repository and its advertised Engine version has a repeatable validation path.

## Required contents

- A valid EMBER project configuration and startup Scene.
- All source files and assets needed to reproduce the result, with licenses recorded.
- A README with the goal, supported Engine version, prerequisites, setup steps and controls.
- Expected result and a short explanation of the important implementation choices.
- Common mistakes and recovery steps.
- A clear statement of whether the project is a minimal feature sample, gameplay pattern or sample game.

## Catalog metadata

Each entry in `examples/catalog.json` must include:

- `id`: stable, unique machine identifier.
- `title` and `description`: user-facing summary.
- `project_path`: repository-relative project directory.
- `engine_version`: exact Engine version validated.
- `status`: `planned`, `experimental` or `runnable`.
- `tags`: searchable topics.

Only `runnable` entries may be presented as ready-to-open projects. Experimental entries must disclose missing validation. Planned entries are not displayed as downloadable projects.

## Validation expectations

- Validate project configuration and startup Scene loading.
- Build or open the project with the matching Engine version.
- Exercise the documented core behavior through automated tests where feasible.
- Keep CI validation alongside the example when practical.
- Update the catalog and guide in the same change as any breaking project update.

## Quality bar

Prefer small examples that teach one concept clearly before large sample games. Planned progression: minimal feature examples, complete gameplay patterns, then small games such as a platformer, top-down RPG and shooter.
