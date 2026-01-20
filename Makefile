CXX      := g++
CXXFLAGS := -std=c++17 -O2 -Wall -Wextra -pthread
TARGET   := parallel_dnc_demo
SRC      := main.cpp

all: $(TARGET)

$(TARGET): $(SRC)
	$(CXX) $(CXXFLAGS) $(SRC) -o $(TARGET)

debug: CXXFLAGS := -std=c++17 -O0 -g -Wall -Wextra -pthread
debug: clean $(TARGET)

run_seq: $(TARGET)
	./$(TARGET) 5000000 seq

run_par: $(TARGET)
	./$(TARGET) 5000000 par 50000

run_par_small_tasks: $(TARGET)
	./$(TARGET) 5000000 par 2000

clean:
	rm -f $(TARGET)

.PHONY: all debug run_seq run_par run_par_small_tasks clean
