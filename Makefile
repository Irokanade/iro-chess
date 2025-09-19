SRCDIR = src
BINDIR = bin
TARGET = iro-chess
SOURCES = $(SRCDIR)/board.c $(SRCDIR)/eval.c $(SRCDIR)/hashkeys.c $(SRCDIR)/perft.c $(SRCDIR)/search.c $(SRCDIR)/uci.c $(SRCDIR)/util.c $(SRCDIR)/main.c
CFLAGS = -O3 -ffast-math

all: mac

mac: $(BINDIR)
	gcc $(CFLAGS) $(SOURCES) -o $(BINDIR)/$(TARGET)

linux: $(BINDIR)
	gcc $(CFLAGS) $(SOURCES) -o $(BINDIR)/$(TARGET)

windows: $(BINDIR)
	x86_64-w64-mingw32-gcc $(CFLAGS) $(SOURCES) -o $(BINDIR)/$(TARGET).exe

$(BINDIR):
	mkdir -p $(BINDIR)

clean:
	rm -rf $(BINDIR)

