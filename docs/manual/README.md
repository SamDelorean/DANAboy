# DANAboy user manual

Same structure, look and rules as the ASPRO and OS3K Dana manuals. The chapters are Markdown;
the look is only in `style.css`. `brand/`, `fonts/`, `template.html` and `build.py` are
the same files as in those manuals; `style.css` changes the footer and a few rules.

- `en/`: the English chapters. The Spanish ones have the same names and are kept outside this repository.
- `img/`: the screens. `STATUS.md`: what has to be checked.

    python3 docs/manual/build.py --final docs/manual/en DANAboy-0.1.1-manual-en.pdf

It needs `pandoc` and Chromium or Chrome (`CHROME` gives its path). For a new version, change the
number in `en/00-title.md`, `en/02-card.md`, `en/07-about.md` and the footer in `style.css`.
