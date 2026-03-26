help:
	@echo "Specifica un target esplicito per eseguire operazioni sul progetto:"
	@echo "  make configure_env  - Configura l'ambiente"
	@echo "  make clang          - Compila un file cpp in llvm"
	@echo "  make cmake          - Genera la libreria per un assignment"
	@echo "  make build          - Compila la libreria per un assignment"
	@echo "  make optimize       - Esegui l'ottimizzazione con opt, specificando i passi"
	@echo "  make debug_pass     - Esegue il pass in debug (mostra outs/errs e salva log)"
	@echo "    - Esempio: make optimize assignment=1 test=file p=AlgId,StrRed,MulInstr"
	@echo "    - Esempio: make debug_pass assignment=4 test=test3 p=lf"
	@echo "  make execute        - Esegui con lli i file di test .ll e quelli ottimizzati"
	@echo "  make clean_builds   - Rimuove i file generati"

configure_env:
	export PATH=/usr/lib/llvm-19/bin:$$PATH
	export LD_LIBRARY_PATH=/usr/lib/llvm-19/lib:$$LD_LIBRARY_PATH
	export LLVM_DIR=/usr/lib/llvm-1

install_addons:
	sudo apt install -y graphviz

function_graph:
	cd Assignment$(assignment)/test/ll && \
	opt -p dot-cfg $(test).ll -disable-output > /dev/null && \
	DOT_FILE=$$(ls ._*.dot) && \
	dot -T png -o ../png/$(test).png $$DOT_FILE && \
	rm $$DOT_FILE

function_graph_optimized:
	cd Assignment$(assignment)/test/ll_optimized && \
	opt -p dot-cfg $(test).optimized.ll -disable-output > /dev/null && \
	DOT_FILE=$$(ls ._*.dot) && \
	dot -T png -o ../png/$(test)_optimized.png $$DOT_FILE && \
	rm $$DOT_FILE

cmake:
	cd Assignment$(assignment)/ && \
	mkdir -p build && \
	mkdir -p test && \
	cd build && \
	cmake -DLT_LLVM_INSTALL_DIR=$$LLVM_DIR ../ && \
	cd ../test && \
	mkdir -p cpp && \
	mkdir -p bc && \
	mkdir -p ll && \
	mkdir -p ll_optimized && \
	mkdir -p png 
	
build:
	cd Assignment$(assignment)/build && \
	make

# Create the test (.ll) from the .cpp (passing through the bytecode .bc), given a specific flag. 
# Note: it removes the load/store instructions
flag := 0

clang:
	cd Assignment$(assignment)/test && \
	clang -O$(flag) -emit-llvm -Xclang -disable-O0-optnone -S cpp/$(test).cpp -o bc/$(test)_mem.bc && \
	opt -passes=mem2reg bc/$(test)_mem.bc -o bc/$(test).bc && \
	llvm-dis bc/$(test).bc -o ll/$(test).ll && \
	rm bc/$(test)_mem.bc

clang_noMem2reg:
	cd Assignment$(assignment)/test && \
	clang -O$(flag) -emit-llvm -Xclang -disable-O0-optnone -S cpp/$(test).cpp -o bc/$(test)_mem.bc && \
	opt bc/$(test)_mem.bc -o bc/$(test).bc && \
	llvm-dis bc/$(test).bc -o ll/$(test).ll && \
	rm bc/$(test)_mem.bc

# Create the test (.ll) optimization (.optimized.ll) 
optimize:
	cd Assignment$(assignment)/test && \
	opt -load-pass-plugin ../build/libLocalOpt.so -p $(p) ll/$(test).ll -o bc/$(test).optimized.bc && \
	llvm-dis bc/$(test).optimized.bc -o ll_optimized/$(test).optimized.ll

# Run pass and print diagnostics (outs/errs) without writing optimized output.
debug_pass:
	cd Assignment$(assignment)/test && \
	opt -load-pass-plugin ../build/libLocalOpt.so -passes=$(p) -disable-output bc/$(test).bc 2>&1 | tee $(test).$(p).log

execute:
	echo "\n*Esecuzione dei test* "; \
	cd Assignment$(assignment)/test && \
	if [ -f ll/$(test).ll ]; then \
		lli ll/$(test).ll; \
		echo "Esecuzione $(test): $$?"; \
	else \
		echo "File ll/$(test).ll non trovato."; \
	fi && \
	if [ -f ll_optimized/$(test).optimized.ll ]; then \
		lli ll_optimized/$(test).optimized.ll; \
		echo "Esecuzione $(test) ottimizzato: $$?"; \
	else \
		echo "File ll_optimized/$(test).optimized.ll non trovato."; \
	fi

clean_builds:
	find . -type d -name "build" -exec rm -rf {} +


.PHONY: help configure_env cmake optimize debug_pass clang clean_builds
