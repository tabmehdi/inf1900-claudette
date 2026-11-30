# Produit le programme du robot (projet final) : les sources .cpp de ce
# repertoire et la librairie ../lib/libstatique.a

PROJECTNAME=robot
LIBDIR=../lib
BUILD_DIR=../build/app
LIB_BUILD_DIR=../build/lib

INC=-I$(LIBDIR)
LIBS=-L$(LIB_BUILD_DIR) -lstatique

include ../Makefile.commun

PRJSRC = $(wildcard *.cpp)

TRG=$(BUILD_DIR)/$(PROJECTNAME).elf
HEXROMTRG=$(BUILD_DIR)/$(PROJECTNAME).hex
HEXTRG=$(HEXROMTRG) $(BUILD_DIR)/$(PROJECTNAME).ee.hex
LDFLAGS=-Wl,-Map,$(TRG).map -mmcu=$(MCU)

.PHONY: install debug lib

all: $(TRG) $(HEXROMTRG)

# lib est toujours executee : la librairie est remise a jour avant chaque edition de liens
lib:
	$(MAKE) -C $(LIBDIR)

# $(LIBS) apres $(OBJDEPS) : l'editeur de liens lit de gauche a droite
$(TRG): $(OBJDEPS) lib
	mkdir -p $(@D)
	$(CC) $(LDFLAGS) -o $(TRG) $(OBJDEPS) $(LIBS) -lm

$(BUILD_DIR)/%.hex: $(BUILD_DIR)/%.elf
	$(OBJCOPY) -j .text -j .data -O $(HEXFORMAT) $< $@

install: $(HEXROMTRG)
	$(AVRDUDE) -c $(AVRDUDE_PROGRAMMERID) \
	-p $(MCU) -P usb -e -U flash:w:$(HEXROMTRG)

# make debug : recompile l'application avec DEBUG defini pour activer DEBUG_PRINT
debug: CFLAGS += -DDEBUG
debug: clean all

clean:
	rm -rf $(BUILD_DIR)