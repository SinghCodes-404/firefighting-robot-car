CXXFLAGS = -std=c++17 -O2 -Wall -Wextra
BRAIN = firebot/brain.cpp firebot/brain.h firebot/config.h simulation/world.h

test: build/test
	./build/test

build/%: simulation/%.cpp $(BRAIN)
	@mkdir -p build
	$(CXX) $(CXXFLAGS) -o $@ $< firebot/brain.cpp

docs/simulation.gif: build/trace simulation/draw.py
	python3 simulation/draw.py build/trace

clean:
	rm -rf build

.PHONY: test clean
