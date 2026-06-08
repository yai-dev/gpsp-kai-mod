# Third-party notes

This project includes runtime fonts and small helper code from the historical UO
gpSP kai tree. Some upstream documentation was not kept in the active tree
because it was obsolete, non-English, or unrelated to the current build.

## Baekmuk Batang font

The historical tree included the following notice:

```text
Copyright (c) 1986-2002 Kim Jeong-Hwan
All rights reserved.

Permission to use, copy, modify and distribute this font is hereby granted,
provided that both the copyright notice and this permission notice appear in all
copies of the font, derivative works or modified versions, and that the
following acknowledgement appear in supporting documentation:
    Baekmuk Batang, Baekmuk Dotum, Baekmuk Gulim, and Baekmuk Headline are
    registered trademarks owned by Kim Jeong-Hwan.
```

## WenQuanYi Bitmap Song

`assets/runtime/font/chinese_simplified.fbm` is generated from WenQuanYi Bitmap
Song 9pt using `tools/build_fbm_from_bdf.py`. The generated font covers common
symbols, kana, full-width forms, and CJK ideographs for the Simplified Chinese UI
and Chinese ROM filenames. ASCII text continues to use the existing Latin
fallback font.

WenQuanYi Bitmap Font is distributed under GPL-2 with the font embedding
exception. See:
<https://sourceforge.net/projects/wqy/files/wqy-bitmapfont/>

## Historical tools

The `tools/` directory may contain small utilities from the old tree. Keep only
tools that are useful for maintaining the current repository. Prefer source files
over old binary-only Windows utilities.
