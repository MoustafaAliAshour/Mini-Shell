## you have command.cc command.h tokenizer.cc tokenizer.h you need compile them and link
## them to one object file called  : "myshell" 
## so we should run make , that will create our object myshell ,
## ./myshell should run your application 
CXX = g++
CXXFLAGS = -Wall -Wextra -std=c++11 -g

TARGET = myshell

SRCS = command.cc tokenizer.cc

OBJS = $(SRCS:.cc=.o)

HEADERS = command.h tokenizer.h

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(OBJS)

%.o: %.cc $(HEADERS)
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET) *.txt log.txt err.txt output*.txt

run: $(TARGET)
	./$(TARGET)

test: $(TARGET)
	./run_all_and_sum.sh

.PHONY: all clean run test
