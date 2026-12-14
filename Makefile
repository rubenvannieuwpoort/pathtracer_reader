# The reader and the renderer. Run `make` for a list of targets.

help:
	@echo "make reader   rebuild the web pages in reader/"
	@echo "make pdf      rebuild them, and make reader/light-simulated.pdf"
	@echo "make test     check the renderer's mathematics"
	@echo "make ch04     build and render one chapter, into code/out/"
	@echo "make all      render every chapter (slow: try QUALITY=0.05 make all)"
	@echo "make clean    delete compiled programs and renders, but not the reader"

reader:
	python3 reader/build.py

pdf:
	python3 reader/build.py --pdf

# Everything else is done by code/Makefile.
all test clean:
	$(MAKE) -C code $@

ch%:
	$(MAKE) -C code $@

.PHONY: help reader pdf all test clean
