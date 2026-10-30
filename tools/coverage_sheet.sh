#!/bin/bash
# Contact sheet of one coverage scenario (needs ImageMagick `montage`):  tools/coverage_sheet.sh <scenario>  -> build/coverage/<scenario>/sheet.jpg (3 columns, 480x272 tiles in shot order)
cd "$(dirname "$0")/../build/coverage/$1" && montage dqvin*_f*.jpg -tile 3x -geometry 480x272+4+4 sheet.jpg 2>/dev/null && echo "$PWD/sheet.jpg"
