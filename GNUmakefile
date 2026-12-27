.DEFAULT_GOAL := help
.PHONY: help build

help:
	@echo "make build   Build the CLI in build/"

VERSION := $(shell awk '$$1 == "VERSION" {print $$2}' CMakeLists.txt)

ifneq ($(shell command -v cmake),)
build:
	cmake -S . -B build
	cmake --build build
else
# Temporary bootstrap for the single-file CLI until CMake is installed.
build: build/echoferret

build/echoferret: src/main.cpp src/version.hpp.in CMakeLists.txt GNUmakefile
	test -n "$(VERSION)"
	mkdir -p build
	sed 's/@PROJECT_VERSION@/$(VERSION)/g' src/version.hpp.in > build/version.hpp
	$(CXX) -std=c++20 -Ibuild src/main.cpp -o $@
endif
