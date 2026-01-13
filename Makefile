LIBS := -lSDL3 -lSDL3_image
INCLUDE := -Isrc
CFLAGS := -std=c23 -O3 -Wall -Wextra -Wpedantic
CXXFLAGS := -std=c++23 -Wall -Wextra -Wpedantic -Wold-style-cast
DEBUGFLAGS := -O -ggdb -DDEBUG -ftrapv
RELEASEFLAGS := -O3 -Werror

setup:
	@echo "Running setup script"
	@mkdir -p dist
	@mkdir -p dist/lib
	@echo "Done!"

clean:
	@echo "Running clean script"
	@rm -r dist
	@echo "Done!"

buildDebug:
	@echo "Running debug build script"
	@g++ $(CXXFLAGS) $(DEBUGFLAGS) $(INCLUDE) src/main.cpp -Ldist/lib $(LIBS) -o dist/pptool2-debug
	@cp -r assets dist/assets
	@echo "Done!"

buildRelease:
	@echo "Running release build script"
	@g++ $(CXXFLAGS) $(RELEASEFLAGS) $(INCLUDE) src/main.cpp -Ldist/lib $(LIBS) -o dist/pptool2
	@cp -r assets dist/assets
	@echo "Done!"

runDebug:
	@echo "Running project in debug mode"
	@dist/pptool2-debug
	@echo "Done!"

runRelease:
	@echo "Running project in release mode"
	@dist/pptool2
	@echo "Done!"

debug: buildDebug runDebug

release: buildRelease runRelease

format:
	@echo "Formatting project"
	@clang-format -i $(shell find src/** -type f)
	@echo "Done!"

buildRun: build run

.PHONY: setup clean buildDebug buildRelease runDebug runRelease debug release format
