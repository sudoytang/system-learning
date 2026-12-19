THREADS ?= 4
ITERATIONS ?= 10000

counter ticket mcs: %: %.cpp Makefile
	$(CXX) $(CXXFLAGS) -std=c++20 -O2 -Wall -Wextra -Wpedantic -pthread $< -o $@

.PHONY: run test clean
run: counter
	./counter $(THREADS) $(ITERATIONS)

test: counter
	timeout 15s ./counter 2 1000
	timeout 15s ./counter 4 10000
	timeout 15s ./counter 8 10000

clean:
	$(RM) counter ticket mcs mcs-bench-0 mcs-bench-1 mcs-bench-2 false_sharing lock_bench

.PHONY: test-ticket
test-ticket: ticket
	timeout 15s ./ticket

.PHONY: test-mcs
test-mcs: mcs
	timeout 30s ./mcs

mcs: mcs_lock.hpp
.PHONY: bench-mcs
bench-mcs: mcs-bench-0 mcs-bench-1 mcs-bench-2
	@python3 bench_mcs.py

mcs-bench-%: mcs_bench.cpp mcs_lock.hpp Makefile
	@$(CXX) $(CXXFLAGS) -std=c++20 -O2 -Wall -Wextra -Wpedantic -pthread -DMCS_LAYOUT=$* $< -o $@

.PHONY: bench-sharing
bench-sharing: false_sharing
	@./false_sharing

false_sharing: false_sharing.cpp Makefile
	@$(CXX) $(CXXFLAGS) -std=c++20 -O2 -Wall -Wextra -Wpedantic -pthread $< -o $@

counter ticket: spinlocks.hpp

lock_bench: lock_bench.cpp spinlocks.hpp mcs_lock.hpp Makefile
	@$(CXX) $(CXXFLAGS) -std=c++20 -O2 -Wall -Wextra -Wpedantic -pthread -DMCS_LAYOUT=1 $< -o $@

.PHONY: bench-locks
bench-locks: lock_bench
	@python3 bench_locks.py
