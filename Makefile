CXX      := g++
CXXFLAGS := -O3
TARGET   := tom
SRCS     := $(wildcard *.cpp)

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(SRCS)
	$(CXX) $(SRCS) -o $(TARGET) $(CXXFLAGS)

clean:
	rm -f $(TARGET)
