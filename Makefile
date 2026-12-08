CXX      := g++
CXXFLAGS := -std=c++17 -Wall -Wextra -g
TARGET   := dorm_library
SRC      := src/main.cpp

.PHONY: all run clean

all: $(TARGET)

$(TARGET): $(SRC)
	$(CXX) $(CXXFLAGS) -o $@ $^

run: all
	./$(TARGET)

clean:
	rm -f $(TARGET) $(TARGET).exe *.o

