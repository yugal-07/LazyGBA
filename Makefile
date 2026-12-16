all : final

final : build/main.o build/CPU.o build/ReadWriteHelper.o build/util.o
	@g++ -Wall -o lazygba build/main.o build/CPU.o build/ReadWriteHelper.o build/util.o
	@echo "Success!"

build/main.o : main.cpp
	@mkdir -p build
	@g++ -Wall -c main.cpp -o build/main.o

build/CPU.o : CPU.cpp
	@mkdir -p build
	@g++ -Wall -c CPU.cpp -o build/CPU.o

build/ReadWriteHelper.o : ReadWriteHelper.cpp
	@mkdir -p build
	@g++ -Wall -c ReadWriteHelper.cpp -o build/ReadWriteHelper.o

build/util.o : util.cpp
	@mkdir -p build
	@g++ -Wall -c util.cpp -o build/util.o

clean :
	@rm -rf build lazygba
