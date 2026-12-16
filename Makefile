CFLAGS := $(shell pkg-config --cflags sdl2)
LIBS   := $(shell pkg-config --libs sdl2)

all : final

final : build/main.o build/CPU.o build/ReadWriteHelper.o build/util.o build/display.o
	@g++ -Wall -o lazygba build/main.o build/CPU.o build/ReadWriteHelper.o build/util.o build/display.o $(LIBS)
	@echo "Success!"

build/main.o : main.cpp
	@mkdir -p build
	@g++ -Wall $(CFLAGS) -c main.cpp -o build/main.o

build/CPU.o : CPU.cpp
	@mkdir -p build
	@g++ -Wall -c CPU.cpp -o build/CPU.o

build/ReadWriteHelper.o : ReadWriteHelper.cpp
	@mkdir -p build
	@g++ -Wall -c ReadWriteHelper.cpp -o build/ReadWriteHelper.o

build/util.o : util.cpp
	@mkdir -p build
	@g++ -Wall -c util.cpp -o build/util.o

build/display.o : display.cpp
	@mkdir -p build 
	@g++ -Wall $(CFLAGS) -c display.cpp -o build/display.o

clean :
	@rm -rf build lazygba
