CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -O2

# make tudo     -> limpa os dados e roda os ajustes (make baixar é opcional)
all: tudo

tudo: dados ajustes

bin/%: src/%.cpp src/mmq.hpp
	mkdir -p bin
	$(CXX) $(CXXFLAGS) $< -o $@

baixar:
	sh baixar_dados.sh

dados: bin/limpar_dados
	./bin/limpar_dados

ajustes: bin/ajustes
	./bin/ajustes

clean:
	rm -rf bin

.PHONY: all tudo baixar dados ajustes clean
