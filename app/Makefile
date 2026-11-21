# Produit le programme du robot (projet final) : les sources .cpp de ce
# repertoire et la librairie ../lib/libstatique.a

PROJECTNAME=robot
LIBDIR=../lib

INC=-I$(LIBDIR)
LIBS=-L$(LIBDIR) -lstatique

include ../Makefile.commun

PRJSRC=$(wildcard *.cpp)

TRG=$(PROJECTNAME).elf
HEXROMTRG=$(PROJECTNAME).hex
HEXTRG=$(HEXROMTRG) $(PROJECTNAME).ee.hex
LDFLAGS=-Wl,-Map,$(TRG).map -mmcu=$(MCU)

.PHONY: install debug lib

all: $(TRG) $(HEXROMTRG)

# lib est toujours executee : la librairie est remise a jour avant chaque edition de liens
lib:
	$(MAKE) -C $(LIBDIR)

# $(LIBS) apres $(OBJDEPS) : l'editeur de liens lit de gauche a droite
$(TRG): $(OBJDEPS) lib
	$(CC) $(LDFLAGS) -o $(TRG) $(OBJDEPS) $(LIBS) -lm

%.hex: %.elf
	$(OBJCOPY) -j .text -j .data -O $(HEXFORMAT) $< $@

install: $(HEXROMTRG)
	$(AVRDUDE) -c $(AVRDUDE_PROGRAMMERID) \
	-p $(MCU) -P usb -e -U flash:w:$(HEXROMTRG)

# make debug : recompile l'application avec DEBUG defini pour activer DEBUG_PRINT
debug: CFLAGS += -DDEBUG
debug: clean all

clean:
	$(REMOVE) $(TRG) $(TRG).map $(OBJDEPS) $(HEXTRG) *.d