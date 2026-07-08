# Compiler
CXX = g++
CXXFLAGS = -std=c++11 -Wall -Wextra -O2
LDFLAGS = -pthread

# Executables
EXE1 = lizard
EXE2 = lizardUni

# Default target
all: $(EXE1) $(EXE2)

# Compile main assignment
$(EXE1): lizard.cpp
	$(CXX) $(CXXFLAGS) -o $@ $< $(LDFLAGS)

# Compile extra credit 
$(EXE2): lizardUni.cpp
	$(CXX) $(CXXFLAGS) -o $@ $< $(LDFLAGS)

# Clean up compiled files
clean:
	rm -f $(EXE1) $(EXE2)