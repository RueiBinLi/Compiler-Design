.PHONY: test test-opt clean

# Clean first so that old executables don't mess up the test results.
test: clean
	python3 test.py

# Same suite, but every program is compiled with the optimizer (-O).
test-opt: clean
	python3 test.py --opt

clean:
	$(RM) -r assembler_output/ compiler_output/ riscv/ executable/ result/ diff.txt
