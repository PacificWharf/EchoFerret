.DEFAULT_GOAL := help
MAKEFLAGS += --no-print-directory
.PHONY: help build doctor check-build-deps

help:
	@echo "make build   Build the CLI in build/"
	@echo "make doctor  Check build dependencies"

doctor:
	@/bin/sh scripts/doctor.sh

check-build-deps:
	@/bin/sh scripts/doctor.sh --quiet

build: check-build-deps
	cmake -S . -B build
	cmake --build build
