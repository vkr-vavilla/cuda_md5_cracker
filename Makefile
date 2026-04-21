CC = gcc
NVCC = nvcc
CFLAGS = -O3
NVCCFLAGS = -O3

TARGETS = cpu_md5 gpu_naive gpu_optimized

.PHONY: all clean run_bench

all: $(TARGETS)

cpu_md5: cpu_md5.c md5.h
	$(CC) $(CFLAGS) cpu_md5.c -o cpu_md5

gpu_naive: gpu_naive.cu md5.h
	$(NVCC) $(NVCCFLAGS) gpu_naive.cu -o gpu_naive

gpu_optimized: gpu_optimized.cu md5.h
	$(NVCC) $(NVCCFLAGS) gpu_optimized.cu -o gpu_optimized

run_benchmark: all
	@echo "running benchmarks... this might take a sec"
	@./cpu_md5 > cpu_tmp.txt
	@./gpu_naive > naive_tmp.txt
	@./gpu_optimized > opt_tmp.txt
	@echo ""
	@echo "--- benchmark results ---"
	@echo "Version              | Throughput (H/s)     | Speedup"
	@echo "------------------------------------------------------------"
	@cpu_val=$$(grep "Throughput" cpu_tmp.txt | awk '{print $$2}'); \
	naive_val=$$(grep "Throughput" naive_tmp.txt | awk '{print $$2}'); \
	opt_val=$$(grep "Throughput" opt_tmp.txt | awk '{print $$2}'); \
	awk -v c="$$cpu_val" -v n="$$naive_val" -v o="$$opt_val" 'BEGIN { \
		printf "%-20s | %-20s | %-10s\n", "CPU Baseline", c, "1.00x"; \
		printf "%-20s | %-20s | %-10.2fx\n", "GPU Naive", n, n/c; \
		printf "%-20s | %-20s | %-10.2fx\n", "GPU Optimized", o, o/c; \
	}'
	@echo "------------------------------------------------------------"
	@rm -f cpu_tmp.txt naive_tmp.txt opt_tmp.txt

clean:
	rm -f $(TARGETS) *_tmp.txt *_out.txt find_target gen_md5
