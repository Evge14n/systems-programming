NASM = nasm
LD = ld
NFLAGS = -f elf64
TARGETS = hello fibonacci

all: $(TARGETS)

hello: hello.o
	$(LD) -o $@ $<

hello.o: hello.asm
	$(NASM) $(NFLAGS) -o $@ $<

fibonacci: fibonacci.o
	$(LD) -o $@ $<

fibonacci.o: fibonacci.asm
	$(NASM) $(NFLAGS) -o $@ $<

clean:
	rm -f *.o $(TARGETS)

.PHONY: all clean
