CXX = g++
CXXFLAGS = -std=c++20

interpreter: $(wildcard *.cpp)
	$(CXX) $(CXXFLAGS) *.cpp -o interpreter

clean:
	rm -f interpreter

.PHONY: clean
