# Produit la librairie statique libstatique.a a partir des sources de ce repertoire

TRG=libstatique.a

include ../Makefile.commun

all: $(TRG)

# avr-ar regroupe les fichiers objets dans une archive (c: creer, r: inserer, s: indexer)
$(TRG): $(OBJDEPS)
	$(AR) crs $@ $^

clean:
	$(REMOVE) $(TRG) $(OBJDEPS) *.d
