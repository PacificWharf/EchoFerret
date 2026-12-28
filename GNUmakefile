.DEFAULT_GOAL := help
MAKEFLAGS += --no-print-directory
.PHONY: help build doctor check-build-deps

help:
	@echo "make build              Build the CLI in build/"
	@echo "make doctor             Check all development dependencies"
	@echo "make doctor -- --build  Check build dependencies only"
	@echo "make doctor -- --test   Check test dependencies only"
	@echo "make doctor fix         Offer to install missing packages"

# Make treats fix and the flags after -- as goals. Only doctor acts on them.
ifneq ($(filter doctor,$(MAKECMDGOALS)),)
ifneq ($(filter-out doctor fix --build --test,$(MAKECMDGOALS)),)
$(error Usage: make doctor [fix] -- [--build] [--test])
endif
.PHONY: fix --build --test
fix --build --test:
	@:
endif

# Only the explicit "doctor fix" pair may request installation.
ifeq ($(wordlist 1,2,$(MAKECMDGOALS)),doctor fix)
doctor:
	@/bin/sh scripts/doctor.sh --fix $(filter --build --test,$(MAKECMDGOALS))
else
ifneq ($(filter fix,$(MAKECMDGOALS)),)
$(error Use make doctor fix before any dependency flags)
endif
doctor:
	@/bin/sh scripts/doctor.sh $(filter --build --test,$(MAKECMDGOALS))
endif

check-build-deps:
	@/bin/sh scripts/doctor.sh --build --quiet

build: check-build-deps
	cmake -S . -B build
	cmake --build build
