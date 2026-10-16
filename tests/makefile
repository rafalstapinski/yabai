.PHONY: clean build run all

all: clean build run

clean:
	rm -rf ./bin

build:
	mkdir -p ./bin
	clang ./src/tests.m -o ./bin/tests -DTESTS -DPROFILE=1 -F/System/Library/PrivateFrameworks -framework Carbon -framework Cocoa -framework CoreServices -framework CoreVideo -framework SkyLight
	clang -std=c11 -Wall -Wextra ./src/application_refresh.c -o ./bin/application_refresh
	clang -std=c11 -Wall -Wextra ./src/window_membership.c -o ./bin/window_membership

run:
	./bin/tests
	./bin/application_refresh
	./bin/window_membership
