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

ajustes: dados bin/ajustes
	./bin/ajustes $(ANOS)

clean:
	rm -rf bin

.PHONY: all tudo baixar dados ajustes clean

bin/testes: tests/testes.cpp src/mmq.hpp
	mkdir -p bin
	$(CXX) $(CXXFLAGS) $< -o $@

testar: bin/ajustes bin/limpar_dados bin/testes
	./bin/testes
	python3 tests/testar.py

.PHONY: testar
