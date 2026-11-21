# Produit la librairie statique libstatique.a a partir des sources de ce repertoire

BUILD_DIR=../build/lib
TRG=$(BUILD_DIR)/libstatique.a

include ../Makefile.commun

all: $(TRG)

# avr-ar regroupe les fichiers objets dans une archive (c: creer, r: inserer, s: indexer)
$(TRG): $(OBJDEPS)
	mkdir -p $(@D)
	$(AR) crs $@ $^

clean:
	rm -rf $(BUILD_DIR)
