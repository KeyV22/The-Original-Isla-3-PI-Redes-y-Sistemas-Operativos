# Makefile del intermediario - TicAmazon
CXX      := g++
CXXFLAGS := -std=c++17 -Wall -Wextra -O2 -pthread
LDFLAGS  := -pthread


BUILDDIR := build
BIN      := intermediario
BIN_AGENTE := agente

FUENTES := main.cpp \
           Servidor.cpp Manejadorconexion.cpp Router.cpp \
           Httprequest.cpp Httpresponse.cpp Parserproforma.cpp \
           ServicioProductos.cpp PaginasHtml.cpp \
           Vsocket.cpp Socket.cpp SSLSocket.cpp \
           HttpCliente.cpp RegistroServidores.cpp ServicioProductosDistribuido.cpp Descubrimiento.cpp \
           ProtocoloIslas.cpp RegistroIslas.cpp DescubrimientoIslas.cpp \
           ServicioIslas.cpp ServidorIslas.cpp ConsultaIslas.cpp AdminNodos.cpp

OBJETOS := $(patsubst %.cpp,$(BUILDDIR)/%.o,$(FUENTES))

.PHONY: all clean run

all: $(BIN) $(BIN_AGENTE)

$(BIN): $(OBJETOS)
	$(CXX) $(OBJETOS) -o $@ $(LDFLAGS) -lssl -lcrypto

# El agente es un programa aparte (tiene su propio main), se compila solo
$(BIN_AGENTE): Agente.cpp
	$(CXX) $(CXXFLAGS) Agente.cpp -o $@ $(LDFLAGS)

$(BUILDDIR)/%.o: %.cpp | $(BUILDDIR)
	$(CXX) $(CXXFLAGS) -MMD -MP -c $< -o $@

$(BUILDDIR):
	mkdir -p $(BUILDDIR)

run: $(BIN)
	./$(BIN) $(or $(PUERTO),8080)

clean:
	rm -rf $(BUILDDIR) $(BIN) $(BIN_AGENTE)

-include $(OBJETOS:.o=.d)