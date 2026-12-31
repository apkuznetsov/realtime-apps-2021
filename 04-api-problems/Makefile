# Build for the 12 Linux API problems (course "Real-time Applications", 2021).
# Each problem NN-*.c builds to bin/solution-NN.
#   make          build all solutions
#   make smoke    build + run verification scenarios (prints PASS/FAIL lines)
#   make clean    remove bin/

CC      := gcc
CFLAGS  := -Wall -Wextra -O2 -std=gnu11
BINDIR  := bin
NUMS    := 135 352 353 354 356 461 463 464 465 571 572 573
LDLIBS_135 := -ldl

TARGETS := $(foreach n,$(NUMS),$(BINDIR)/solution-$(n))

.PHONY: all smoke clean
all: $(TARGETS)

define RULE
$(BINDIR)/solution-$(1): $$(firstword $$(wildcard $(1)-*.c)) | $$(BINDIR)
	$$(CC) $$(CFLAGS) $$< -o $$@ $$(LDLIBS_$(1))
endef
$(foreach n,$(NUMS),$(eval $(call RULE,$(n))))

$(BINDIR):
	mkdir -p $(BINDIR)

smoke: all
	bash smoke.sh

clean:
	rm -rf $(BINDIR)
