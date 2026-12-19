CXX      := g++
CXXFLAGS := -std=c++17 -O2 -Wall -Wextra -Isrc/internal -Isrc/utilities -I. -DCPPHTTPLIB_OPENSSL_SUPPORT
LDLIBS   := -lssl -lcrypto -lsqlite3 -pthread

ifeq ($(shell uname -s),Darwin)
OPENSSL_DIR := $(shell brew --prefix openssl 2>/dev/null)
CXXFLAGS += -Wno-deprecated-declarations -I$(OPENSSL_DIR)/include
LDLIBS   := -L$(OPENSSL_DIR)/lib $(LDLIBS) -framework CoreFoundation -framework Security
endif
LIB_SRC  := src/core/Graph.cpp src/core/Osm.cpp src/core/Database.cpp src/core/Router.cpp

all: server

build/%.o: src/core/%.cpp
	@mkdir -p build
	$(CXX) $(CXXFLAGS) -c $< -o $@

LIB_OBJ := $(patsubst src/core/%.cpp,build/%.o,$(LIB_SRC))

build/Main.o: src/Main.cpp
	@mkdir -p build
	$(CXX) $(CXXFLAGS) -c $< -o $@

server: $(LIB_OBJ) build/Main.o
	$(CXX) $^ -o $@ $(LDLIBS)

test_router: $(LIB_OBJ) tests/RouterTest.cpp
	$(CXX) $(CXXFLAGS) $^ -o $@ $(LDLIBS)

test: test_router
	./test_router

clean:
	rm -rf build server test_router
