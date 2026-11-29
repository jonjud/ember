# EMBER Studio Branding

EMBER Editor optionally loads a studio branding file named `ember-studio.json` from the same directory as the Editor executable. This is an Editor-only customization; the standalone game runtime and `ember_engine` do not read this file.

## Schema version 1

```json
{
  "schema_version": 1,
  "brand_name": "Northstar Studio",
  "default_theme": "dark",
  "accent_color": [0.22, 0.55, 0.92, 1.0]
}
```

- `schema_version`: must be `1`.
- `brand_name`: required, 1–64 UTF-8 bytes. Displayed in the Editor window title and Appearance menu.
- `default_theme`: `dark` or `light`; used only when the user has not saved an Editor theme preference.
- `accent_color`: required RGBA array with exactly four finite numeric channels in the inclusive range [0, 1]. Applied to Editor accent, check-mark and slider colors.
- The file is limited to 4 KiB. Missing files are normal; malformed or unsupported files are ignored and logged as warnings.

## Precedence

1. A saved user theme selection (Dark, Light or imported Custom) takes precedence over `default_theme`.
2. Studio branding supplies the default theme only when no valid user theme preference exists.
3. Studio accent and brand identity remain active independently of the selected theme.
4. Imported user themes continue to persist in the user's Preferences directory; the studio branding file never overwrites that copy.

This configuration is intended for studio-built Editor distributions. It does not alter project files, game exports, Engine runtime behavior, or global user preferences beyond the existing Editor theme selection.

## Authoring from the Editor

Open **Appearance → Studio Branding...** to edit the studio name, default theme and RGBA accent. Use **Validate** before saving; **Save JSON...** writes a version-1 file using an atomic replacement and keeps a backup of an existing destination. Save it as `ember-studio.json` beside the Editor executable to activate it on the next launch. Saving a branding file does not change the current Editor theme or global user preferences.
