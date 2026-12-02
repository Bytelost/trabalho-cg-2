# Atalhos para compilar e executar a partir da raiz do projeto
.PHONY: all run

all:
	cmake -S . -B build
	cmake --build build

run: all
	./build/T-Rex.x
