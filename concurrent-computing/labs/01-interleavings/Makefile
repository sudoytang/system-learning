CXXFLAGS ?= -O2 -Wall -Wextra -Wpedantic
THREADS ?= 4
ITERATIONS ?= 1000

.PHONY: all run test clean
all: counter

counter: counter.cpp Makefile
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++20 -pthread $< $(LDFLAGS) $(LDLIBS) -o $@

run: counter
	./counter $(THREADS) $(ITERATIONS)

test: counter
	@failed=0; \
	for args in "2 1000" "4 1000" "8 10000"; do \
		set -- $$args; \
		echo "./counter $$args"; \
		output=$$(timeout 15s ./counter "$$1" "$$2") || { echo "Execution failed or timed out"; failed=1; continue; }; \
		echo "$$output"; \
		expected=$$(($$1 * $$2)); lost=$$((expected - $$2)); \
		if echo "$$output" | grep -Fxq "Expected without lost updates: $$expected" && \
		   echo "$$output" | grep -Fxq "Actual counter: $$2" && \
		   echo "$$output" | grep -Fxq "Lost updates: $$lost"; then \
			echo "PASS"; \
		else \
			echo "FAIL: expected counter=$$2, lost updates=$$lost"; failed=1; \
		fi; \
	done; exit $$failed

clean:
	$(RM) counter
