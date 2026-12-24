# Experimental N47 Sport Displays

Renderer-only prototype, not an installable CIC plugin. `sport_style.h` owns tile creation, labels, display ranges and layout. `sport_view.c` owns lifecycle and updates. Shared SDK styles remain unchanged. No ECU I/O or background work. Host test: see Build shared LVGL and test Sport Displays in installer-tests.yml. QNX build and vehicle validation remain required.
