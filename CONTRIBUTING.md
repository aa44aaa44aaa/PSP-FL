# Contributing

PSP-FL was built with AI help, and there's plenty left to do. Any improvement is welcome, big or
small: a bug fix, a new instrument, better sounds, a cleaner screen, a port to another console. If
you're not sure where to start, open an issue and ask.

- **Bugs:** open an issue with your PSP model, your custom firmware, what you did and what happened.
  Attach `PSP/GAME/PSPFL/boot_log.txt` if it crashed. A photo of the screen helps.
- **Ideas:** open an issue and say what you'd like PSP-FL to do.
- **Pull requests:** keep them small and focused. Follow `DESIGN.md` for anything on screen and include
  before/after screenshots from the simulator (`make -f Makefile.host`, `bash tools/run_sim.sh`).
  The UI checker has to report 0 issues and the build has no warnings. If you touch file loading
  (songs, WAVs, MIDI, kits), run `bash tests/fuzz/run.sh` too.
- **Sounds:** only add samples you made yourself or that are licensed for redistribution, and say where
  they come from.

By contributing you agree that your work is released under the GPL-3.0, like the rest of PSP-FL.
