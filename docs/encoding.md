# Encoding and text policy

Use English for project-owned text: Markdown, Makefiles, scripts, source
comments, and configuration comments.

Use UTF-8 for text files. The repository should not require Shift JIS just to
read comments or configuration.

## Runtime language files

Files under `config/runtime/cfg/` are emulator message catalogs. They contain
user-visible strings and may include non-ASCII text for supported languages.
Keep them as UTF-8 where the emulator format allows it.

Do not translate user-visible language packs as part of comment cleanup. Treat
that as localization work.

## Configuration comments

Runtime configuration files can include comments, but comments must be English.
Game titles and ROM IDs are data. Do not translate or rewrite them unless the
format explicitly treats the text as a comment.

`GBA/CFG/rom_names.txt` is UTF-8. Its comments should stay in English, but the
display-name side of each `filename=display name` mapping may use the user's
language.

## Source comments

Source comments should explain current behavior. Avoid comments that only say a
file was moved, a workaround used to exist, or a previous implementation was
different.

When translating old comments, prefer short technical English over literal
word-by-word translation.
