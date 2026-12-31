# Lab 2 (pthreads): build and smoke.
#   make / make all — bin/lab2
#   make smoke      — 20 stable runs
#   make tsan       — one-off ThreadSanitizer run
#   make clean

CXX      := g++
CXXFLAGS := -Wall -Wextra -O2
LDLIBS   := -pthread
BINDIR   := bin

.PHONY: all smoke tsan clean
all: $(BINDIR)/lab2

$(BINDIR)/lab2: lab2.cc | $(BINDIR)
	$(CXX) $(CXXFLAGS) $< -o $@ $(LDLIBS)

$(BINDIR):
	mkdir -p $(BINDIR)

smoke: all
	bash smoke.sh

tsan:
	$(CXX) -Wall -Wextra -O1 -fsanitize=thread lab2.cc -o /tmp/lab2_tsan $(LDLIBS)
	timeout 30 /tmp/lab2_tsan >/tmp/tsan.out 2>&1 && echo "TSAN CLEAN" || { tail -20 /tmp/tsan.out; exit 1; }

clean:
	rm -rf $(BINDIR)
