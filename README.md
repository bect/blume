# blume - The Smart Desktop Canvas Engine

**blume** is an ultra-minimalist desktop overlay for X11 (designed specifically for `dwm`). It transforms your empty root window into a beautiful, dynamic canvas while maintaining absolute "Suckless" efficiency.

---

## Installation

### Dependencies
You will need the `X11`, `Xft`, and `fontconfig` development headers:
```bash
# Ubuntu/Debian
sudo apt install libx11-dev libxft-dev libfontconfig1-dev
```

### Building
```bash
git clone https://github.com/bect/blume.git
cd blume
cp config.def.h config.h
make
sudo make install
```

---

## Configuration

Editing `config.h` is the Suckless way. You can tune the engine's behavior with a few simple tokens:

```c
/* Core Background */
static const char bg_color[]      = "#2a1718"; 
static const char bg_wallpaper[]  = "/path/to/wallpaper.jpg"; 
static const unsigned int bg_interval = 3600; 

/* Unified Timing */
static const unsigned int widget_interval = 60; /* Redraw every 60s */

/* Smart Logic Toggle */
static const int smart_sleep = 1; /* Hibernate when covered by windows */
```

## Running blume

Add the following line to your `.xinitrc` to start blume before your window manager:

```bash
blume &
```

---

## License
See `LICENSE` for details.