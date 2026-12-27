CPPFLAGS = -Itest/stub -DFP_DECNUM -DNO_BASE_FLOAT -Isrc
CFLAGS = -O2 -fsigned-char -fno-strict-aliasing -MMD
CXXFLAGS = $(CFLAGS) -std=c++11
CORE = $(wildcard src/free42/*.cc)
DEC = $(filter-out src/free42/decCommon.c src/free42/decBasic.c,$(wildcard src/free42/*.c))
OBJS = $(CORE:src/free42/%.cc=build/%.o) $(DEC:src/free42/%.c=build/%.o) build/calculator.o build/lcd_text.o build/landscape.o build/nv3007.o build/panel.o
.PHONY: test
test: build/test
	./build/test
build:
	mkdir -p build
build/%.o: src/free42/%.cc | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@
build/%.o: src/free42/%.c | build
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@
build/%.o: src/%.cpp | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@
build/panel.o: test/panel.cpp | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@
build/test: test/native.cpp $(OBJS)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) test/native.cpp $(OBJS) -o $@
-include $(wildcard build/*.d)
