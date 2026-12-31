# Lab 1 (POSIX port): three processes communicating via mqueue.
#   make / make all — bin/m1 bin/m2 bin/m3 (siblings in one dir: m1 execs m2, m2 execs m3)
#   make smoke      — 5 stable runs + queue-leak check
#   make clean

CXX      := g++
CXXFLAGS := -Wall -Wextra -O2
BINDIR   := bin
MODS     := m1 m2 m3

.PHONY: all smoke clean
all: $(addprefix $(BINDIR)/,$(MODS))

define RULE
$(BINDIR)/$(1): $(1)/$(1).cc | $(BINDIR)
	$$(CXX) $$(CXXFLAGS) $$< -o $$@
endef
$(foreach m,$(MODS),$(eval $(call RULE,$(m))))

$(BINDIR):
	mkdir -p $(BINDIR)

smoke: all
	bash smoke.sh

clean:
	rm -rf $(BINDIR)
