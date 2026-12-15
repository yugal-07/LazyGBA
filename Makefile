all : final

final: main.cpp util.cpp ReadWriteHelper.cpp CPU.cpp
	@g++ -Wall -o lazygba main.cpp CPU.cpp ReadWriteHelper.cpp util.cpp
	@echo "Success!"
