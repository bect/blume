# blume - Modular Desktop Canvas Engine
# See LICENSE file for copyright and license details.

include config.mk

SRC = blume.c drw.c util.c \
      components/clock.c \
      components/calendar.c \
      components/wallpaper.c \
      components/analog_clock.c \
      components/launcher.c

OBJ = $(SRC:.c=.o)

all: blume

.c.o:
	$(CC) -o $@ -c $(CFLAGS) $<

$(OBJ): config.h config.mk drw.h util.h components.h

config.h:
	cp config.def.h config.h

blume: $(OBJ)
	$(CC) -o $@ $(OBJ) $(LDFLAGS)

clean:
	rm -f blume $(OBJ)

install: all
	mkdir -p $(DESTDIR)$(PREFIX)/bin
	cp -f blume $(DESTDIR)$(PREFIX)/bin
	chmod 755 $(DESTDIR)$(PREFIX)/bin/blume

uninstall:
	rm -f $(DESTDIR)$(PREFIX)/bin/blume

.PHONY: all clean install uninstall
