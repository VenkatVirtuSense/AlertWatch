# 2019 06Jun 11

Lots of unused variables and signed-unsigned comparisons, those aren't usually an issue.
Easy to fix and rare to cause bugs.

Initialization re-ordering - Can be a bigger deal but also easy to fix.

Adding parentheses to make operator precedence clear, also easy

"control reaches end of non-void function"
These can be dangerous. There's a few in CVS_Utils.cpp.

Unknown pragma in cvui.h. That's not our code so maybe we don't care.

Extra semicolon - truly pedantic, thanks -Wpedantic.

printf format wrong signed / unsigned

Statement has no effect

Comparison is always true

CVS_Utils.cpp has a lot of functions that are repeated with slight variations, 
might be easy to refactor. Especially the image saving functions.
