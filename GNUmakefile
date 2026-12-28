.DEFAULT_GOAL := help
MAKEFLAGS += --no-print-directory
.PHONY: help build doctor check-build-deps

help:
	@echo "make build              Build the CLI in build/"
	@echo "make doctor             Check all development dependencies"
	@echo "make doctor -- --build  Check build dependencies only"
	@echo "make doctor -- --test   Check test dependencies only"

# After --, Make treats flags as additional goals. Only doctor acts on them.
ifneq ($(filter doctor,$(MAKECMDGOALS)),)
ifneq ($(filter-out doctor --build --test,$(MAKECMDGOALS)),)
$(error Usage: make doctor -- [--build] [--test])
endif
.PHONY: --build --test
--build --test:
	@:
endif

doctor:
	@/bin/sh scripts/doctor.sh $(filter --build --test,$(MAKECMDGOALS))

check-build-deps:
	@/bin/sh scripts/doctor.sh --build --quiet

build: check-build-deps
	cmake -S . -B build
	cmake --build build
