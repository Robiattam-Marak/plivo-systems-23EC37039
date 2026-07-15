CXX = g++
CXXFLAGS = -O3 -Wall -std=c++17 -pthread

all: sender receiver

sender: sender.cpp protocol.hpp
	$(CXX) $(CXXFLAGS) sender.cpp -o sender

receiver: receiver.cpp protocol.hpp
	$(CXX) $(CXXFLAGS) receiver.cpp -o receiver

clean:
	rm -f sender receiver