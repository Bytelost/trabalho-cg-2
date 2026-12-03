# Atalhos para compilar e executar a partir da raiz do projeto
.PHONY: all run

all:
	cmake -S . -B build
	cmake --build build

# Executa na raiz para que os caminhos relativos de models e web sejam válidos
run: all
	./build/T-Rex.x
