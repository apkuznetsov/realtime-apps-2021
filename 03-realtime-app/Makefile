# Lab 3 (POSIX port): monitoring pair M2 (creator/sampler) + M1 (publisher).
#   make / make all — bin/m1 bin/m2
#   make smoke      — full 57 s run + trend checks + no leftovers
#   make clean

CXX      := g++
CXXFLAGS := -Wall -Wextra -O2
LDLIBS   := -lrt -pthread
BINDIR   := bin

.PHONY: all smoke clean
all: $(BINDIR)/m1 $(BINDIR)/m2

$(BINDIR)/m1: m1/m1.cc | $(BINDIR)
	$(CXX) $(CXXFLAGS) $< -o $@ $(LDLIBS)

$(BINDIR)/m2: m2/m2.cc | $(BINDIR)
	$(CXX) $(CXXFLAGS) $< -o $@ $(LDLIBS)

$(BINDIR):
	mkdir -p $(BINDIR)

smoke: all
	bash smoke.sh

clean:
	rm -rf $(BINDIR)
