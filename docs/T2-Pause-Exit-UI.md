# Pause and exit interaction alignment

Tetris Canvas pause screen now draws clickable Continue and Return to Menu buttons, and HandleMouseClick routes them while paused. Existing ESC/R paths remain. This gives players a visible mouse path out of a paused match instead of requiring keyboard knowledge. It remains Canvas-based; no UMG migration was started.

T2_pause_buttons_build.log succeeded; T2_pause_buttons_tests.log:56 Success, exit0. Mouse physical/window and visual layout acceptance remain pending.

Classroom direction B (class relationships) is now selected by the user; implementation is sequenced after this interaction milestone and requires its own rule-state tests.
